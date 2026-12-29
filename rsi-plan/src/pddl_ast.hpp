#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace autoplan {

struct TypeSpec {
    bool is_either = false;
    std::vector<std::string> types; // single type name, or list for (either ...)

    static TypeSpec single(std::string t) {
        return TypeSpec{false, {std::move(t)}};
    }
    static TypeSpec either(std::vector<std::string> ts) {
        return TypeSpec{true, std::move(ts)};
    }
};

struct TypedParam {
    std::string name;
    TypeSpec type = TypeSpec::single("object");
};

struct Term {
    std::string name;
    bool is_var = false;
};

struct Atom {
    std::string predicate;
    std::vector<Term> args;
};

struct NumExpr {
    enum class Kind {
        Number,
        Fluent,
        Add,
        Sub,
        Mul,
        Div,
        Neg
    };
    Kind kind = Kind::Number;
    double number_val = 0.0;
    std::string fluent_name;
    std::vector<Term> fluent_args;
    std::vector<std::shared_ptr<const NumExpr>> children;
};

struct Formula {
    enum class Kind {
        True,
        False,
        Atom,
        Equals,
        Not,
        And,
        Or,
        Imply,
        Forall,
        Exists,
        NumCompare
    };
    Kind kind = Kind::True;
    Atom atom;
    Term eq_lhs;
    Term eq_rhs;
    std::vector<TypedParam> vars;
    std::vector<std::shared_ptr<const Formula>> children;
    // For NumCompare: op is "=", "<", "<=", ">", ">="
    std::string cmp_op;
    std::shared_ptr<const NumExpr> num_lhs;
    std::shared_ptr<const NumExpr> num_rhs;
};

struct Effect {
    enum class Kind {
        Empty,
        Atom,
        NotAtom,
        And,
        When,
        Forall,
        NumericOp
    };
    Kind kind = Kind::Empty;
    Atom atom;
    std::shared_ptr<const Formula> condition;
    std::vector<TypedParam> vars;
    std::vector<std::shared_ptr<const Effect>> children;
    // For NumericOp: op is "increase", "decrease", "assign", "scale-up", "scale-down"
    std::string num_op;
    std::string fluent_name;
    std::vector<Term> fluent_args;
    std::shared_ptr<const NumExpr> num_expr;
};

struct PredicateDecl {
    std::string name;
    std::vector<TypedParam> params;
};

struct FunctionDecl {
    std::string name;
    std::vector<TypedParam> params;
    std::string return_type = "number";
};

struct DerivedDecl {
    PredicateDecl head;
    std::shared_ptr<const Formula> body;
};

struct ActionDecl {
    std::string name;
    std::vector<TypedParam> params;
    std::shared_ptr<const Formula> precondition;
    std::shared_ptr<const Effect> effect;
};

struct TypeDecl {
    std::string name;
    std::vector<std::string> parents; // empty -> defaults to "object"
};

struct DomainAST {
    std::string name;
    std::vector<std::string> requirements;
    std::vector<TypeDecl> types;
    std::vector<TypedParam> constants;
    std::vector<PredicateDecl> predicates;
    std::vector<FunctionDecl> functions;
    std::vector<DerivedDecl> derived_predicates;
    std::vector<ActionDecl> actions;
};

struct InitFluent {
    std::string func_name;
    std::vector<std::string> args;
    double value = 0.0;
};

struct ProblemAST {
    std::string name;
    std::string domain_name;
    std::vector<std::string> requirements;
    std::vector<TypedParam> objects;
    std::vector<Atom> init_pos_atoms;
    std::vector<Atom> init_neg_atoms;
    std::vector<InitFluent> init_fluents;
    std::shared_ptr<const Formula> goal;
    bool has_metric = false;
    std::string metric_sense; // "minimize" or "maximize"
    std::shared_ptr<const NumExpr> metric_expr;
};

} // namespace autoplan
