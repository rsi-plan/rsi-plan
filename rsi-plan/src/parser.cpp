#include "parser.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace autoplan {

namespace {

std::string read_file_contents(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs) {
        throw ParseError("cannot open file: " + path);
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

class TokenStream {
public:
    explicit TokenStream(std::vector<Token> tokens, std::string filename = "")
        : tokens_(std::move(tokens)), filename_(std::move(filename)) {}

    const Token& peek(size_t offset = 0) const {
        if (pos_ + offset >= tokens_.size()) {
            return tokens_.back();
        }
        return tokens_[pos_ + offset];
    }

    const Token& consume() {
        const Token& tok = peek();
        if (pos_ + 1 < tokens_.size()) {
            pos_++;
        }
        return tok;
    }

    bool check(TokenType t) const {
        return peek().type == t;
    }

    bool check_symbol(const std::string& s) const {
        return peek().type == TokenType::Symbol && peek().text == s;
    }

    bool check_keyword(const std::string& k) const {
        return peek().type == TokenType::Keyword && peek().text == k;
    }

    void expect(TokenType t, const std::string& what) {
        if (peek().type != t) {
            error_at(peek(), "expected " + what + ", got '" + peek().text + "'");
        }
        consume();
    }

    void expect_symbol(const std::string& s) {
        if (!check_symbol(s)) {
            error_at(peek(), "expected '" + s + "', got '" + peek().text + "'");
        }
        consume();
    }

    [[noreturn]] void error_at(const Token& tok, const std::string& msg) const {
        std::string full = filename_.empty() ? msg : (filename_ + ": " + msg);
        throw ParseError(full, tok.line, tok.col);
    }

    std::string parse_name(const std::string& what = "identifier", bool allow_number = true) {
        const Token& tok = peek();
        if (tok.type == TokenType::Symbol || (allow_number && tok.type == TokenType::Number)) {
            std::string res = tok.text;
            consume();
            return res;
        }
        error_at(tok, "expected " + what + ", got '" + tok.text + "'");
    }

    TypeSpec parse_type_spec() {
        if (check(TokenType::LParen)) {
            consume();
            expect_symbol("either");
            std::vector<std::string> ts;
            while (!check(TokenType::RParen)) {
                if (check(TokenType::EndOfFile)) {
                    error_at(peek(), "unexpected EOF inside (either ...)");
                }
                ts.push_back(parse_name("type name", false));
            }
            if (ts.empty()) {
                error_at(peek(), "empty (either ...) type specification");
            }
            expect(TokenType::RParen, "')'");
            return TypeSpec::either(std::move(ts));
        }
        return TypeSpec::single(parse_name("type name", false));
    }

    std::vector<TypedParam> parse_typed_list(bool vars_only) {
        std::vector<TypedParam> result;
        std::vector<std::string> pending;

        while (!check(TokenType::RParen)) {
            if (check(TokenType::EndOfFile)) {
                error_at(peek(), "unexpected EOF in typed list");
            }
            if (check(TokenType::Dash)) {
                if (pending.empty()) {
                    error_at(peek(), "unexpected '-' without preceding items in typed list");
                }
                consume(); // '-'
                TypeSpec ts = parse_type_spec();
                for (auto& name : pending) {
                    result.push_back(TypedParam{std::move(name), ts});
                }
                pending.clear();
            } else if (vars_only) {
                if (!check(TokenType::Variable)) {
                    error_at(peek(), "expected variable starting with '?', got '" + peek().text + "'");
                }
                pending.push_back(consume().text);
            } else {
                pending.push_back(parse_name("object/constant name", true));
            }
        }

        for (auto& name : pending) {
            result.push_back(TypedParam{std::move(name), TypeSpec::single("object")});
        }
        return result;
    }

    Term parse_term() {
        const Token& tok = peek();
        if (tok.type == TokenType::Variable) {
            std::string name = consume().text;
            return Term{std::move(name), true};
        }
        if (tok.type == TokenType::Symbol || tok.type == TokenType::Number) {
            std::string name = consume().text;
            return Term{std::move(name), false};
        }
        error_at(tok, "expected term (variable or constant), got '" + tok.text + "'");
    }

    Atom parse_atom_body() {
        Atom atom;
        atom.predicate = parse_name("predicate name", false);
        while (!check(TokenType::RParen)) {
            if (check(TokenType::EndOfFile)) {
                error_at(peek(), "unexpected EOF in atom");
            }
            atom.args.push_back(parse_term());
        }
        return atom;
    }

    std::shared_ptr<const NumExpr> parse_num_expr() {
        if (check(TokenType::Number)) {
            auto node = std::make_shared<NumExpr>();
            node->kind = NumExpr::Kind::Number;
            const Token& tok = consume();
            node->number_val = std::strtod(tok.text.c_str(), nullptr);
            return node;
        }
        if (check(TokenType::Symbol)) {
            auto node = std::make_shared<NumExpr>();
            node->kind = NumExpr::Kind::Fluent;
            node->fluent_name = consume().text;
            return node;
        }
        if (check(TokenType::LParen)) {
            consume(); // '('
            if (check_symbol("+") || check_symbol("*") || check_symbol("/") ||
                check_symbol("-") || check(TokenType::Dash)) {
                std::string op = consume().text;
                auto node = std::make_shared<NumExpr>();
                std::vector<std::shared_ptr<const NumExpr>> args;
                while (!check(TokenType::RParen)) {
                    if (check(TokenType::EndOfFile)) {
                        error_at(peek(), "unexpected EOF in numeric expression");
                    }
                    args.push_back(parse_num_expr());
                }
                expect(TokenType::RParen, "')'");
                if (op == "+") {
                    node->kind = NumExpr::Kind::Add;
                } else if (op == "*") {
                    node->kind = NumExpr::Kind::Mul;
                } else if (op == "/") {
                    if (args.size() != 2) {
                        error_at(peek(), "'/' expects 2 arguments");
                    }
                    node->kind = NumExpr::Kind::Div;
                } else if (op == "-") {
                    if (args.size() == 1) {
                        node->kind = NumExpr::Kind::Neg;
                    } else if (args.size() == 2) {
                        node->kind = NumExpr::Kind::Sub;
                    } else {
                        error_at(peek(), "'-' expects 1 or 2 arguments");
                    }
                }
                node->children = std::move(args);
                return node;
            }

            // Fluent application: (func_name arg1 ...)
            auto node = std::make_shared<NumExpr>();
            node->kind = NumExpr::Kind::Fluent;
            node->fluent_name = parse_name("function name", false);
            while (!check(TokenType::RParen)) {
                if (check(TokenType::EndOfFile)) {
                    error_at(peek(), "unexpected EOF in function term");
                }
                node->fluent_args.push_back(parse_term());
            }
            expect(TokenType::RParen, "')'");
            return node;
        }
        error_at(peek(), "expected numeric expression, got '" + peek().text + "'");
    }

    std::shared_ptr<const Formula> parse_formula() {
        expect(TokenType::LParen, "'(' in formula");
        if (check(TokenType::RParen)) {
            consume();
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::True;
            return f;
        }

        if (check(TokenType::Equals)) {
            consume(); // '='
            // Check if either side is parenthesized (numeric fluent equality)
            if (check(TokenType::LParen)) {
                auto lhs = parse_num_expr();
                auto rhs = parse_num_expr();
                expect(TokenType::RParen, "')'");
                auto f = std::make_shared<Formula>();
                f->kind = Formula::Kind::NumCompare;
                f->cmp_op = "=";
                f->num_lhs = std::move(lhs);
                f->num_rhs = std::move(rhs);
                return f;
            }
            // Parse first as Term, check if second is LParen
            const Token first = peek();
            if (first.type == TokenType::Number && peek(1).type == TokenType::LParen) {
                auto lhs = parse_num_expr();
                auto rhs = parse_num_expr();
                expect(TokenType::RParen, "')'");
                auto f = std::make_shared<Formula>();
                f->kind = Formula::Kind::NumCompare;
                f->cmp_op = "=";
                f->num_lhs = std::move(lhs);
                f->num_rhs = std::move(rhs);
                return f;
            }
            Term lhs = parse_term();
            if (check(TokenType::LParen)) {
                auto num_lhs = std::make_shared<NumExpr>();
                if (first.type == TokenType::Number) {
                    num_lhs->kind = NumExpr::Kind::Number;
                    num_lhs->number_val = std::strtod(first.text.c_str(), nullptr);
                } else {
                    num_lhs->kind = NumExpr::Kind::Fluent;
                    num_lhs->fluent_name = lhs.name;
                }
                auto num_rhs = parse_num_expr();
                expect(TokenType::RParen, "')'");
                auto f = std::make_shared<Formula>();
                f->kind = Formula::Kind::NumCompare;
                f->cmp_op = "=";
                f->num_lhs = std::move(num_lhs);
                f->num_rhs = std::move(num_rhs);
                return f;
            }
            Term rhs = parse_term();
            expect(TokenType::RParen, "')'");
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::Equals;
            f->eq_lhs = std::move(lhs);
            f->eq_rhs = std::move(rhs);
            return f;
        }

        if (check_symbol("<") || check_symbol("<=") || check_symbol(">") || check_symbol(">=")) {
            std::string op = consume().text;
            auto lhs = parse_num_expr();
            auto rhs = parse_num_expr();
            expect(TokenType::RParen, "')'");
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::NumCompare;
            f->cmp_op = std::move(op);
            f->num_lhs = std::move(lhs);
            f->num_rhs = std::move(rhs);
            return f;
        }

        if (check_symbol("and")) {
            consume();
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::And;
            while (!check(TokenType::RParen)) {
                if (check(TokenType::EndOfFile)) {
                    error_at(peek(), "unexpected EOF inside (and ...)");
                }
                f->children.push_back(parse_formula());
            }
            expect(TokenType::RParen, "')'");
            return f;
        }

        if (check_symbol("or")) {
            consume();
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::Or;
            while (!check(TokenType::RParen)) {
                if (check(TokenType::EndOfFile)) {
                    error_at(peek(), "unexpected EOF inside (or ...)");
                }
                f->children.push_back(parse_formula());
            }
            expect(TokenType::RParen, "')'");
            return f;
        }

        if (check_symbol("not")) {
            consume();
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::Not;
            f->children.push_back(parse_formula());
            expect(TokenType::RParen, "')'");
            return f;
        }

        if (check_symbol("imply")) {
            consume();
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::Imply;
            f->children.push_back(parse_formula());
            f->children.push_back(parse_formula());
            expect(TokenType::RParen, "')'");
            return f;
        }

        if (check_symbol("forall") || check_symbol("exists")) {
            bool is_forall = (consume().text == "forall");
            auto f = std::make_shared<Formula>();
            f->kind = is_forall ? Formula::Kind::Forall : Formula::Kind::Exists;
            expect(TokenType::LParen, "'(' for quantifier variable list");
            f->vars = parse_typed_list(true);
            expect(TokenType::RParen, "')' after quantifier variable list");
            f->children.push_back(parse_formula());
            expect(TokenType::RParen, "')'");
            return f;
        }

        // Predicate atom
        auto f = std::make_shared<Formula>();
        f->kind = Formula::Kind::Atom;
        f->atom = parse_atom_body();
        expect(TokenType::RParen, "')'");
        return f;
    }

    std::shared_ptr<const Effect> parse_effect() {
        expect(TokenType::LParen, "'(' in effect");
        if (check(TokenType::RParen)) {
            consume();
            auto e = std::make_shared<Effect>();
            e->kind = Effect::Kind::Empty;
            return e;
        }

        if (check_symbol("and")) {
            consume();
            auto e = std::make_shared<Effect>();
            e->kind = Effect::Kind::And;
            while (!check(TokenType::RParen)) {
                if (check(TokenType::EndOfFile)) {
                    error_at(peek(), "unexpected EOF inside effect (and ...)");
                }
                e->children.push_back(parse_effect());
            }
            expect(TokenType::RParen, "')'");
            return e;
        }

        if (check_symbol("not")) {
            consume();
            expect(TokenType::LParen, "'(' inside (not ...) effect");
            auto e = std::make_shared<Effect>();
            e->kind = Effect::Kind::NotAtom;
            e->atom = parse_atom_body();
            expect(TokenType::RParen, "')'");
            expect(TokenType::RParen, "')'");
            return e;
        }

        if (check_symbol("when")) {
            consume();
            auto e = std::make_shared<Effect>();
            e->kind = Effect::Kind::When;
            e->condition = parse_formula();
            e->children.push_back(parse_effect());
            expect(TokenType::RParen, "')'");
            return e;
        }

        if (check_symbol("forall")) {
            consume();
            auto e = std::make_shared<Effect>();
            e->kind = Effect::Kind::Forall;
            expect(TokenType::LParen, "'(' for forall effect variable list");
            e->vars = parse_typed_list(true);
            expect(TokenType::RParen, "')' after forall effect variable list");
            e->children.push_back(parse_effect());
            expect(TokenType::RParen, "')'");
            return e;
        }

        if (check_symbol("increase") || check_symbol("decrease") || check_symbol("assign") ||
            check_symbol("scale-up") || check_symbol("scale-down")) {
            auto e = std::make_shared<Effect>();
            e->kind = Effect::Kind::NumericOp;
            e->num_op = consume().text;
            if (check(TokenType::LParen)) {
                consume();
                e->fluent_name = parse_name("function name", false);
                while (!check(TokenType::RParen)) {
                    if (check(TokenType::EndOfFile)) {
                        error_at(peek(), "unexpected EOF in fluent head");
                    }
                    e->fluent_args.push_back(parse_term());
                }
                expect(TokenType::RParen, "')'");
            } else {
                e->fluent_name = parse_name("function name", false);
            }
            e->num_expr = parse_num_expr();
            expect(TokenType::RParen, "')'");
            return e;
        }

        // Positive predicate atom effect
        auto e = std::make_shared<Effect>();
        e->kind = Effect::Kind::Atom;
        e->atom = parse_atom_body();
        expect(TokenType::RParen, "')'");
        return e;
    }

    PredicateDecl parse_predicate_skeleton() {
        expect(TokenType::LParen, "'(' for predicate declaration");
        PredicateDecl pred;
        pred.name = parse_name("predicate name", false);
        pred.params = parse_typed_list(true);
        expect(TokenType::RParen, "')'");
        return pred;
    }

    DomainAST parse_domain() {
        DomainAST dom;
        expect(TokenType::LParen, "'('");
        expect_symbol("define");
        expect(TokenType::LParen, "'('");
        expect_symbol("domain");
        dom.name = parse_name("domain name", false);
        expect(TokenType::RParen, "')'");

        while (!check(TokenType::RParen)) {
            if (check(TokenType::EndOfFile)) {
                error_at(peek(), "unexpected EOF in domain definition");
            }
            expect(TokenType::LParen, "'(' for domain section");
            const Token& sec = peek();
            if (sec.type != TokenType::Keyword) {
                error_at(sec, "expected domain section keyword, got '" + sec.text + "'");
            }
            std::string kw = consume().text;

            if (kw == ":requirements") {
                while (!check(TokenType::RParen)) {
                    if (peek().type != TokenType::Keyword) {
                        error_at(peek(), "expected requirement keyword, got '" + peek().text + "'");
                    }
                    dom.requirements.push_back(consume().text);
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":types") {
                std::vector<std::string> pending;
                while (!check(TokenType::RParen)) {
                    if (check(TokenType::EndOfFile)) {
                        error_at(peek(), "unexpected EOF in :types");
                    }
                    if (check(TokenType::Dash)) {
                        if (pending.empty()) {
                            error_at(peek(), "unexpected '-' in :types");
                        }
                        consume();
                        TypeSpec parent_spec = parse_type_spec();
                        for (auto& tname : pending) {
                            dom.types.push_back(TypeDecl{std::move(tname), parent_spec.types});
                        }
                        pending.clear();
                    } else {
                        pending.push_back(parse_name("type name", false));
                    }
                }
                for (auto& tname : pending) {
                    dom.types.push_back(TypeDecl{std::move(tname), {}});
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":constants") {
                auto consts = parse_typed_list(false);
                dom.constants.insert(dom.constants.end(),
                                     std::make_move_iterator(consts.begin()),
                                     std::make_move_iterator(consts.end()));
                expect(TokenType::RParen, "')'");
            } else if (kw == ":predicates") {
                while (!check(TokenType::RParen)) {
                    dom.predicates.push_back(parse_predicate_skeleton());
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":functions") {
                std::vector<FunctionDecl> pending_funcs;
                while (!check(TokenType::RParen)) {
                    if (check(TokenType::EndOfFile)) {
                        error_at(peek(), "unexpected EOF in :functions");
                    }
                    if (check(TokenType::Dash)) {
                        if (pending_funcs.empty()) {
                            error_at(peek(), "unexpected '-' in :functions");
                        }
                        consume();
                        std::string ret_type = parse_name("function return type", false);
                        for (auto& fn : pending_funcs) {
                            fn.return_type = ret_type;
                            dom.functions.push_back(std::move(fn));
                        }
                        pending_funcs.clear();
                    } else {
                        expect(TokenType::LParen, "'(' for function skeleton");
                        FunctionDecl fn;
                        fn.name = parse_name("function name", false);
                        fn.params = parse_typed_list(true);
                        expect(TokenType::RParen, "')'");
                        pending_funcs.push_back(std::move(fn));
                    }
                }
                for (auto& fn : pending_funcs) {
                    fn.return_type = "number";
                    dom.functions.push_back(std::move(fn));
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":derived") {
                DerivedDecl dd;
                dd.head = parse_predicate_skeleton();
                dd.body = parse_formula();
                expect(TokenType::RParen, "')'");
                dom.derived_predicates.push_back(std::move(dd));
            } else if (kw == ":action") {
                ActionDecl act;
                act.name = parse_name("action name", false);
                auto pre = std::make_shared<Formula>();
                pre->kind = Formula::Kind::True;
                act.precondition = pre;
                auto eff = std::make_shared<Effect>();
                eff->kind = Effect::Kind::Empty;
                act.effect = eff;

                while (!check(TokenType::RParen)) {
                    if (check(TokenType::EndOfFile)) {
                        error_at(peek(), "unexpected EOF inside :action " + act.name);
                    }
                    if (peek().type != TokenType::Keyword) {
                        error_at(peek(), "expected action keyword (:parameters, :precondition, :effect), got '" + peek().text + "'");
                    }
                    std::string akw = consume().text;
                    if (akw == ":parameters") {
                        expect(TokenType::LParen, "'(' for :parameters");
                        act.params = parse_typed_list(true);
                        expect(TokenType::RParen, "')'");
                    } else if (akw == ":precondition") {
                        act.precondition = parse_formula();
                    } else if (akw == ":effect") {
                        act.effect = parse_effect();
                    } else {
                        error_at(peek(), "unknown :action field '" + akw + "'");
                    }
                }
                expect(TokenType::RParen, "')'");
                dom.actions.push_back(std::move(act));
            } else {
                error_at(sec, "unsupported or unknown domain section '" + kw + "'");
            }
        }
        expect(TokenType::RParen, "')'");
        if (!check(TokenType::EndOfFile)) {
            error_at(peek(), "unexpected trailing token after domain definition: '" + peek().text + "'");
        }
        return dom;
    }

    ProblemAST parse_problem() {
        ProblemAST prob;
        expect(TokenType::LParen, "'('");
        expect_symbol("define");
        expect(TokenType::LParen, "'('");
        expect_symbol("problem");
        prob.name = parse_name("problem name", false);
        expect(TokenType::RParen, "')'");

        bool seen_domain = false;
        while (!check(TokenType::RParen)) {
            if (check(TokenType::EndOfFile)) {
                error_at(peek(), "unexpected EOF in problem definition");
            }
            expect(TokenType::LParen, "'(' for problem section");
            const Token& sec = peek();
            if (sec.type != TokenType::Keyword) {
                error_at(sec, "expected problem section keyword, got '" + sec.text + "'");
            }
            std::string kw = consume().text;

            if (kw == ":domain") {
                prob.domain_name = parse_name("domain name", false);
                seen_domain = true;
                expect(TokenType::RParen, "')'");
            } else if (kw == ":requirements") {
                while (!check(TokenType::RParen)) {
                    if (peek().type != TokenType::Keyword) {
                        error_at(peek(), "expected requirement keyword, got '" + peek().text + "'");
                    }
                    prob.requirements.push_back(consume().text);
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":objects") {
                auto objs = parse_typed_list(false);
                prob.objects.insert(prob.objects.end(),
                                    std::make_move_iterator(objs.begin()),
                                    std::make_move_iterator(objs.end()));
                expect(TokenType::RParen, "')'");
            } else if (kw == ":init") {
                while (!check(TokenType::RParen)) {
                    if (check(TokenType::EndOfFile)) {
                        error_at(peek(), "unexpected EOF in :init");
                    }
                    expect(TokenType::LParen, "'(' for :init literal");
                    if (check(TokenType::Equals)) {
                        consume(); // '='
                        InitFluent fl;
                        if (check(TokenType::LParen)) {
                            consume();
                            fl.func_name = parse_name("function name", false);
                            while (!check(TokenType::RParen)) {
                                if (check(TokenType::EndOfFile)) {
                                    error_at(peek(), "unexpected EOF in :init fluent");
                                }
                                fl.args.push_back(parse_name("object/constant", true));
                            }
                            expect(TokenType::RParen, "')'");
                        } else {
                            fl.func_name = parse_name("function name", false);
                        }
                        if (!check(TokenType::Number)) {
                            error_at(peek(), "expected numeric value in :init fluent assignment, got '" + peek().text + "'");
                        }
                        fl.value = std::strtod(consume().text.c_str(), nullptr);
                        expect(TokenType::RParen, "')'");
                        prob.init_fluents.push_back(std::move(fl));
                    } else if (check_symbol("not")) {
                        consume();
                        expect(TokenType::LParen, "'(' inside :init (not ...)");
                        Atom a;
                        a.predicate = parse_name("predicate name", false);
                        while (!check(TokenType::RParen)) {
                            a.args.push_back(Term{parse_name("object/constant", true), false});
                        }
                        expect(TokenType::RParen, "')'");
                        expect(TokenType::RParen, "')'");
                        prob.init_neg_atoms.push_back(std::move(a));
                    } else {
                        Atom a;
                        a.predicate = parse_name("predicate name", false);
                        while (!check(TokenType::RParen)) {
                            a.args.push_back(Term{parse_name("object/constant", true), false});
                        }
                        expect(TokenType::RParen, "')'");
                        prob.init_pos_atoms.push_back(std::move(a));
                    }
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":goal") {
                if (check(TokenType::RParen)) {
                    auto f = std::make_shared<Formula>();
                    f->kind = Formula::Kind::True;
                    prob.goal = f;
                } else {
                    prob.goal = parse_formula();
                }
                expect(TokenType::RParen, "')'");
            } else if (kw == ":metric") {
                prob.has_metric = true;
                prob.metric_sense = parse_name("metric sense (minimize/maximize)", false);
                prob.metric_expr = parse_num_expr();
                expect(TokenType::RParen, "')'");
            } else {
                error_at(sec, "unsupported or unknown problem section '" + kw + "'");
            }
        }
        expect(TokenType::RParen, "')'");
        if (!check(TokenType::EndOfFile)) {
            error_at(peek(), "unexpected trailing token after problem definition: '" + peek().text + "'");
        }
        if (!seen_domain) {
            throw ParseError((filename_.empty() ? "" : filename_ + ": ") + "missing (:domain ...) in problem");
        }
        if (!prob.goal) {
            auto f = std::make_shared<Formula>();
            f->kind = Formula::Kind::True;
            prob.goal = f;
        }
        return prob;
    }

private:
    std::vector<Token> tokens_;
    std::string filename_;
    size_t pos_ = 0;
};

void collect_predicate_arities(const DomainAST& domain, std::unordered_map<std::string, size_t>& pred_arity) {
    for (const auto& p : domain.predicates) {
        pred_arity[p.name] = p.params.size();
    }
    for (const auto& d : domain.derived_predicates) {
        pred_arity.try_emplace(d.head.name, d.head.params.size());
    }
}

void check_formula_semantics(const Formula* f,
                             const std::unordered_map<std::string, size_t>& pred_arity,
                             const std::unordered_set<std::string>& declared_types,
                             const std::unordered_set<std::string>& bound_vars,
                             const std::unordered_set<std::string>& known_consts) {
    if (!f) return;
    auto check_term = [&](const Term& t) {
        if (t.is_var) {
            if (!bound_vars.contains(t.name)) {
                throw ParseError("unbound variable '" + t.name + "' in formula");
            }
        } else {
            (void)known_consts; // constants/objects could be in problem
        }
    };
    switch (f->kind) {
        case Formula::Kind::True:
        case Formula::Kind::False:
            break;
        case Formula::Kind::Atom: {
            auto it = pred_arity.find(f->atom.predicate);
            if (it == pred_arity.end()) {
                throw ParseError("undeclared predicate '" + f->atom.predicate + "'");
            }
            if (it->second != f->atom.args.size()) {
                throw ParseError("predicate '" + f->atom.predicate + "' arity mismatch");
            }
            for (const auto& a : f->atom.args) check_term(a);
            break;
        }
        case Formula::Kind::Equals:
            check_term(f->eq_lhs);
            check_term(f->eq_rhs);
            break;
        case Formula::Kind::Not:
        case Formula::Kind::And:
        case Formula::Kind::Or:
        case Formula::Kind::Imply:
            for (const auto& c : f->children) {
                check_formula_semantics(c.get(), pred_arity, declared_types, bound_vars, known_consts);
            }
            break;
        case Formula::Kind::Forall:
        case Formula::Kind::Exists: {
            auto inner_vars = bound_vars;
            for (const auto& v : f->vars) {
                for (const auto& t : v.type.types) {
                    if (!declared_types.contains(t)) {
                        throw ParseError("undeclared type '" + t + "' in quantifier");
                    }
                }
                inner_vars.insert(v.name);
            }
            for (const auto& c : f->children) {
                check_formula_semantics(c.get(), pred_arity, declared_types, inner_vars, known_consts);
            }
            break;
        }
        case Formula::Kind::NumCompare:
            break;
    }
}

void check_effect_semantics(const Effect* e,
                            const std::unordered_map<std::string, size_t>& pred_arity,
                            const std::unordered_set<std::string>& declared_types,
                            const std::unordered_set<std::string>& bound_vars,
                            const std::unordered_set<std::string>& known_consts) {
    if (!e) return;
    auto check_term = [&](const Term& t) {
        if (t.is_var && !bound_vars.contains(t.name)) {
            throw ParseError("unbound variable '" + t.name + "' in effect");
        }
    };
    switch (e->kind) {
        case Effect::Kind::Empty:
            break;
        case Effect::Kind::Atom:
        case Effect::Kind::NotAtom: {
            auto it = pred_arity.find(e->atom.predicate);
            if (it == pred_arity.end()) {
                throw ParseError("undeclared predicate '" + e->atom.predicate + "' in effect");
            }
            if (it->second != e->atom.args.size()) {
                throw ParseError("predicate '" + e->atom.predicate + "' arity mismatch in effect");
            }
            for (const auto& a : e->atom.args) check_term(a);
            break;
        }
        case Effect::Kind::And:
            for (const auto& c : e->children) {
                check_effect_semantics(c.get(), pred_arity, declared_types, bound_vars, known_consts);
            }
            break;
        case Effect::Kind::When:
            check_formula_semantics(e->condition.get(), pred_arity, declared_types, bound_vars, known_consts);
            for (const auto& c : e->children) {
                check_effect_semantics(c.get(), pred_arity, declared_types, bound_vars, known_consts);
            }
            break;
        case Effect::Kind::Forall: {
            auto inner_vars = bound_vars;
            for (const auto& v : e->vars) {
                for (const auto& t : v.type.types) {
                    if (!declared_types.contains(t)) {
                        throw ParseError("undeclared type '" + t + "' in forall effect");
                    }
                }
                inner_vars.insert(v.name);
            }
            for (const auto& c : e->children) {
                check_effect_semantics(c.get(), pred_arity, declared_types, inner_vars, known_consts);
            }
            break;
        }
        case Effect::Kind::NumericOp:
            for (const auto& a : e->fluent_args) check_term(a);
            break;
    }
}

} // namespace

DomainAST parse_domain_str(const std::string& content, const std::string& filename) {
    auto tokens = tokenize(content, filename);
    TokenStream ts(std::move(tokens), filename);
    return ts.parse_domain();
}

ProblemAST parse_problem_str(const std::string& content, const std::string& filename) {
    auto tokens = tokenize(content, filename);
    TokenStream ts(std::move(tokens), filename);
    return ts.parse_problem();
}

DomainAST parse_domain_file(const std::string& path) {
    return parse_domain_str(read_file_contents(path), path);
}

ProblemAST parse_problem_file(const std::string& path) {
    return parse_problem_str(read_file_contents(path), path);
}

void validate_semantics(const DomainAST& domain, const ProblemAST& problem) {
    if (domain.name != problem.domain_name) {
        throw ParseError("problem domain '" + problem.domain_name + "' does not match domain '" + domain.name + "'");
    }

    std::unordered_set<std::string> declared_types;
    declared_types.insert("object");
    for (const auto& td : domain.types) {
        declared_types.insert(td.name);
        for (const auto& p : td.parents) {
            declared_types.insert(p);
        }
    }

    std::unordered_map<std::string, size_t> pred_arity;
    collect_predicate_arities(domain, pred_arity);

    std::unordered_set<std::string> known_objects;
    for (const auto& c : domain.constants) {
        for (const auto& t : c.type.types) {
            if (!declared_types.contains(t)) {
                throw ParseError("undeclared type '" + t + "' for constant '" + c.name + "'");
            }
        }
        known_objects.insert(c.name);
    }
    for (const auto& o : problem.objects) {
        for (const auto& t : o.type.types) {
            if (!declared_types.contains(t)) {
                throw ParseError("undeclared type '" + t + "' for object '" + o.name + "'");
            }
        }
        known_objects.insert(o.name);
    }

    for (const auto& pred : domain.predicates) {
        for (const auto& p : pred.params) {
            for (const auto& t : p.type.types) {
                if (!declared_types.contains(t)) {
                    throw ParseError("undeclared type '" + t + "' in predicate '" + pred.name + "'");
                }
            }
        }
    }

    for (const auto& act : domain.actions) {
        std::unordered_set<std::string> vars;
        for (const auto& p : act.params) {
            for (const auto& t : p.type.types) {
                if (!declared_types.contains(t)) {
                    throw ParseError("undeclared type '" + t + "' in action '" + act.name + "'");
                }
            }
            vars.insert(p.name);
        }
        check_formula_semantics(act.precondition.get(), pred_arity, declared_types, vars, known_objects);
        check_effect_semantics(act.effect.get(), pred_arity, declared_types, vars, known_objects);
    }

    for (const auto& dd : domain.derived_predicates) {
        std::unordered_set<std::string> vars;
        for (const auto& p : dd.head.params) {
            for (const auto& t : p.type.types) {
                if (!declared_types.contains(t)) {
                    throw ParseError("undeclared type '" + t + "' in derived predicate '" + dd.head.name + "'");
                }
            }
            vars.insert(p.name);
        }
        check_formula_semantics(dd.body.get(), pred_arity, declared_types, vars, known_objects);
    }

    for (const auto& a : problem.init_pos_atoms) {
        auto it = pred_arity.find(a.predicate);
        if (it == pred_arity.end()) {
            throw ParseError("undeclared predicate '" + a.predicate + "' in :init");
        }
        if (it->second != a.args.size()) {
            throw ParseError("predicate '" + a.predicate + "' arity mismatch in :init");
        }
    }
    for (const auto& a : problem.init_neg_atoms) {
        auto it = pred_arity.find(a.predicate);
        if (it == pred_arity.end()) {
            throw ParseError("undeclared predicate '" + a.predicate + "' in :init");
        }
        if (it->second != a.args.size()) {
            throw ParseError("predicate '" + a.predicate + "' arity mismatch in :init");
        }
    }

    std::unordered_set<std::string> empty_vars;
    check_formula_semantics(problem.goal.get(), pred_arity, declared_types, empty_vars, known_objects);
}

} // namespace autoplan
