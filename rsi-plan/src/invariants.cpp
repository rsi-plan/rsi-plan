#include "invariants.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

constexpr int kCounted = -1;
constexpr std::size_t kMaxComponents = 6;
constexpr std::size_t kMaxCandidates = 2048;
constexpr std::size_t kMaxMappingsPerPair = 64;
constexpr std::size_t kMaxSolverSteps = 4096;

std::shared_ptr<const Formula> make_bool_formula(bool val) {
    auto f = std::make_shared<Formula>();
    f->kind = val ? Formula::Kind::True : Formula::Kind::False;
    return f;
}

std::shared_ptr<const Formula> nnf_transform(const Formula* f, bool negate) {
    if (!f) return make_bool_formula(!negate);

    switch (f->kind) {
        case Formula::Kind::True:
            return make_bool_formula(!negate);
        case Formula::Kind::False:
            return make_bool_formula(negate);
        case Formula::Kind::Atom:
        case Formula::Kind::Equals:
        case Formula::Kind::NumCompare: {
            auto copy = std::make_shared<Formula>(*f);
            if (!negate) return copy;
            auto not_f = std::make_shared<Formula>();
            not_f->kind = Formula::Kind::Not;
            not_f->children.push_back(std::move(copy));
            return not_f;
        }
        case Formula::Kind::Not:
            if (f->children.empty()) return make_bool_formula(!negate);
            return nnf_transform(f->children[0].get(), !negate);
        case Formula::Kind::Imply: {
            const Formula* lhs_f = (f->children.size() >= 1) ? f->children[0].get() : nullptr;
            const Formula* rhs_f = (f->children.size() >= 2) ? f->children[1].get() : nullptr;
            auto node = std::make_shared<Formula>();
            if (!negate) {
                node->kind = Formula::Kind::Or;
                node->children.push_back(nnf_transform(lhs_f, true));
                node->children.push_back(nnf_transform(rhs_f, false));
            } else {
                node->kind = Formula::Kind::And;
                node->children.push_back(nnf_transform(lhs_f, false));
                node->children.push_back(nnf_transform(rhs_f, true));
            }
            return node;
        }
        case Formula::Kind::And:
        case Formula::Kind::Or: {
            bool is_and = (f->kind == Formula::Kind::And) ? !negate : negate;
            auto node = std::make_shared<Formula>();
            node->kind = is_and ? Formula::Kind::And : Formula::Kind::Or;
            node->children.reserve(f->children.size());
            for (const auto& c : f->children) {
                node->children.push_back(nnf_transform(c.get(), negate));
            }
            return node;
        }
        case Formula::Kind::Forall:
        case Formula::Kind::Exists: {
            bool is_forall = (f->kind == Formula::Kind::Forall) ? !negate : negate;
            auto node = std::make_shared<Formula>();
            node->kind = is_forall ? Formula::Kind::Forall : Formula::Kind::Exists;
            node->vars = f->vars;
            if (!f->children.empty()) {
                node->children.push_back(nnf_transform(f->children[0].get(), negate));
            } else {
                node->children.push_back(make_bool_formula(!negate));
            }
            return node;
        }
    }
    return make_bool_formula(!negate);
}

struct NormTerm {
    bool is_var = false;
    int id = -1; // var_idx if is_var, else obj_id
    bool operator==(const NormTerm& o) const noexcept = default;
    bool operator<(const NormTerm& o) const noexcept {
        if (is_var != o.is_var) return is_var < o.is_var;
        return id < o.id;
    }
};

struct NormLit {
    int pred_id = -1;
    bool is_pos = true;
    std::vector<NormTerm> args;
};

struct NormEffect {
    bool is_add = true;
    int pred_id = -1;
    std::vector<NormTerm> args;
    std::vector<NormLit> cond_lits;
    std::vector<std::pair<NormTerm, NormTerm>> cond_eqs;
    std::vector<std::pair<NormTerm, NormTerm>> cond_neqs;
    bool has_unflattened_cond = false;
    std::vector<int> forall_vars; // var indices quantified for this effect
};

struct NormAction {
    bool impossible = false;
    int num_act_params = 0;
    std::vector<int> var_typespec_ids; // [var_idx] -> dense TypeSpec id
    std::vector<NormLit> pre_lits;
    std::vector<std::pair<NormTerm, NormTerm>> pre_eqs;
    std::vector<std::pair<NormTerm, NormTerm>> pre_neqs;
    std::vector<NormEffect> effects;
};

struct InvPart {
    int pred_id = -1;
    int counted_pos = -1;
    std::vector<int> args; // >= 0 for inv param index, kCounted (-1) for counted

    bool operator==(const InvPart& o) const noexcept {
        return pred_id == o.pred_id && counted_pos == o.counted_pos && args == o.args;
    }
    bool operator<(const InvPart& o) const noexcept {
        if (pred_id != o.pred_id) return pred_id < o.pred_id;
        if (counted_pos != o.counted_pos) return counted_pos < o.counted_pos;
        return args < o.args;
    }
};

struct InvCandidate {
    int arity = 0;
    std::vector<InvPart> parts; // sorted by pred_id, canonical param indices

    bool operator==(const InvCandidate& o) const noexcept {
        return arity == o.arity && parts == o.parts;
    }
};

struct InvCandidateHash {
    std::size_t operator()(const InvCandidate& c) const noexcept {
        std::uint64_t h = static_cast<std::uint64_t>(c.arity) * 0x9e3779b97f4a7c15ULL;
        for (const auto& p : c.parts) {
            h ^= static_cast<std::uint64_t>(p.pred_id) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
            h ^= static_cast<std::uint64_t>(p.counted_pos + 2) + 0xbf58476d1ce4e5b9ULL + (h << 6) + (h >> 2);
            for (int a : p.args) {
                h ^= static_cast<std::uint64_t>(a + 3) + 0x94d049bb133111ebULL + (h << 6) + (h >> 2);
            }
        }
        return static_cast<std::size_t>(h);
    }
};

InvCandidate canonicalize_candidate(std::vector<InvPart> parts) {
    std::sort(parts.begin(), parts.end(), [](const InvPart& a, const InvPart& b) {
        return a.pred_id < b.pred_id;
    });

    std::unordered_map<int, int> remap;
    int next_param = 0;
    for (auto& part : parts) {
        for (int& a : part.args) {
            if (a == kCounted) continue;
            auto it = remap.find(a);
            if (it == remap.end()) {
                int nid = next_param++;
                remap.emplace(a, nid);
                a = nid;
            } else {
                a = it->second;
            }
        }
    }
    InvCandidate res;
    res.arity = next_param;
    res.parts = std::move(parts);
    return res;
}

class TypeEnv {
public:
    void init(const DomainAST& domain, const ProblemAST& problem) {
        int obj_tid = get_or_add_type("object");
        for (const auto& td : domain.types) {
            int tid = get_or_add_type(td.name);
            if (td.parents.empty()) {
                if (tid != obj_tid) type_parents_[static_cast<std::size_t>(tid)].push_back(obj_tid);
            } else {
                for (const auto& pname : td.parents) {
                    int pid = get_or_add_type(pname);
                    if (tid != pid) type_parents_[static_cast<std::size_t>(tid)].push_back(pid);
                }
            }
        }
        const int num_types = static_cast<int>(id_to_type_.size());
        for (int t = 0; t < num_types; ++t) {
            if (t != obj_tid && type_parents_[static_cast<std::size_t>(t)].empty()) {
                type_parents_[static_cast<std::size_t>(t)].push_back(obj_tid);
            }
        }

        type_is_subtype_.assign(static_cast<std::size_t>(num_types),
                                std::vector<bool>(static_cast<std::size_t>(num_types), false));
        for (int t = 0; t < num_types; ++t) {
            std::vector<int> st{t};
            type_is_subtype_[static_cast<std::size_t>(t)][static_cast<std::size_t>(t)] = true;
            while (!st.empty()) {
                int cur = st.back();
                st.pop_back();
                for (int p : type_parents_[static_cast<std::size_t>(cur)]) {
                    if (!type_is_subtype_[static_cast<std::size_t>(t)][static_cast<std::size_t>(p)]) {
                        type_is_subtype_[static_cast<std::size_t>(t)][static_cast<std::size_t>(p)] = true;
                        st.push_back(p);
                    }
                }
            }
        }

        auto add_obj = [&](const TypedParam& tp) {
            int oid = -1;
            auto it = obj_to_id_.find(tp.name);
            if (it == obj_to_id_.end()) {
                oid = static_cast<int>(id_to_obj_.size());
                obj_to_id_[tp.name] = oid;
                id_to_obj_.push_back(tp.name);
                obj_declared_types_.emplace_back();
            } else {
                oid = it->second;
            }
            for (const auto& tname : tp.type.types) {
                int tid = get_or_add_type(tname);
                obj_declared_types_[static_cast<std::size_t>(oid)].push_back(tid);
            }
        };

        for (const auto& c : domain.constants) add_obj(c);
        for (const auto& o : problem.objects) add_obj(o);

        const std::size_t total_types = id_to_type_.size();
        objects_of_type_.resize(total_types);
        const int num_objs = static_cast<int>(id_to_obj_.size());
        obj_belongs_to_type_.assign(static_cast<std::size_t>(num_objs),
                                    std::vector<bool>(total_types, false));

        for (int oid = 0; oid < num_objs; ++oid) {
            for (int dt : obj_declared_types_[static_cast<std::size_t>(oid)]) {
                for (std::size_t sup = 0; sup < total_types; ++sup) {
                    if (type_is_subtype_[static_cast<std::size_t>(dt)][sup]) {
                        obj_belongs_to_type_[static_cast<std::size_t>(oid)][sup] = true;
                    }
                }
            }
            for (std::size_t tid = 0; tid < total_types; ++tid) {
                if (obj_belongs_to_type_[static_cast<std::size_t>(oid)][tid]) {
                    objects_of_type_[tid].push_back(oid);
                }
            }
        }
    }

    int intern_obj_fallback(const std::string& name) {
        auto it = obj_to_id_.find(name);
        if (it != obj_to_id_.end()) return it->second;
        int oid = static_cast<int>(id_to_obj_.size());
        obj_to_id_[name] = oid;
        id_to_obj_.push_back(name);
        obj_belongs_to_type_.emplace_back(id_to_type_.size(), false);
        int obj_tid = type_to_id_.at("object");
        obj_belongs_to_type_.back()[static_cast<std::size_t>(obj_tid)] = true;
        objects_of_type_[static_cast<std::size_t>(obj_tid)].push_back(oid);
        return oid;
    }

    int lookup_obj(const std::string& name) const {
        auto it = obj_to_id_.find(name);
        return (it != obj_to_id_.end()) ? it->second : -1;
    }

    int intern_typespec(const TypeSpec& ts) {
        std::vector<int> tids;
        tids.reserve(ts.types.size());
        for (const auto& tname : ts.types) {
            auto it = type_to_id_.find(tname);
            if (it != type_to_id_.end()) {
                tids.push_back(it->second);
            }
        }
        std::sort(tids.begin(), tids.end());
        tids.erase(std::unique(tids.begin(), tids.end()), tids.end());

        for (std::size_t i = 0; i < typespecs_.size(); ++i) {
            if (typespecs_[i] == tids) return static_cast<int>(i);
        }

        int id = static_cast<int>(typespecs_.size());
        typespecs_.push_back(tids);

        std::vector<int> objs;
        for (int tid : tids) {
            const auto& v = objects_of_type_[static_cast<std::size_t>(tid)];
            objs.insert(objs.end(), v.begin(), v.end());
        }
        std::sort(objs.begin(), objs.end());
        objs.erase(std::unique(objs.begin(), objs.end()), objs.end());
        typespec_objects_.push_back(std::move(objs));
        return id;
    }

    bool typespec_has_objects(int ts_id) const {
        return !typespec_objects_[static_cast<std::size_t>(ts_id)].empty();
    }

    bool obj_matches_typespec(int oid, int ts_id) const {
        if (oid < 0 || static_cast<std::size_t>(oid) >= obj_belongs_to_type_.size()) return false;
        for (int tid : typespecs_[static_cast<std::size_t>(ts_id)]) {
            if (obj_belongs_to_type_[static_cast<std::size_t>(oid)][static_cast<std::size_t>(tid)]) {
                return true;
            }
        }
        return false;
    }

    bool typespecs_overlap(int ts1, int ts2) const {
        if (ts1 == ts2) return typespec_has_objects(ts1);
        const auto& a = typespec_objects_[static_cast<std::size_t>(ts1)];
        const auto& b = typespec_objects_[static_cast<std::size_t>(ts2)];
        std::size_t i = 0, j = 0;
        while (i < a.size() && j < b.size()) {
            if (a[i] == b[j]) return true;
            if (a[i] < b[j]) ++i;
            else ++j;
        }
        return false;
    }

    // Returns true if every object matching sub_ts also matches sup_ts.
    bool typespec_is_subset(int sub_ts, int sup_ts) const {
        if (sub_ts == sup_ts) return true;
        const auto& sub_objs = typespec_objects_[static_cast<std::size_t>(sub_ts)];
        const auto& sup_objs = typespec_objects_[static_cast<std::size_t>(sup_ts)];
        if (sub_objs.size() > sup_objs.size()) return false;
        return std::includes(sup_objs.begin(), sup_objs.end(), sub_objs.begin(), sub_objs.end());
    }

private:
    int get_or_add_type(const std::string& name) {
        auto it = type_to_id_.find(name);
        if (it != type_to_id_.end()) return it->second;
        int id = static_cast<int>(id_to_type_.size());
        type_to_id_[name] = id;
        id_to_type_.push_back(name);
        type_parents_.emplace_back();
        return id;
    }

    std::unordered_map<std::string, int> type_to_id_;
    std::vector<std::string> id_to_type_;
    std::vector<std::vector<int>> type_parents_;
    std::vector<std::vector<bool>> type_is_subtype_;

    std::unordered_map<std::string, int> obj_to_id_;
    std::vector<std::string> id_to_obj_;
    std::vector<std::vector<int>> obj_declared_types_;
    std::vector<std::vector<int>> objects_of_type_;
    std::vector<std::vector<bool>> obj_belongs_to_type_;

    std::vector<std::vector<int>> typespecs_;
    std::vector<std::vector<int>> typespec_objects_;
};

// Compact symbol ID encoding for ConstraintSystem:
// [0, num_inv_params) -> invariant parameters
// [num_inv_params, num_inv_params + num_vars) -> action & quantified variables
// [num_inv_params + num_vars, ...) -> constants (obj_id)
struct SymContext {
    int num_inv_params = 0;
    int num_vars = 0;

    int inv_sym(int p) const noexcept { return p; }
    int var_sym(int v) const noexcept { return num_inv_params + v; }
    int const_sym(int o) const noexcept { return num_inv_params + num_vars + o; }
    int term_sym(const NormTerm& t) const noexcept {
        return t.is_var ? var_sym(t.id) : const_sym(t.id);
    }

    bool is_inv(int s) const noexcept { return s < num_inv_params; }
    bool is_var(int s) const noexcept { return s >= num_inv_params && s < num_inv_params + num_vars; }
    bool is_const(int s) const noexcept { return s >= num_inv_params + num_vars; }
    int to_var(int s) const noexcept { return s - num_inv_params; }
    int to_const(int s) const noexcept { return s - (num_inv_params + num_vars); }
};

using EqPair = std::pair<int, int>;
using EqConj = std::vector<EqPair>;
using EqDNF = std::vector<EqConj>;
using IneqDisj = std::vector<EqPair>;

struct ConstraintSolver {
    const SymContext& ctx;
    const TypeEnv& type_env;
    const std::vector<int>& var_ts; // size >= ctx.num_vars

    EqConj unit_eqs;
    std::vector<EqDNF> dnfs;
    std::vector<IneqDisj> ineq_disjs;
    std::vector<int> not_constant_vars; // var indices (not sym IDs)
    // Pairs (del_forall_var, threat_vars...) checked via class membership:
    // Any del_forall_var in class with threat_var or const must cover its type.
    std::vector<std::uint8_t> is_del_forall_var;
    std::vector<std::uint8_t> is_threat_var;

    // Union-Find with undo trail
    std::vector<int> parent;
    std::vector<int> rank;
    std::vector<int> rep_const; // -1 or obj_id
    std::vector<std::vector<int>> class_vars;

    bool has_conflict = false;
    std::size_t steps = 0;

    ConstraintSolver(const SymContext& c,
                     const TypeEnv& te,
                     const std::vector<int>& vts,
                     int max_const_id)
        : ctx(c), type_env(te), var_ts(vts) {
        const int total_syms = ctx.num_inv_params + ctx.num_vars + max_const_id + 1;
        parent.resize(static_cast<std::size_t>(total_syms));
        rank.assign(static_cast<std::size_t>(total_syms), 0);
        rep_const.assign(static_cast<std::size_t>(total_syms), -1);
        class_vars.resize(static_cast<std::size_t>(total_syms));
        for (int s = 0; s < total_syms; ++s) {
            parent[static_cast<std::size_t>(s)] = s;
            if (ctx.is_var(s)) {
                class_vars[static_cast<std::size_t>(s)].push_back(ctx.to_var(s));
            } else if (ctx.is_const(s)) {
                rep_const[static_cast<std::size_t>(s)] = ctx.to_const(s);
            }
        }
    }

    int find(int x) const noexcept {
        while (parent[static_cast<std::size_t>(x)] != x) {
            x = parent[static_cast<std::size_t>(x)];
        }
        return x;
    }

    // Store full undo entries so rep_const & rank restoration is exact.
    struct UndoEntry {
        int child = -1;
        int parent = -1;
        int old_parent_rank = 0;
        int old_parent_const = -1;
        std::size_t child_vars_count = 0;
    };
    std::vector<UndoEntry> undo_stack;

    std::size_t save_mark() const noexcept { return undo_stack.size(); }

    void undo_to(std::size_t m) {
        while (undo_stack.size() > m) {
            const UndoEntry e = undo_stack.back();
            undo_stack.pop_back();
            parent[static_cast<std::size_t>(e.child)] = e.child;
            rank[static_cast<std::size_t>(e.parent)] = e.old_parent_rank;
            rep_const[static_cast<std::size_t>(e.parent)] = e.old_parent_const;
            auto& pvars = class_vars[static_cast<std::size_t>(e.parent)];
            pvars.resize(pvars.size() - e.child_vars_count);
        }
    }

    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) return true;

        int ca = rep_const[static_cast<std::size_t>(ra)];
        int cb = rep_const[static_cast<std::size_t>(rb)];
        if (ca >= 0 && cb >= 0 && ca != cb) {
            return false; // two distinct constants equated
        }
        int merged_const = (ca >= 0) ? ca : cb;

        // Check type compatibility & not_constant
        const auto& va = class_vars[static_cast<std::size_t>(ra)];
        const auto& vb = class_vars[static_cast<std::size_t>(rb)];
        if (merged_const >= 0) {
            for (int v : va) {
                if (!type_env.obj_matches_typespec(merged_const, var_ts[static_cast<std::size_t>(v)])) {
                    return false;
                }
            }
            for (int v : vb) {
                if (!type_env.obj_matches_typespec(merged_const, var_ts[static_cast<std::size_t>(v)])) {
                    return false;
                }
            }
        }
        for (int v1 : va) {
            for (int v2 : vb) {
                if (!type_env.typespecs_overlap(var_ts[static_cast<std::size_t>(v1)],
                                                var_ts[static_cast<std::size_t>(v2)])) {
                    return false;
                }
            }
        }

        if (rank[static_cast<std::size_t>(ra)] < rank[static_cast<std::size_t>(rb)]) {
            std::swap(ra, rb);
        }
        undo_stack.push_back(UndoEntry{
            rb,
            ra,
            rank[static_cast<std::size_t>(ra)],
            rep_const[static_cast<std::size_t>(ra)],
            class_vars[static_cast<std::size_t>(rb)].size()
        });

        parent[static_cast<std::size_t>(rb)] = ra;
        if (rank[static_cast<std::size_t>(ra)] == rank[static_cast<std::size_t>(rb)]) {
            ++rank[static_cast<std::size_t>(ra)];
        }
        rep_const[static_cast<std::size_t>(ra)] = merged_const;
        auto& dst = class_vars[static_cast<std::size_t>(ra)];
        const auto& src = class_vars[static_cast<std::size_t>(rb)];
        dst.insert(dst.end(), src.begin(), src.end());
        return true;
    }

    bool check_constraints_partial() const {
        for (int v : not_constant_vars) {
            int rv = find(ctx.var_sym(v));
            if (rep_const[static_cast<std::size_t>(rv)] >= 0) return false;
        }
        if (!is_del_forall_var.empty()) {
            // For every del_forall_var q: any threat_var v (or constant) in same class
            // must have its type covered by q's type.
            for (int q = 0; q < ctx.num_vars; ++q) {
                if (!is_del_forall_var[static_cast<std::size_t>(q)]) continue;
                int rq = find(ctx.var_sym(q));
                int q_ts = var_ts[static_cast<std::size_t>(q)];
                int rc = rep_const[static_cast<std::size_t>(rq)];
                if (rc >= 0 && !type_env.obj_matches_typespec(rc, q_ts)) {
                    return false;
                }
                for (int ov : class_vars[static_cast<std::size_t>(rq)]) {
                    if (ov < static_cast<int>(is_threat_var.size()) &&
                        is_threat_var[static_cast<std::size_t>(ov)]) {
                        if (!type_env.typespec_is_subset(var_ts[static_cast<std::size_t>(ov)], q_ts)) {
                            return false;
                        }
                    }
                }
            }
        }
        for (const auto& disj : ineq_disjs) {
            bool ok = false;
            for (const auto& [a, b] : disj) {
                if (find(a) != find(b)) {
                    ok = true;
                    break;
                }
            }
            if (!ok) return false;
        }
        return true;
    }

    bool apply_conj(const EqConj& conj) {
        for (const auto& [a, b] : conj) {
            if (!unite(a, b)) return false;
        }
        return check_constraints_partial();
    }

    bool solve_dfs(std::size_t idx, bool timeout_result) {
        if (steps >= kMaxSolverSteps) {
            return timeout_result;
        }
        ++steps;
        if (idx == dnfs.size()) {
            return true;
        }
        const EqDNF& dnf = dnfs[idx];
        for (const EqConj& conj : dnf) {
            std::size_t m = save_mark();
            if (apply_conj(conj)) {
                if (solve_dfs(idx + 1, timeout_result)) {
                    return true;
                }
            }
            undo_to(m);
            if (steps >= kMaxSolverSteps) {
                return timeout_result;
            }
        }
        return false;
    }

    bool is_solvable(bool timeout_result) {
        if (has_conflict) return false;
        for (const auto& dnf : dnfs) {
            if (dnf.empty()) return false;
        }
        if (!apply_conj(unit_eqs)) return false;

        std::sort(dnfs.begin(), dnfs.end(), [](const EqDNF& a, const EqDNF& b) {
            return a.size() < b.size();
        });
        return solve_dfs(0, timeout_result);
    }
};

class InvariantFinder {
public:
    InvariantFinder(const DomainAST& domain,
                    const ProblemAST& problem,
                    ResourceGuard& guard,
                    double time_budget_sec)
        : domain_(domain),
          problem_(problem),
          guard_(guard),
          time_budget_sec_(time_budget_sec),
          start_time_(std::chrono::steady_clock::now()) {}

    std::vector<LiftedInvariant> run() {
        type_env_.init(domain_, problem_);
        build_predicates_and_actions();
        seed_candidates();

        std::vector<LiftedInvariant> result;
        while (!queue_.empty()) {
            guard_.check_periodic();
            if (budget_exceeded()) {
                break;
            }
            InvCandidate cand = std::move(queue_.front());
            queue_.pop_front();

            if (check_balance(cand)) {
                // Skip trivial 1-part fixed-key candidates (always instantiate to <= 1 fact).
                if (cand.parts.size() == 1 && cand.parts[0].counted_pos == -1) {
                    continue;
                }
                result.push_back(to_lifted_invariant(cand));
            }
        }
        return result;
    }

private:
    const DomainAST& domain_;
    const ProblemAST& problem_;
    ResourceGuard& guard_;
    double time_budget_sec_;
    std::chrono::steady_clock::time_point start_time_;

    TypeEnv type_env_;
    int max_const_id_ = 0;

    std::unordered_map<std::string, int> pred_to_id_;
    std::vector<std::string> id_to_pred_;
    std::vector<int> pred_arity_;
    std::vector<bool> is_derived_;
    std::vector<bool> is_fluent_;

    // Static irreflexivity & reachability from init_pos_atoms
    std::vector<bool> pred_has_any_init_;
    std::vector<std::vector<std::vector<int>>> static_tuples_;
    std::vector<std::vector<std::vector<bool>>> static_can_be_equal_; // [pred][i][j]

    std::vector<NormAction> actions_;
    std::vector<std::vector<int>> pred_to_add_actions_; // pred_id -> unique action indices

    std::deque<InvCandidate> queue_;
    std::unordered_set<InvCandidate, InvCandidateHash> seen_candidates_;

    bool budget_exceeded() const {
        if (time_budget_sec_ <= 0.0) return false;
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration<double>(now - start_time_).count() >= time_budget_sec_;
    }

    int register_pred(const std::string& name, int arity, bool derived) {
        auto it = pred_to_id_.find(name);
        if (it != pred_to_id_.end()) return it->second;
        int pid = static_cast<int>(id_to_pred_.size());
        pred_to_id_[name] = pid;
        id_to_pred_.push_back(name);
        pred_arity_.push_back(arity);
        is_derived_.push_back(derived);
        is_fluent_.push_back(false);
        return pid;
    }

    void mark_modified_predicates(const Effect* eff) {
        if (!eff) return;
        switch (eff->kind) {
            case Effect::Kind::Empty:
            case Effect::Kind::NumericOp:
                break;
            case Effect::Kind::Atom:
            case Effect::Kind::NotAtom: {
                auto it = pred_to_id_.find(eff->atom.predicate);
                if (it != pred_to_id_.end()) {
                    is_fluent_[static_cast<std::size_t>(it->second)] = true;
                }
                break;
            }
            case Effect::Kind::And:
            case Effect::Kind::Forall:
            case Effect::Kind::When:
                for (const auto& c : eff->children) {
                    mark_modified_predicates(c.get());
                }
                break;
        }
    }

    NormTerm resolve_norm_term(const Term& t, const std::unordered_map<std::string, int>& vmap) {
        if (t.is_var) {
            auto it = vmap.find(t.name);
            if (it != vmap.end()) {
                return NormTerm{true, it->second};
            }
            // Fallback for malformed unbound var
            return NormTerm{false, type_env_.intern_obj_fallback(t.name)};
        }
        int oid = type_env_.intern_obj_fallback(t.name);
        if (oid > max_const_id_) max_const_id_ = oid;
        return NormTerm{false, oid};
    }

    void extract_conjunction(const Formula* f,
                             const std::unordered_map<std::string, int>& vmap,
                             std::vector<NormLit>& out_lits,
                             std::vector<std::pair<NormTerm, NormTerm>>& out_eqs,
                             std::vector<std::pair<NormTerm, NormTerm>>& out_neqs,
                             bool& out_unsat,
                             bool& out_has_unflattened) {
        if (!f || out_unsat) return;
        switch (f->kind) {
            case Formula::Kind::True:
                break;
            case Formula::Kind::False:
                out_unsat = true;
                break;
            case Formula::Kind::And:
                for (const auto& c : f->children) {
                    extract_conjunction(c.get(), vmap, out_lits, out_eqs, out_neqs,
                                        out_unsat, out_has_unflattened);
                    if (out_unsat) return;
                }
                break;
            case Formula::Kind::Or:
                if (f->children.empty()) {
                    out_unsat = true;
                } else if (f->children.size() == 1) {
                    extract_conjunction(f->children[0].get(), vmap, out_lits, out_eqs, out_neqs,
                                        out_unsat, out_has_unflattened);
                } else {
                    out_has_unflattened = true;
                }
                break;
            case Formula::Kind::Atom: {
                auto it = pred_to_id_.find(f->atom.predicate);
                if (it == pred_to_id_.end()) {
                    out_has_unflattened = true;
                    break;
                }
                NormLit lit;
                lit.pred_id = it->second;
                lit.is_pos = true;
                lit.args.reserve(f->atom.args.size());
                for (const auto& a : f->atom.args) {
                    lit.args.push_back(resolve_norm_term(a, vmap));
                }
                out_lits.push_back(std::move(lit));
                break;
            }
            case Formula::Kind::Not:
                if (f->children.size() == 1) {
                    const Formula* inner = f->children[0].get();
                    if (inner->kind == Formula::Kind::Atom) {
                        auto it = pred_to_id_.find(inner->atom.predicate);
                        if (it == pred_to_id_.end()) {
                            out_has_unflattened = true;
                            break;
                        }
                        NormLit lit;
                        lit.pred_id = it->second;
                        lit.is_pos = false;
                        lit.args.reserve(inner->atom.args.size());
                        for (const auto& a : inner->atom.args) {
                            lit.args.push_back(resolve_norm_term(a, vmap));
                        }
                        out_lits.push_back(std::move(lit));
                    } else if (inner->kind == Formula::Kind::Equals) {
                        out_neqs.emplace_back(resolve_norm_term(inner->eq_lhs, vmap),
                                              resolve_norm_term(inner->eq_rhs, vmap));
                    } else {
                        out_has_unflattened = true;
                    }
                }
                break;
            case Formula::Kind::Equals:
                out_eqs.emplace_back(resolve_norm_term(f->eq_lhs, vmap),
                                     resolve_norm_term(f->eq_rhs, vmap));
                break;
            case Formula::Kind::Imply:
            case Formula::Kind::Forall:
            case Formula::Kind::Exists:
            case Formula::Kind::NumCompare:
                out_has_unflattened = true;
                break;
        }
    }

    void decompose_effect(const Effect* e,
                          NormAction& act,
                          std::unordered_map<std::string, int>& vmap,
                          std::vector<NormLit>& cond_lits,
                          std::vector<std::pair<NormTerm, NormTerm>>& cond_eqs,
                          std::vector<std::pair<NormTerm, NormTerm>>& cond_neqs,
                          bool has_unflattened,
                          std::vector<int>& forall_vars) {
        if (!e) return;
        switch (e->kind) {
            case Effect::Kind::Empty:
            case Effect::Kind::NumericOp:
                break;
            case Effect::Kind::Atom:
            case Effect::Kind::NotAtom: {
                auto it = pred_to_id_.find(e->atom.predicate);
                if (it == pred_to_id_.end()) break;
                int pid = it->second;
                if (is_derived_[static_cast<std::size_t>(pid)]) break;

                NormEffect ne;
                ne.is_add = (e->kind == Effect::Kind::Atom);
                ne.pred_id = pid;
                ne.args.reserve(e->atom.args.size());
                for (const auto& a : e->atom.args) {
                    ne.args.push_back(resolve_norm_term(a, vmap));
                }
                ne.cond_lits = cond_lits;
                ne.cond_eqs = cond_eqs;
                ne.cond_neqs = cond_neqs;
                ne.has_unflattened_cond = has_unflattened;
                ne.forall_vars = forall_vars;
                act.effects.push_back(std::move(ne));
                break;
            }
            case Effect::Kind::And:
                for (const auto& c : e->children) {
                    decompose_effect(c.get(), act, vmap, cond_lits, cond_eqs, cond_neqs,
                                     has_unflattened, forall_vars);
                }
                break;
            case Effect::Kind::When: {
                const std::size_t old_lits = cond_lits.size();
                const std::size_t old_eqs = cond_eqs.size();
                const std::size_t old_neqs = cond_neqs.size();
                bool unsat = false;
                bool local_unflat = has_unflattened;
                auto nnf_cond = nnf_transform(e->condition.get(), false);
                extract_conjunction(nnf_cond.get(), vmap, cond_lits, cond_eqs, cond_neqs,
                                    unsat, local_unflat);
                if (!unsat) {
                    for (const auto& c : e->children) {
                        decompose_effect(c.get(), act, vmap, cond_lits, cond_eqs, cond_neqs,
                                         local_unflat, forall_vars);
                    }
                }
                cond_lits.resize(old_lits);
                cond_eqs.resize(old_eqs);
                cond_neqs.resize(old_neqs);
                break;
            }
            case Effect::Kind::Forall: {
                bool empty_dom = false;
                std::vector<std::pair<std::string, std::pair<bool, int>>> saved;
                saved.reserve(e->vars.size());
                const std::size_t old_fv_size = forall_vars.size();
                for (const auto& v : e->vars) {
                    int ts_id = type_env_.intern_typespec(v.type);
                    if (!type_env_.typespec_has_objects(ts_id)) {
                        empty_dom = true;
                        break;
                    }
                    int vidx = static_cast<int>(act.var_typespec_ids.size());
                    act.var_typespec_ids.push_back(ts_id);
                    auto it = vmap.find(v.name);
                    if (it != vmap.end()) {
                        saved.push_back({v.name, {true, it->second}});
                        it->second = vidx;
                    } else {
                        saved.push_back({v.name, {false, -1}});
                        vmap[v.name] = vidx;
                    }
                    forall_vars.push_back(vidx);
                }
                if (!empty_dom) {
                    for (const auto& c : e->children) {
                        decompose_effect(c.get(), act, vmap, cond_lits, cond_eqs, cond_neqs,
                                         has_unflattened, forall_vars);
                    }
                }
                forall_vars.resize(old_fv_size);
                for (const auto& sv : saved) {
                    if (sv.second.first) vmap[sv.first] = sv.second.second;
                    else vmap.erase(sv.first);
                }
                break;
            }
        }
    }

    void build_predicates_and_actions() {
        for (const auto& p : domain_.predicates) {
            register_pred(p.name, static_cast<int>(p.params.size()), false);
        }
        for (const auto& d : domain_.derived_predicates) {
            register_pred(d.head.name, static_cast<int>(d.head.params.size()), true);
        }
        for (const auto& act : domain_.actions) {
            mark_modified_predicates(act.effect.get());
        }

        const int num_preds = static_cast<int>(id_to_pred_.size());
        pred_has_any_init_.assign(static_cast<std::size_t>(num_preds), false);
        static_tuples_.resize(static_cast<std::size_t>(num_preds));
        static_can_be_equal_.resize(static_cast<std::size_t>(num_preds));
        for (int p = 0; p < num_preds; ++p) {
            int ar = pred_arity_[static_cast<std::size_t>(p)];
            static_can_be_equal_[static_cast<std::size_t>(p)].assign(
                static_cast<std::size_t>(ar),
                std::vector<bool>(static_cast<std::size_t>(ar), false));
        }

        for (const auto& atom : problem_.init_pos_atoms) {
            auto it = pred_to_id_.find(atom.predicate);
            if (it == pred_to_id_.end()) continue;
            int pid = it->second;
            pred_has_any_init_[static_cast<std::size_t>(pid)] = true;
            std::vector<int> tup;
            tup.reserve(atom.args.size());
            for (const auto& t : atom.args) {
                int oid = type_env_.intern_obj_fallback(t.name);
                if (oid > max_const_id_) max_const_id_ = oid;
                tup.push_back(oid);
            }
            if (!is_fluent_[static_cast<std::size_t>(pid)] &&
                !is_derived_[static_cast<std::size_t>(pid)]) {
                const int ar = pred_arity_[static_cast<std::size_t>(pid)];
                if (static_cast<int>(tup.size()) == ar) {
                    for (int i = 0; i < ar; ++i) {
                        for (int j = i + 1; j < ar; ++j) {
                            if (tup[static_cast<std::size_t>(i)] == tup[static_cast<std::size_t>(j)]) {
                                static_can_be_equal_[static_cast<std::size_t>(pid)]
                                    [static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = true;
                                static_can_be_equal_[static_cast<std::size_t>(pid)]
                                    [static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] = true;
                            }
                        }
                    }
                    static_tuples_[static_cast<std::size_t>(pid)].push_back(std::move(tup));
                }
            }
        }

        pred_to_add_actions_.resize(static_cast<std::size_t>(num_preds));
        actions_.resize(domain_.actions.size());

        for (std::size_t ai = 0; ai < domain_.actions.size(); ++ai) {
            const ActionDecl& dact = domain_.actions[ai];
            NormAction& act = actions_[ai];
            act.num_act_params = static_cast<int>(dact.params.size());

            std::unordered_map<std::string, int> vmap;
            vmap.reserve(dact.params.size());
            for (std::size_t pi = 0; pi < dact.params.size(); ++pi) {
                int ts_id = type_env_.intern_typespec(dact.params[pi].type);
                if (!type_env_.typespec_has_objects(ts_id)) {
                    act.impossible = true;
                }
                act.var_typespec_ids.push_back(ts_id);
                vmap[dact.params[pi].name] = static_cast<int>(pi);
            }
            if (act.impossible) continue;

            bool unsat = false;
            bool pre_unflat = false;
            auto nnf_pre = nnf_transform(dact.precondition.get(), false);
            extract_conjunction(nnf_pre.get(), vmap, act.pre_lits, act.pre_eqs, act.pre_neqs,
                                unsat, pre_unflat);
            if (unsat) {
                act.impossible = true;
                continue;
            }

            // Static precondition checks & irreflexivity propagation
            for (const auto& lit : act.pre_lits) {
                if (!lit.is_pos) continue;
                const std::size_t up = static_cast<std::size_t>(lit.pred_id);
                if (is_fluent_[up] || is_derived_[up]) continue;
                if (!pred_has_any_init_[up]) {
                    act.impossible = true;
                    break;
                }
                const int ar = static_cast<int>(lit.args.size());
                if (ar != pred_arity_[up]) continue;
                // Check constant-match existence in static tuples
                for (int pos = 0; pos < ar; ++pos) {
                    if (!lit.args[static_cast<std::size_t>(pos)].is_var) {
                        int cid = lit.args[static_cast<std::size_t>(pos)].id;
                        bool found = false;
                        for (const auto& tup : static_tuples_[up]) {
                            if (tup[static_cast<std::size_t>(pos)] == cid) {
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            act.impossible = true;
                            break;
                        }
                    }
                }
                if (act.impossible) break;

                for (int i = 0; i < ar; ++i) {
                    for (int j = i + 1; j < ar; ++j) {
                        if (!static_can_be_equal_[up][static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) {
                            act.pre_neqs.emplace_back(lit.args[static_cast<std::size_t>(i)],
                                                      lit.args[static_cast<std::size_t>(j)]);
                        }
                    }
                }
            }
            if (act.impossible) continue;

            std::vector<NormLit> cond_lits;
            std::vector<std::pair<NormTerm, NormTerm>> cond_eqs;
            std::vector<std::pair<NormTerm, NormTerm>> cond_neqs;
            std::vector<int> forall_vars;
            decompose_effect(dact.effect.get(), act, vmap, cond_lits, cond_eqs, cond_neqs,
                             false, forall_vars);

            for (const auto& eff : act.effects) {
                if (eff.is_add) {
                    auto& list = pred_to_add_actions_[static_cast<std::size_t>(eff.pred_id)];
                    if (list.empty() || list.back() != static_cast<int>(ai)) {
                        list.push_back(static_cast<int>(ai));
                    }
                }
            }
        }
    }

    void enqueue_candidate(InvCandidate cand) {
        if (seen_candidates_.size() >= kMaxCandidates) return;
        if (cand.parts.size() > kMaxComponents) return;
        if (seen_candidates_.insert(cand).second) {
            queue_.push_back(std::move(cand));
        }
    }

    void seed_candidates() {
        const int num_preds = static_cast<int>(id_to_pred_.size());
        for (int pid = 0; pid < num_preds; ++pid) {
            if (!is_fluent_[static_cast<std::size_t>(pid)] ||
                is_derived_[static_cast<std::size_t>(pid)]) {
                continue;
            }
            const int ar = pred_arity_[static_cast<std::size_t>(pid)];
            // 1. All arguments fixed (counted_pos = -1) — also handles 0-ary predicates
            {
                InvPart p;
                p.pred_id = pid;
                p.counted_pos = -1;
                p.args.resize(static_cast<std::size_t>(ar));
                for (int i = 0; i < ar; ++i) p.args[static_cast<std::size_t>(i)] = i;
                enqueue_candidate(canonicalize_candidate({std::move(p)}));
            }
            // 2. One argument counted
            for (int omitted = 0; omitted < ar; ++omitted) {
                InvPart p;
                p.pred_id = pid;
                p.counted_pos = omitted;
                p.args.resize(static_cast<std::size_t>(ar));
                int next_idx = 0;
                for (int i = 0; i < ar; ++i) {
                    p.args[static_cast<std::size_t>(i)] = (i == omitted) ? kCounted : (next_idx++);
                }
                enqueue_candidate(canonicalize_candidate({std::move(p)}));
            }
            if (seen_candidates_.size() >= kMaxCandidates) break;
        }
    }

    static const InvPart* find_part(const InvCandidate& cand, int pred_id) {
        for (const auto& p : cand.parts) {
            if (p.pred_id == pred_id) return &p;
        }
        return nullptr;
    }

    static void add_cover_eqs(const SymContext& ctx,
                              const InvPart& part,
                              const std::vector<NormTerm>& args,
                              EqConj& out) {
        const int n = static_cast<int>(part.args.size());
        for (int pos = 0; pos < n; ++pos) {
            const int inv_p = part.args[static_cast<std::size_t>(pos)];
            if (inv_p != kCounted && pos < static_cast<int>(args.size())) {
                out.emplace_back(ctx.inv_sym(inv_p), ctx.term_sym(args[static_cast<std::size_t>(pos)]));
            }
        }
    }

    static bool add_inequality(const SymContext& ctx,
                               int pred1,
                               const std::vector<NormTerm>& args1,
                               int pred2,
                               const std::vector<NormTerm>& args2,
                               ConstraintSolver& solver) {
        if (pred1 != pred2) return true; // different predicates are always distinct atoms
        if (args1.size() != args2.size()) return true;
        if (args1.empty()) return false; // identical 0-ary atom
        IneqDisj disj;
        disj.reserve(args1.size());
        for (std::size_t i = 0; i < args1.size(); ++i) {
            disj.emplace_back(ctx.term_sym(args1[i]), ctx.term_sym(args2[i]));
        }
        solver.ineq_disjs.push_back(std::move(disj));
        return true;
    }

    static void add_conjunction_sat(const SymContext& ctx,
                                    const std::vector<const std::vector<NormLit>*>& lit_lists,
                                    ConstraintSolver& solver) {
        std::unordered_map<int, std::vector<const NormLit*>> pos_by_pred;
        std::unordered_map<int, std::vector<const NormLit*>> neg_by_pred;
        for (const auto* lst : lit_lists) {
            for (const auto& lit : *lst) {
                if (lit.is_pos) pos_by_pred[lit.pred_id].push_back(&lit);
                else neg_by_pred[lit.pred_id].push_back(&lit);
            }
        }
        for (const auto& [pid, pos_vec] : pos_by_pred) {
            auto nit = neg_by_pred.find(pid);
            if (nit == neg_by_pred.end()) continue;
            for (const NormLit* pl : pos_vec) {
                for (const NormLit* nl : nit->second) {
                    if (pl->args.empty()) {
                        solver.has_conflict = true;
                        return;
                    }
                    IneqDisj disj;
                    const std::size_t n = std::min(pl->args.size(), nl->args.size());
                    disj.reserve(n);
                    for (std::size_t i = 0; i < n; ++i) {
                        disj.emplace_back(ctx.term_sym(pl->args[i]), ctx.term_sym(nl->args[i]));
                    }
                    solver.ineq_disjs.push_back(std::move(disj));
                }
            }
        }
    }

    bool operator_too_heavy(const InvCandidate& cand, const NormAction& act) const {
        struct HeavyAdd {
            const NormEffect* eff = nullptr;
            std::vector<NormTerm> remapped_args;
            std::vector<NormLit> remapped_cond_lits;
            std::vector<std::pair<NormTerm, NormTerm>> remapped_cond_eqs;
            std::vector<std::pair<NormTerm, NormTerm>> remapped_cond_neqs;
        };

        std::vector<int> var_ts = act.var_typespec_ids;
        std::vector<HeavyAdd> heavy_adds;

        auto make_heavy = [&](const NormEffect& eff, bool duplicate_forall) {
            HeavyAdd ha;
            ha.eff = &eff;
            if (!duplicate_forall || eff.forall_vars.empty()) {
                ha.remapped_args = eff.args;
                ha.remapped_cond_lits = eff.cond_lits;
                ha.remapped_cond_eqs = eff.cond_eqs;
                ha.remapped_cond_neqs = eff.cond_neqs;
                return ha;
            }
            std::unordered_map<int, int> fv_remap;
            for (int fv : eff.forall_vars) {
                int new_v = static_cast<int>(var_ts.size());
                var_ts.push_back(act.var_typespec_ids[static_cast<std::size_t>(fv)]);
                fv_remap[fv] = new_v;
            }
            auto remap_term = [&](NormTerm t) -> NormTerm {
                if (t.is_var) {
                    auto it = fv_remap.find(t.id);
                    if (it != fv_remap.end()) t.id = it->second;
                }
                return t;
            };
            ha.remapped_args.reserve(eff.args.size());
            for (const auto& t : eff.args) ha.remapped_args.push_back(remap_term(t));
            ha.remapped_cond_lits.reserve(eff.cond_lits.size());
            for (const auto& cl : eff.cond_lits) {
                NormLit nl = cl;
                for (auto& t : nl.args) t = remap_term(t);
                ha.remapped_cond_lits.push_back(std::move(nl));
            }
            for (const auto& eq : eff.cond_eqs) {
                ha.remapped_cond_eqs.emplace_back(remap_term(eq.first), remap_term(eq.second));
            }
            for (const auto& neq : eff.cond_neqs) {
                ha.remapped_cond_neqs.emplace_back(remap_term(neq.first), remap_term(neq.second));
            }
            return ha;
        };

        for (const auto& eff : act.effects) {
            if (!eff.is_add || !find_part(cand, eff.pred_id)) continue;
            heavy_adds.push_back(make_heavy(eff, false));
            if (!eff.forall_vars.empty()) {
                heavy_adds.push_back(make_heavy(eff, true));
            }
        }
        if (heavy_adds.size() <= 1) return false;

        SymContext ctx{cand.arity, static_cast<int>(var_ts.size())};

        for (std::size_t i = 0; i < heavy_adds.size(); ++i) {
            const HeavyAdd& h1 = heavy_adds[i];
            const InvPart* p1 = find_part(cand, h1.eff->pred_id);
            for (std::size_t j = i + 1; j < heavy_adds.size(); ++j) {
                const HeavyAdd& h2 = heavy_adds[j];
                const InvPart* p2 = find_part(cand, h2.eff->pred_id);

                ConstraintSolver solver(ctx, type_env_, var_ts, max_const_id_);
                if (!add_inequality(ctx, h1.eff->pred_id, h1.remapped_args,
                                    h2.eff->pred_id, h2.remapped_args, solver)) {
                    continue;
                }
                add_cover_eqs(ctx, *p1, h1.remapped_args, solver.unit_eqs);
                add_cover_eqs(ctx, *p2, h2.remapped_args, solver.unit_eqs);
                for (const auto& eq : act.pre_eqs) {
                    solver.unit_eqs.emplace_back(ctx.term_sym(eq.first), ctx.term_sym(eq.second));
                }
                for (const auto& eq : h1.remapped_cond_eqs) {
                    solver.unit_eqs.emplace_back(ctx.term_sym(eq.first), ctx.term_sym(eq.second));
                }
                for (const auto& eq : h2.remapped_cond_eqs) {
                    solver.unit_eqs.emplace_back(ctx.term_sym(eq.first), ctx.term_sym(eq.second));
                }
                auto add_neq_list = [&](const auto& neqs) {
                    for (const auto& neq : neqs) {
                        solver.ineq_disjs.push_back(
                            {{ctx.term_sym(neq.first), ctx.term_sym(neq.second)}});
                    }
                };
                add_neq_list(act.pre_neqs);
                add_neq_list(h1.remapped_cond_neqs);
                add_neq_list(h2.remapped_cond_neqs);

                std::vector<NormLit> neg_adds = {
                    NormLit{h1.eff->pred_id, false, h1.remapped_args},
                    NormLit{h2.eff->pred_id, false, h2.remapped_args}
                };
                add_conjunction_sat(
                    ctx,
                    {&act.pre_lits, &h1.remapped_cond_lits, &h2.remapped_cond_lits, &neg_adds},
                    solver);

                if (solver.is_solvable(true)) {
                    return true;
                }
            }
        }
        return false;
    }

    bool del_balances_add(const InvCandidate& cand,
                          const NormAction& act,
                          const NormEffect& add_eff,
                          const NormEffect& del_eff,
                          const std::unordered_map<int, std::vector<const NormLit*>>& produced_by_pred,
                          const std::vector<std::pair<NormTerm, NormTerm>>& produced_eqs,
                          const std::vector<std::pair<NormTerm, NormTerm>>& produced_neqs,
                          const EqConj& add_cover,
                          const std::vector<int>& threat_vars,
                          const std::vector<int>& add_cover_rep,
                          const std::vector<int>& not_const_vars,
                          const std::vector<IneqDisj>& param_ineqs) const {
        if (del_eff.has_unflattened_cond) return false;
        const InvPart* add_part = find_part(cand, add_eff.pred_id);
        const InvPart* del_part = find_part(cand, del_eff.pred_id);
        if (!add_part || !del_part) return false;

        SymContext ctx{cand.arity, static_cast<int>(act.var_typespec_ids.size())};
        ConstraintSolver solver(ctx, type_env_, act.var_typespec_ids, max_const_id_);

        solver.unit_eqs = add_cover;
        add_cover_eqs(ctx, *del_part, del_eff.args, solver.unit_eqs);
        for (const auto& eq : produced_eqs) {
            solver.unit_eqs.emplace_back(ctx.term_sym(eq.first), ctx.term_sym(eq.second));
        }
        for (const auto& eq : del_eff.cond_eqs) {
            solver.unit_eqs.emplace_back(ctx.term_sym(eq.first), ctx.term_sym(eq.second));
        }

        if (!add_inequality(ctx, add_eff.pred_id, add_eff.args,
                            del_eff.pred_id, del_eff.args, solver)) {
            return false;
        }

        solver.not_constant_vars = not_const_vars;
        solver.ineq_disjs.insert(solver.ineq_disjs.end(), param_ineqs.begin(), param_ineqs.end());

        // Check that every inequality in del_eff.cond_neqs is guaranteed by produced.
        for (const auto& [u, w] : del_eff.cond_neqs) {
            if (u == w) return false;
            bool guaranteed = false;
            if (!u.is_var && !w.is_var) {
                guaranteed = (u.id != w.id);
            } else {
                for (const auto& [pu, pw] : produced_neqs) {
                    if ((pu == u && pw == w) || (pu == w && pw == u)) {
                        guaranteed = true;
                        break;
                    }
                }
                if (!guaranteed && u.is_var && w.is_var) {
                    bool u_threat = std::binary_search(threat_vars.begin(), threat_vars.end(), u.id);
                    bool w_threat = std::binary_search(threat_vars.begin(), threat_vars.end(), w.id);
                    if (u_threat && w_threat &&
                        add_cover_rep[static_cast<std::size_t>(ctx.var_sym(u.id))] !=
                            add_cover_rep[static_cast<std::size_t>(ctx.var_sym(w.id))]) {
                        guaranteed = true;
                    }
                }
            }
            if (!guaranteed) return false;
        }

        // Track threat_vars vs del_eff.forall_vars (for type coverage if del uses fresh forall vars).
        solver.is_threat_var.assign(static_cast<std::size_t>(ctx.num_vars), 0);
        for (int tv : threat_vars) {
            solver.is_threat_var[static_cast<std::size_t>(tv)] = 1;
        }
        solver.is_del_forall_var.assign(static_cast<std::size_t>(ctx.num_vars), 0);
        for (int qv : del_eff.forall_vars) {
            if (!solver.is_threat_var[static_cast<std::size_t>(qv)]) {
                solver.is_del_forall_var[static_cast<std::size_t>(qv)] = 1;
            }
        }

        // All literals required for del_eff to fire and consume a fact:
        // del_eff.cond_lits U {!del_eff.atom}
        auto add_req_lit = [&](int pid, bool is_pos, const std::vector<NormTerm>& args) -> bool {
            auto it = produced_by_pred.find(pid);
            if (it == produced_by_pred.end()) return false;
            EqDNF dnf;
            for (const NormLit* m : it->second) {
                if (m->is_pos != is_pos || m->args.size() != args.size()) continue;
                EqConj conj;
                conj.reserve(args.size());
                for (std::size_t i = 0; i < args.size(); ++i) {
                    conj.emplace_back(ctx.term_sym(args[i]), ctx.term_sym(m->args[i]));
                }
                dnf.push_back(std::move(conj));
            }
            if (dnf.empty()) return false;
            solver.dnfs.push_back(std::move(dnf));
            return true;
        };

        for (const auto& cl : del_eff.cond_lits) {
            if (!add_req_lit(cl.pred_id, cl.is_pos, cl.args)) return false;
        }
        if (!add_req_lit(del_eff.pred_id, true, del_eff.args)) return false;

        return solver.is_solvable(false);
    }

    void refine_candidate(const InvCandidate& cand,
                          const NormAction& act,
                          const NormEffect& add_eff) {
        if (cand.parts.size() >= kMaxComponents) return;
        const InvPart* own_part = find_part(cand, add_eff.pred_id);
        if (!own_part) return;

        // Map invariant parameters -> NormTerm in add_eff
        std::unordered_map<int, NormTerm> inv_to_term;
        for (std::size_t pos = 0; pos < own_part->args.size(); ++pos) {
            int ip = own_part->args[pos];
            if (ip != kCounted) {
                inv_to_term[ip] = add_eff.args[pos];
            }
        }
        std::vector<std::pair<NormTerm, std::vector<int>>> own_term_to_inv_params;
        for (const auto& [ip, term] : inv_to_term) {
            bool found = false;
            for (auto& kv : own_term_to_inv_params) {
                if (kv.first == term) {
                    kv.second.push_back(ip);
                    found = true;
                    break;
                }
            }
            if (!found) {
                own_term_to_inv_params.push_back({term, {ip}});
            }
        }

        for (const auto& del_eff : act.effects) {
            if (del_eff.is_add) continue;
            if (find_part(cand, del_eff.pred_id) != nullptr) continue;

            const int other_arity = static_cast<int>(del_eff.args.size());
            int allowed_omissions = other_arity - cand.arity;
            if (allowed_omissions != 0 && allowed_omissions != 1) continue;

            std::vector<std::pair<NormTerm, std::vector<int>>> other_term_to_pos;
            for (int pos = 0; pos < other_arity; ++pos) {
                const NormTerm& t = del_eff.args[static_cast<std::size_t>(pos)];
                bool found = false;
                for (auto& kv : other_term_to_pos) {
                    if (kv.first == t) {
                        kv.second.push_back(pos);
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    other_term_to_pos.push_back({t, {pos}});
                }
            }

            // Build factored mapping [(other_positions, inv_params)]
            struct Factor {
                std::vector<int> positions;
                std::vector<int> inv_params;
            };
            std::vector<Factor> factors;
            bool possible = true;

            // Also ensure every term in inv_to_term is accounted for?
            // Wait: FD checks len_diff = len(own_inv_params_for_term) - len(other_positions_for_term).
            // If all other terms have len_diff == 0 (or one has -1 when allowed_omissions == 1),
            // and sum of len(other_positions) == other_arity, then sum(len(inv_params_used)) == cand.arity,
            // so every inv_param is necessarily covered!
            int total_assigned_inv_params = 0;
            for (const auto& [term, other_pos] : other_term_to_pos) {
                std::vector<int> ips;
                for (const auto& kv : own_term_to_inv_params) {
                    if (kv.first == term) {
                        ips = kv.second;
                        break;
                    }
                }
                const int len_diff = static_cast<int>(ips.size()) - static_cast<int>(other_pos.size());
                if (len_diff >= 1 || len_diff <= -2 || (len_diff == -1 && allowed_omissions == 0)) {
                    possible = false;
                    break;
                }
                total_assigned_inv_params += static_cast<int>(ips.size());
                if (len_diff == -1) {
                    ips.push_back(kCounted);
                    allowed_omissions = 0;
                }
                std::sort(ips.begin(), ips.end());
                factors.push_back(Factor{other_pos, std::move(ips)});
            }
            if (!possible || total_assigned_inv_params != cand.arity) continue;

            // Enumerate product of distinct permutations across factors
            std::vector<std::vector<std::vector<int>>> factor_perms(factors.size());
            std::size_t total_combos = 1;
            for (std::size_t fi = 0; fi < factors.size(); ++fi) {
                std::vector<int> perm = factors[fi].inv_params;
                do {
                    factor_perms[fi].push_back(perm);
                    if (factor_perms[fi].size() >= kMaxMappingsPerPair) break;
                } while (std::next_permutation(perm.begin(), perm.end()));
                total_combos *= factor_perms[fi].size();
                if (total_combos > kMaxMappingsPerPair) total_combos = kMaxMappingsPerPair;
            }

            std::vector<std::size_t> idx(factors.size(), 0);
            std::size_t emitted = 0;
            bool done_combos = false;
            while (!done_combos && emitted < kMaxMappingsPerPair) {
                InvPart new_part;
                new_part.pred_id = del_eff.pred_id;
                new_part.counted_pos = -1;
                new_part.args.assign(static_cast<std::size_t>(other_arity), kCounted);

                for (std::size_t fi = 0; fi < factors.size(); ++fi) {
                    const auto& pos_list = factors[fi].positions;
                    const auto& ip_list = factor_perms[fi][idx[fi]];
                    for (std::size_t k = 0; k < pos_list.size(); ++k) {
                        int pos = pos_list[k];
                        int ip = ip_list[k];
                        new_part.args[static_cast<std::size_t>(pos)] = ip;
                        if (ip == kCounted) new_part.counted_pos = pos;
                    }
                }

                std::vector<InvPart> new_parts = cand.parts;
                new_parts.push_back(std::move(new_part));
                enqueue_candidate(canonicalize_candidate(std::move(new_parts)));
                ++emitted;

                if (factors.empty()) break;
                std::size_t f = factors.size();
                while (f > 0) {
                    --f;
                    if (++idx[f] < factor_perms[f].size()) break;
                    idx[f] = 0;
                    if (f == 0) {
                        done_combos = true;
                    }
                }
            }
        }
    }

    bool add_effect_unbalanced(const InvCandidate& cand,
                               const NormAction& act,
                               const NormEffect& add_eff,
                               const std::vector<const NormEffect*>& del_effects) {
        const InvPart* add_part = find_part(cand, add_eff.pred_id);
        if (!add_part) return false;

        SymContext ctx{cand.arity, static_cast<int>(act.var_typespec_ids.size())};

        EqConj add_cover;
        add_cover_eqs(ctx, *add_part, add_eff.args, add_cover);

        // Compute representatives under add_cover (union-find over symbols).
        ConstraintSolver cov_solver(ctx, type_env_, act.var_typespec_ids, max_const_id_);
        if (!cov_solver.apply_conj(add_cover)) {
            // add_cover is inconsistent (e.g. invariant requires equal args, add_eff has distinct constants)
            return false;
        }
        const int total_syms = static_cast<int>(cov_solver.parent.size());
        std::vector<int> add_cover_rep(static_cast<std::size_t>(total_syms));
        for (int s = 0; s < total_syms; ++s) {
            int r = cov_solver.find(s);
            if (cov_solver.rep_const[static_cast<std::size_t>(r)] >= 0) {
                add_cover_rep[static_cast<std::size_t>(s)] =
                    ctx.const_sym(cov_solver.rep_const[static_cast<std::size_t>(r)]);
            } else {
                add_cover_rep[static_cast<std::size_t>(s)] = r;
            }
        }

        std::vector<int> threat_vars;
        threat_vars.reserve(static_cast<std::size_t>(act.num_act_params) + add_eff.forall_vars.size());
        for (int v = 0; v < act.num_act_params; ++v) threat_vars.push_back(v);
        for (int fv : add_eff.forall_vars) threat_vars.push_back(fv);
        std::sort(threat_vars.begin(), threat_vars.end());
        threat_vars.erase(std::unique(threat_vars.begin(), threat_vars.end()), threat_vars.end());

        std::vector<int> not_const_vars;
        for (int v : threat_vars) {
            int rep = add_cover_rep[static_cast<std::size_t>(ctx.var_sym(v))];
            if (!ctx.is_const(rep)) {
                not_const_vars.push_back(v);
            }
        }
        std::vector<IneqDisj> param_ineqs;
        for (std::size_t i = 0; i < threat_vars.size(); ++i) {
            int v1 = threat_vars[i];
            int r1 = add_cover_rep[static_cast<std::size_t>(ctx.var_sym(v1))];
            for (std::size_t j = i + 1; j < threat_vars.size(); ++j) {
                int v2 = threat_vars[j];
                int r2 = add_cover_rep[static_cast<std::size_t>(ctx.var_sym(v2))];
                if (r1 != r2) {
                    param_ineqs.push_back({{ctx.var_sym(v1), ctx.var_sym(v2)}});
                }
            }
        }

        NormLit neg_add{add_eff.pred_id, false, add_eff.args};
        std::unordered_map<int, std::vector<const NormLit*>> produced_by_pred;
        for (const auto& lit : act.pre_lits) produced_by_pred[lit.pred_id].push_back(&lit);
        for (const auto& lit : add_eff.cond_lits) produced_by_pred[lit.pred_id].push_back(&lit);
        produced_by_pred[neg_add.pred_id].push_back(&neg_add);

        std::vector<std::pair<NormTerm, NormTerm>> produced_eqs = act.pre_eqs;
        produced_eqs.insert(produced_eqs.end(), add_eff.cond_eqs.begin(), add_eff.cond_eqs.end());

        std::vector<std::pair<NormTerm, NormTerm>> produced_neqs = act.pre_neqs;
        produced_neqs.insert(produced_neqs.end(), add_eff.cond_neqs.begin(), add_eff.cond_neqs.end());

        for (const NormEffect* del_eff : del_effects) {
            if (del_balances_add(cand, act, add_eff, *del_eff, produced_by_pred,
                                 produced_eqs, produced_neqs, add_cover, threat_vars,
                                 add_cover_rep, not_const_vars, param_ineqs)) {
                return false;
            }
        }

        refine_candidate(cand, act, add_eff);
        return true;
    }

    bool operator_unbalanced(const InvCandidate& cand, const NormAction& act) {
        std::vector<const NormEffect*> add_effects;
        std::vector<const NormEffect*> del_effects;
        for (const auto& eff : act.effects) {
            if (!find_part(cand, eff.pred_id)) continue;
            if (eff.is_add) add_effects.push_back(&eff);
            else del_effects.push_back(&eff);
        }
        for (const NormEffect* ae : add_effects) {
            if (add_effect_unbalanced(cand, act, *ae, del_effects)) {
                return true;
            }
        }
        return false;
    }

    bool check_balance(const InvCandidate& cand) {
        std::vector<int> actions_to_check;
        for (const auto& part : cand.parts) {
            const auto& list = pred_to_add_actions_[static_cast<std::size_t>(part.pred_id)];
            actions_to_check.insert(actions_to_check.end(), list.begin(), list.end());
        }
        std::sort(actions_to_check.begin(), actions_to_check.end());
        actions_to_check.erase(std::unique(actions_to_check.begin(), actions_to_check.end()),
                               actions_to_check.end());

        for (int aidx : actions_to_check) {
            guard_.check_periodic();
            if (budget_exceeded()) return false;
            const NormAction& act = actions_[static_cast<std::size_t>(aidx)];
            if (act.impossible) continue;
            if (operator_too_heavy(cand, act)) return false;
            if (operator_unbalanced(cand, act)) return false;
        }
        return true;
    }

    LiftedInvariant to_lifted_invariant(const InvCandidate& cand) const {
        LiftedInvariant inv;
        inv.arity = cand.arity;
        inv.parts.reserve(cand.parts.size());
        for (const auto& p : cand.parts) {
            LiftedInvariantPart lp;
            lp.predicate = id_to_pred_[static_cast<std::size_t>(p.pred_id)];
            lp.counted_pos = p.counted_pos;
            lp.args.reserve(p.args.size());
            for (int a : p.args) {
                LiftedInvariantArg la;
                if (a == kCounted) {
                    la.kind = LiftedInvariantArg::Kind::Counted;
                    la.param_idx = -1;
                } else {
                    la.kind = LiftedInvariantArg::Kind::Param;
                    la.param_idx = a;
                }
                lp.args.push_back(std::move(la));
            }
            inv.parts.push_back(std::move(lp));
        }
        return inv;
    }
};

} // namespace

std::vector<LiftedInvariant> synthesize_lifted_invariants(
    const DomainAST& domain,
    const ProblemAST& problem,
    ResourceGuard& guard,
    double time_budget_sec) {
    InvariantFinder finder(domain, problem, guard, time_budget_sec);
    return finder.run();
}

} // namespace autoplan
