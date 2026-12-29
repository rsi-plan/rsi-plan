#include "grounder.hpp"

#include "invariants.hpp"
#include "lexer.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <compare>
#include <cstdint>
#include <deque>
#include <functional>
#include <iterator>
#include <limits>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

struct VectorIntHash {
    std::size_t operator()(const std::vector<int>& v) const noexcept {
        std::size_t h = v.size();
        for (int x : v) {
            std::uint64_t ux = static_cast<std::uint64_t>(static_cast<std::uint32_t>(x));
            ux = (ux ^ (ux >> 16)) * 0x45d9f3bULL;
            h ^= static_cast<std::size_t>(ux) + 0x9e3779b9 + (h << 6) + (h >> 2);
        }
        return h;
    }
};

struct PredArgKey {
    int pred_id;
    int arg_pos;
    int obj_id;
    bool operator==(const PredArgKey& other) const = default;
};

struct PredArgKeyHash {
    std::size_t operator()(const PredArgKey& k) const noexcept {
        std::uint64_t h = static_cast<std::uint32_t>(k.pred_id);
        h = h * 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint32_t>(k.arg_pos);
        h = h * 0xbf58476d1ce4e5b9ULL ^ static_cast<std::uint32_t>(k.obj_id);
        return static_cast<std::size_t>(h ^ (h >> 30));
    }
};

struct GroundAtomKey {
    int pred_id;
    std::vector<int> args;
    bool operator==(const GroundAtomKey& other) const = default;
};

struct GroundAtomKeyHash {
    std::size_t operator()(const GroundAtomKey& k) const noexcept {
        std::size_t h = static_cast<std::size_t>(k.pred_id) * 0x9e3779b97f4a7c15ULL;
        for (int a : k.args) {
            h ^= static_cast<std::size_t>(a) + 0x9e3779b9 + (h << 6) + (h >> 2);
        }
        return h;
    }
};

// Flat open-addressing hash set for integer tuples (zero per-tuple heap allocation).
class PackedTupleSet {
public:
    PackedTupleSet() {
        table_.assign(1024, kEmpty);
        mask_ = table_.size() - 1;
    }

    bool insert(const int* data, std::size_t len) {
        if ((count_ + 1) * 10 >= table_.size() * 7) {
            rehash(table_.size() * 2);
        }
        const std::uint64_t h = hash_tuple(data, len);
        std::size_t slot = static_cast<std::size_t>(h) & mask_;
        while (true) {
            const std::uint32_t entry = table_[slot];
            if (entry == kEmpty) {
                const std::uint32_t idx = static_cast<std::uint32_t>(entries_.size());
                const std::uint32_t off = static_cast<std::uint32_t>(pool_.size());
                pool_.insert(pool_.end(), data, data + len);
                entries_.push_back(Entry{off, static_cast<std::uint32_t>(len), h});
                table_[slot] = idx;
                ++count_;
                return true;
            }
            const Entry& e = entries_[entry];
            if (e.hash == h && e.len == len &&
                std::equal(data, data + len, pool_.data() + e.off)) {
                return false;
            }
            slot = (slot + 1) & mask_;
        }
    }

    void clear_and_free() {
        std::vector<int>().swap(pool_);
        std::vector<Entry>().swap(entries_);
        std::vector<std::uint32_t>().swap(table_);
        count_ = 0;
        mask_ = 0;
    }

private:
    static constexpr std::uint32_t kEmpty = ~0U;
    struct Entry {
        std::uint32_t off = 0;
        std::uint32_t len = 0;
        std::uint64_t hash = 0;
    };

    static std::uint64_t hash_tuple(const int* data, std::size_t len) noexcept {
        std::uint64_t h = 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint64_t>(len);
        for (std::size_t i = 0; i < len; ++i) {
            std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(data[i]));
            x = (x + 0x9e3779b97f4a7c15ULL);
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
            h ^= x ^ (x >> 31);
            h = (h << 13) | (h >> 51);
        }
        return h;
    }

    void rehash(std::size_t new_cap) {
        std::vector<std::uint32_t> nt(new_cap, kEmpty);
        const std::size_t nm = new_cap - 1;
        for (std::uint32_t idx = 0; idx < entries_.size(); ++idx) {
            std::size_t slot = static_cast<std::size_t>(entries_[idx].hash) & nm;
            while (nt[slot] != kEmpty) slot = (slot + 1) & nm;
            nt[slot] = idx;
        }
        table_.swap(nt);
        mask_ = nm;
    }

    std::vector<int> pool_;
    std::vector<Entry> entries_;
    std::vector<std::uint32_t> table_;
    std::size_t count_ = 0;
    std::size_t mask_ = 0;
};

bool expr_mentions_total_cost(const NumExpr* expr) {
    if (!expr) return false;
    if (expr->kind == NumExpr::Kind::Fluent) {
        return expr->fluent_name == "total-cost";
    }
    for (const auto& c : expr->children) {
        if (expr_mentions_total_cost(c.get())) return true;
    }
    return false;
}

bool detect_action_costs(const DomainAST& domain, const ProblemAST& problem) {
    for (const auto& r : domain.requirements) {
        if (r == ":action-costs") return true;
    }
    for (const auto& r : problem.requirements) {
        if (r == ":action-costs") return true;
    }
    for (const auto& f : domain.functions) {
        if (f.name == "total-cost") return true;
    }
    if (problem.has_metric && expr_mentions_total_cost(problem.metric_expr.get())) {
        return true;
    }
    return false;
}

void collect_modified_predicates(const Effect* eff,
                                 const std::unordered_map<std::string, int>& pred_to_id,
                                 std::vector<bool>& modified) {
    if (!eff) return;
    switch (eff->kind) {
        case Effect::Kind::Empty:
        case Effect::Kind::NumericOp:
            break;
        case Effect::Kind::Atom:
        case Effect::Kind::NotAtom: {
            auto it = pred_to_id.find(eff->atom.predicate);
            if (it != pred_to_id.end()) {
                modified[static_cast<std::size_t>(it->second)] = true;
            }
            break;
        }
        case Effect::Kind::And:
        case Effect::Kind::Forall:
            for (const auto& c : eff->children) {
                collect_modified_predicates(c.get(), pred_to_id, modified);
            }
            break;
        case Effect::Kind::When:
            // Only inspect effect part of (when cond eff), NOT cond!
            for (const auto& c : eff->children) {
                collect_modified_predicates(c.get(), pred_to_id, modified);
            }
            break;
    }
}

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
            auto lhs_f = (f->children.size() >= 1) ? f->children[0].get() : nullptr;
            auto rhs_f = (f->children.size() >= 2) ? f->children[1].get() : nullptr;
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

struct TopLevelAtom {
    int pred_id = -1;
    // is_param == true: index is rule/action parameter index
    // is_param == false: index is constant obj_id
    struct ArgRef {
        bool is_param = false;
        int index = -1;
        bool operator==(const ArgRef&) const = default;
        auto operator<=>(const ArgRef&) const = default;
    };
    std::vector<ArgRef> args;
    bool operator==(const TopLevelAtom&) const = default;
    auto operator<=>(const TopLevelAtom&) const = default;
};

struct TopLevelEq {
    TopLevelAtom::ArgRef lhs;
    TopLevelAtom::ArgRef rhs;
    bool operator==(const TopLevelEq&) const = default;
    auto operator<=>(const TopLevelEq&) const = default;
};

struct TopLevelNeq {
    TopLevelAtom::ArgRef lhs;
    TopLevelAtom::ArgRef rhs;
    bool operator==(const TopLevelNeq&) const = default;
    auto operator<=>(const TopLevelNeq&) const = default;
};

TopLevelAtom::ArgRef resolve_arg_ref(
    const Term& t,
    const std::unordered_map<std::string, int>& param_to_idx,
    const std::unordered_map<std::string, int>& obj_to_id) {
    if (t.is_var) {
        auto it = param_to_idx.find(t.name);
        if (it != param_to_idx.end()) {
            return TopLevelAtom::ArgRef{true, it->second};
        }
        throw ParseError("unbound variable in top-level condition: " + t.name);
    }
    auto it = obj_to_id.find(t.name);
    if (it == obj_to_id.end()) {
        throw ParseError("undeclared object/constant in condition: " + t.name);
    }
    return TopLevelAtom::ArgRef{false, it->second};
}

int lookup_pred_id_checked(const std::unordered_map<std::string, int>& pred_to_id,
                           const std::string& name) {
    auto it = pred_to_id.find(name);
    if (it == pred_to_id.end()) {
        throw ParseError("undeclared predicate '" + name + "'");
    }
    return it->second;
}

void collect_top_level_constraints(
    const Formula* f,
    const std::unordered_map<std::string, int>& param_to_idx,
    const std::unordered_map<std::string, int>& pred_to_id,
    const std::unordered_map<std::string, int>& obj_to_id,
    const std::vector<bool>& is_static,
    std::vector<TopLevelAtom>& static_atoms,
    std::vector<TopLevelAtom>& fluent_atoms,
    std::vector<TopLevelEq>& eqs,
    std::vector<TopLevelNeq>& neqs) {
    if (!f) return;
    if (f->kind == Formula::Kind::And) {
        for (const auto& c : f->children) {
            collect_top_level_constraints(
                c.get(), param_to_idx, pred_to_id, obj_to_id, is_static,
                static_atoms, fluent_atoms, eqs, neqs);
        }
        return;
    }

    if (f->kind == Formula::Kind::Atom) {
        int pid = lookup_pred_id_checked(pred_to_id, f->atom.predicate);
        TopLevelAtom tla;
        tla.pred_id = pid;
        tla.args.reserve(f->atom.args.size());
        for (const auto& a : f->atom.args) {
            tla.args.push_back(resolve_arg_ref(a, param_to_idx, obj_to_id));
        }
        if (is_static[static_cast<std::size_t>(pid)]) {
            static_atoms.push_back(std::move(tla));
        } else {
            fluent_atoms.push_back(std::move(tla));
        }
    } else if (f->kind == Formula::Kind::Equals) {
        eqs.push_back(TopLevelEq{
            resolve_arg_ref(f->eq_lhs, param_to_idx, obj_to_id),
            resolve_arg_ref(f->eq_rhs, param_to_idx, obj_to_id)});
    } else if (f->kind == Formula::Kind::Not &&
               f->children.size() == 1 &&
               f->children[0]->kind == Formula::Kind::Equals) {
        const auto& eq = f->children[0];
        neqs.push_back(TopLevelNeq{
            resolve_arg_ref(eq->eq_lhs, param_to_idx, obj_to_id),
            resolve_arg_ref(eq->eq_rhs, param_to_idx, obj_to_id)});
    }
}

struct SplitFallbackTrigger {};

class Grounder {
public:
    Grounder(const DomainAST& domain,
             const ProblemAST& problem,
             ResourceGuard& guard,
             bool v21_fixes = true,
             bool v22_bwd_prune = false,
             bool v23_bwd_gate = true,
             bool v24_axioms = true,
             bool v24_ground_opt = true,
             bool v25_ground_opt = true,
             std::size_t soft_op_limit = 0ULL,
             bool v26_ground_split = true,
             bool v28_split_ground = true,
             bool v29_ground = true,
             bool v30_ground = true,
             std::size_t* out_base_facts = nullptr)
        : domain_(domain),
          problem_(problem),
          guard_(guard),
          v21_fixes_(v21_fixes),
          v22_bwd_prune_(v22_bwd_prune),
          v23_bwd_gate_(v23_bwd_gate),
          v24_axioms_(v24_axioms),
          v24_ground_opt_(v24_ground_opt),
          v25_ground_opt_(v25_ground_opt),
          soft_op_limit_(soft_op_limit),
          v26_ground_split_(v26_ground_split),
          v28_split_ground_(v28_split_ground),
          v29_ground_(v29_ground),
          v30_ground_(v30_ground),
          out_base_facts_(out_base_facts) {}

    Task run() {
        has_action_costs_ = detect_action_costs(domain_, problem_);
        task_.has_action_costs = has_action_costs_;

        // Reserve node 0 = True, node 1 = False in task_.cond_nodes
        CondNode t_node;
        t_node.kind = CondNode::Kind::True;
        task_.cond_nodes.push_back(t_node);
        CondNode f_node;
        f_node.kind = CondNode::Kind::False;
        task_.cond_nodes.push_back(f_node);

        build_types_and_objects();
        build_predicates_and_init();
        validate_and_stratify_derived();
        if (v24_ground_opt_ && !use_v26_sink_prune()) {
            analyze_goal_only_predicates();
        }
        prepare_actions();
        prepare_derived_rules();
        if (v25_ground_opt_) {
            tighten_rules_static_ac3();
        }
        ground_reachable();
        finalize_conditional_effects();
        compile_goal();
        if (v30_ground_ && task_.goal_extra_cond != NODE_FALSE && !task_.operators.empty()) {
            collapse_bisimilar_conduit_facts();
            prune_tx_lock_zero_world_commits();
        }
        if (v22_bwd_prune_ && task_.goal_extra_cond != NODE_FALSE && !task_.operators.empty()) {
            prune_irrelevant_operators_and_facts();
        }
        if (v24_axioms_) {
            simplify_ground_axioms();
            factor_conditions_into_aux_axioms();
        }
        prune_irrelevant_axioms();
        if (v24_axioms_) {
            restratify_axioms_min_layer();
        }
        if (v28_split_ground_) {
            flatten_small_dnf_preconditions();
        }
        compact_cond_nodes();
        remap_base_and_derived_facts();
        release_temporary_tables();
        if (!lifted_invariants_ready_) {
            task_.lifted_invariants = synthesize_lifted_invariants(domain_, problem_, guard_, 0.15);
            lifted_invariants_ready_ = true;
        }

        return std::move(task_);
    }

private:
    static constexpr int NODE_TRUE = 0;
    static constexpr int NODE_FALSE = 1;
    static constexpr std::size_t MAX_CLAUSES_PER_DERIVED = 64;

    const DomainAST& domain_;
    const ProblemAST& problem_;
    ResourceGuard& guard_;
    bool v21_fixes_ = true;
    bool v22_bwd_prune_ = true;
    bool v23_bwd_gate_ = true;
    bool v24_axioms_ = true;
    bool v24_ground_opt_ = true;
    bool v25_ground_opt_ = true;
    std::size_t soft_op_limit_ = 0ULL;
    bool v26_ground_split_ = true;
    bool v28_split_ground_ = true;
    bool v29_ground_ = true;
    bool v30_ground_ = true;
    std::size_t base_fact_count_ = 0ULL;
    std::size_t* out_base_facts_ = nullptr;
    std::size_t sink_fact_threshold_ = 65536ULL;
    bool lifted_invariants_ready_ = false;
    Task task_;
    bool has_action_costs_ = false;
    std::size_t total_cond_effects_ = 0;

    // Types
    std::unordered_map<std::string, int> type_to_id_;
    std::vector<std::string> id_to_type_;
    std::vector<std::vector<int>> type_parents_;
    std::vector<std::vector<bool>> type_is_subtype_; // [sub][super]

    // Objects
    std::unordered_map<std::string, int> obj_to_id_;
    std::vector<std::string> id_to_obj_;
    std::vector<std::vector<int>> obj_declared_types_;
    std::vector<std::vector<int>> objects_of_type_; // [type_id] -> sorted obj_ids

    // Predicates
    std::unordered_map<std::string, int> pred_to_id_;
    std::vector<std::string> id_to_pred_;
    std::vector<int> pred_arity_;
    std::vector<bool> is_static_;
    std::vector<bool> is_derived_;
    std::vector<int> pred_stratum_; // -1 if non-derived, [0, num_strata) if derived

    // Static facts
    std::vector<std::unordered_set<std::vector<int>, VectorIntHash>> static_fact_sets_;
    std::vector<std::vector<std::vector<int>>> static_tuples_; // [pred_id] -> list of tuples
    std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash> static_arg_index_;

    // v28_split_ground: Per-object/per-argument subtype-static & ever-addable predicate specialization
    std::size_t partial_obj_words_ = 0ULL;
    std::vector<std::uint8_t> has_partial_static_;
    std::vector<std::uint8_t> has_partial_add_bound_;
    std::vector<std::vector<std::vector<std::uint64_t>>> mod_obj_bits_;
    std::vector<std::vector<std::vector<std::uint64_t>>> var_add_obj_bits_;
    std::vector<std::unordered_set<std::vector<int>, VectorIntHash>> partial_init_sets_;
    std::vector<std::vector<std::vector<int>>> partial_static_tuples_;
    std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash> partial_static_arg_index_;
    std::vector<std::unordered_set<std::vector<int>, VectorIntHash>> fixed_pos_sets_;
    std::vector<std::vector<std::vector<int>>> fixed_pos_tuples_;
    std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash> fixed_pos_arg_index_;

    // Init numeric fluents
    std::unordered_map<std::string, std::unordered_map<std::vector<int>, double, VectorIntHash>> init_fluents_;

    // Fluent facts (both base fluent and derived facts during grounding)
    std::unordered_map<GroundAtomKey, int, GroundAtomKeyHash> fact_map_;
    std::vector<int> init_fluent_fact_ids_;
    std::vector<bool> fact_is_reachable_;
    std::vector<std::pair<int, std::vector<int>>> fact_id_to_atom_;
    std::vector<int> atom_node_cache_;
    std::vector<int> not_atom_node_cache_;

    std::vector<std::vector<std::pair<int, std::vector<int>>>> reachable_fluent_tuples_;
    std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash> fluent_arg_index_;
    std::deque<std::pair<int, int>> newly_reachable_queue_;

    struct ScopedFormula {
        std::shared_ptr<const Formula> formula;
        std::unordered_map<std::string, int> var_map;
    };

    struct CollapsibleEffectInfo {
        int pred_id = -1;
        // Distinct non-z action parameter indices in this effect atom, in order of first appearance.
        std::vector<int> key_params;
        // Maps tuple of obj_ids for key_params -> sorted unique goal obj_ids for z.
        std::unordered_map<std::vector<int>, std::vector<int>, VectorIntHash> goal_map;
    };

    struct GroundingRuleInfo {
        struct VarIncidence {
            std::vector<int> static_atoms;
            std::vector<int> fluent_atoms;
            std::vector<int> eqs;
            std::vector<int> neqs;
        };

        bool is_derived = false;
        int source_idx = -1; // action_idx for actions, pred_id for derived rules
        int rule_idx = -1;   // index into action_infos_ or derived_rules_
        int stratum_id = -1; // for derived rules
        int head_arity = 0;  // for derived rules
        std::vector<std::vector<int>> param_candidates;
        std::vector<TopLevelAtom> static_atoms;
        std::vector<TopLevelAtom> fluent_atoms;
        std::vector<TopLevelEq> eqs;
        std::vector<TopLevelNeq> neqs;
        std::vector<VarIncidence> var_incidence;
        std::vector<ScopedFormula> runtime_conjuncts;

        // v24_ground_opt: Sound goal-irrelevant existential parameter collapsing
        int collapsible_param = -1;
        bool collapsible_has_other_effects = true;
        std::vector<TopLevelAtom> collapsible_static_neg;
        std::vector<CollapsibleEffectInfo> collapsible_effects;

        // v25_ground_opt: Proved statically unsatisfiable by AC-3 domain tightening
        bool statically_dead = false;
    };

    // v24_ground_opt / v26_ground_split: Pure goal-only & pure-monotone fluent predicate analysis
    std::vector<bool> pred_goal_only_;
    std::vector<bool> pred_pure_monotone_;
    std::vector<std::vector<std::vector<int>>> goal_pos_tuples_;

    bool use_v26_sink_prune() const noexcept {
        return v22_bwd_prune_ && v24_ground_opt_ && v26_ground_split_;
    }

    // Compute adaptive fact-explosion activation threshold:
    // min(65536, max_ground_facts / 2), leaving small/medium groundings untouched
    // while preventing fact-cap explosions on huge sink-predicate tasks.
    std::size_t compute_sink_fact_threshold() {
        constexpr std::size_t kBaseThreshold = 65536ULL;
        constexpr std::size_t kProbeCap = kBaseThreshold * 2ULL;
        auto fits_fact_limit = [&](std::size_t n) -> bool {
            try {
                guard_.check_grounding_limits(n, 0ULL, 0ULL);
                return true;
            } catch (const ResourceLimitException& e) {
                if (std::string_view(e.what()).find("fact limit") == std::string_view::npos) {
                    throw;
                }
                return false;
            }
        };
        if (fits_fact_limit(kProbeCap)) {
            return kBaseThreshold;
        }
        std::size_t lo = 0ULL;
        std::size_t hi = kProbeCap;
        while (lo + 1ULL < hi) {
            const std::size_t mid = lo + ((hi - lo) >> 1);
            if (fits_fact_limit(mid)) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        return lo / 2ULL;
    }

    bool is_irrelevant_goal_only_atom(int pid, const std::vector<int>& args) const {
        if (!use_v26_sink_prune()) return false;
        if (static_cast<std::size_t>(task_.num_facts) < sink_fact_threshold_) return false;
        if (pid < 0 || static_cast<std::size_t>(pid) >= pred_goal_only_.size()) return false;
        if (!pred_goal_only_[static_cast<std::size_t>(pid)]) return false;
        if (pred_arity_[static_cast<std::size_t>(pid)] <= 0) return false;
        const auto& gtuples = goal_pos_tuples_[static_cast<std::size_t>(pid)];
        if (gtuples.empty()) return false;
        return !std::binary_search(gtuples.begin(), gtuples.end(), args);
    }

    // Precompiled integer-indexed template for simple conjunctive/STRIPS actions
    // (eliminates per-ground-op string env hash map and AST traversal).
    struct CompiledSimpleAction {
        bool compiled = false;
        bool always_false = false;
        std::vector<TopLevelAtom> static_pos;
        std::vector<TopLevelAtom> static_neg;
        std::vector<TopLevelAtom> fluent_pos_pre;
        std::vector<TopLevelAtom> fluent_neg_pre;
        std::vector<TopLevelEq> eqs;
        std::vector<TopLevelNeq> neqs;
        std::vector<TopLevelAtom> adds;
        std::vector<TopLevelAtom> dels;
        bool saw_cost_increase = false;
        double const_cost = 0.0;
        struct FluentCostTerm {
            std::string func_name;
            std::vector<TopLevelAtom::ArgRef> args;
        };
        std::vector<FluentCostTerm> fluent_cost_terms;
    };

    struct PendingCE {
        int op_idx = -1;
        CondEffect ce;
        bool activated = false;
    };

    struct DeferredCEItem {
        int outer_cond_node = NODE_TRUE;
        const Effect* when_node = nullptr;
        bool cond_compiled = false;
        int watch_fid = -1;
        std::vector<std::pair<const std::string*, int>> bindings;
    };

    struct DeferredCE {
        int op_idx = -1;
        int outer_cond_node = NODE_TRUE;
        const Effect* when_node = nullptr;
        bool cond_compiled = false;
        bool activated = false;
        std::vector<std::pair<const std::string*, int>> bindings;
    };

    struct QGuardArg {
        bool is_qvar = false;
        int index = -1; // qvar index in [0, k) if is_qvar, else obj_id
    };

    struct QGuardAtom {
        enum class GuardTable : std::uint8_t {
            Static = 0,
            PartialStatic = 1,
            FixedPos = 2
        };
        int pred_id = -1;
        GuardTable table = GuardTable::Static;
        std::vector<QGuardArg> args;
    };

    struct QGuardEq {
        QGuardArg lhs;
        QGuardArg rhs;
    };

    struct QGuardConstraints {
        bool trivially_false = false;
        std::vector<QGuardAtom> static_pos;
        std::vector<QGuardAtom> static_neg;
        std::vector<QGuardEq> eqs;
        std::vector<QGuardEq> neqs;
    };

    std::vector<PendingCE> pending_ce_pool_;
    std::vector<DeferredCE> deferred_ce_pool_;
    std::vector<std::vector<int>> pending_ces_by_fact_;

    // Reusable scratch buffers for zero-allocation join & grounding loops
    std::vector<int> join_tuple_buf_;
    GroundAtomKey join_atom_key_;
    std::vector<int> join_cand_buf_;
    std::vector<int> join_local_cands_;
    std::vector<int> join_filtered_;
    std::vector<std::vector<int>> join_best_cands_;
    std::vector<std::vector<int>> join_best_tidx_;
    std::vector<int> op_key_buf_;
    std::vector<int> ax_key_buf_;
    std::vector<int> trig_assigned_buf_;
    std::vector<int> cur_fact_args_;
    std::string fact_name_buf_;
    std::string op_name_buf_;
    std::vector<int> cost_args_buf_;

    std::vector<GroundingRuleInfo> action_infos_;
    std::vector<CompiledSimpleAction> compiled_actions_;
    std::vector<GroundingRuleInfo> derived_rules_;
    std::vector<std::vector<std::pair<int, int>>> pred_to_action_triggers_;  // (action_idx, fluent_atom_idx)
    std::vector<std::vector<std::pair<int, int>>> pred_to_derived_triggers_; // (rule_idx, fluent_atom_idx)
    PackedTupleSet seen_ground_ops_;
    PackedTupleSet seen_ground_axioms_;
    // v29_ground: Pure static-witness action parameter projection tables
    std::vector<std::uint8_t> action_has_pure_witness_;
    std::vector<std::vector<int>> action_non_witness_params_;
    std::vector<int> proj_key_buf_;
    PackedTupleSet seen_projected_ops_;

    int get_or_add_type(const std::string& name) {
        auto it = type_to_id_.find(name);
        if (it != type_to_id_.end()) return it->second;
        int id = static_cast<int>(id_to_type_.size());
        type_to_id_[name] = id;
        id_to_type_.push_back(name);
        type_parents_.emplace_back();
        return id;
    }

    std::vector<int> get_objects_for_typespec(const TypeSpec& ts) const {
        if (!ts.is_either && ts.types.size() == 1) {
            auto it = type_to_id_.find(ts.types[0]);
            if (it == type_to_id_.end()) return {};
            return objects_of_type_[static_cast<std::size_t>(it->second)];
        }
        std::vector<int> result;
        for (const auto& tname : ts.types) {
            auto it = type_to_id_.find(tname);
            if (it == type_to_id_.end()) continue;
            const auto& vec = objects_of_type_[static_cast<std::size_t>(it->second)];
            result.insert(result.end(), vec.begin(), vec.end());
        }
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    void build_types_and_objects() {
        int obj_type_id = get_or_add_type("object");
        for (const auto& td : domain_.types) {
            int tid = get_or_add_type(td.name);
            if (td.parents.empty()) {
                if (tid != obj_type_id) {
                    type_parents_[static_cast<std::size_t>(tid)].push_back(obj_type_id);
                }
            } else {
                for (const auto& pname : td.parents) {
                    int pid = get_or_add_type(pname);
                    if (tid != pid) {
                        type_parents_[static_cast<std::size_t>(tid)].push_back(pid);
                    }
                }
            }
        }

        int num_types = static_cast<int>(id_to_type_.size());
        for (int t = 0; t < num_types; ++t) {
            if (t != obj_type_id && type_parents_[static_cast<std::size_t>(t)].empty()) {
                type_parents_[static_cast<std::size_t>(t)].push_back(obj_type_id);
            }
        }

        type_is_subtype_.assign(static_cast<std::size_t>(num_types),
                                std::vector<bool>(static_cast<std::size_t>(num_types), false));
        for (int t = 0; t < num_types; ++t) {
            std::vector<int> stack{t};
            type_is_subtype_[static_cast<std::size_t>(t)][static_cast<std::size_t>(t)] = true;
            while (!stack.empty()) {
                int cur = stack.back();
                stack.pop_back();
                for (int p : type_parents_[static_cast<std::size_t>(cur)]) {
                    if (!type_is_subtype_[static_cast<std::size_t>(t)][static_cast<std::size_t>(p)]) {
                        type_is_subtype_[static_cast<std::size_t>(t)][static_cast<std::size_t>(p)] = true;
                        stack.push_back(p);
                    }
                }
            }
        }

        auto add_object = [&](const TypedParam& tp) {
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

        for (const auto& c : domain_.constants) add_object(c);
        for (const auto& o : problem_.objects) add_object(o);

        objects_of_type_.resize(static_cast<std::size_t>(id_to_type_.size()));
        int num_objs = static_cast<int>(id_to_obj_.size());
        for (int oid = 0; oid < num_objs; ++oid) {
            std::vector<bool> belongs(static_cast<std::size_t>(id_to_type_.size()), false);
            for (int dt : obj_declared_types_[static_cast<std::size_t>(oid)]) {
                for (std::size_t sup = 0; sup < id_to_type_.size(); ++sup) {
                    if (type_is_subtype_[static_cast<std::size_t>(dt)][sup]) {
                        belongs[sup] = true;
                    }
                }
            }
            for (std::size_t tid = 0; tid < id_to_type_.size(); ++tid) {
                if (belongs[tid]) {
                    objects_of_type_[tid].push_back(oid);
                }
            }
        }
    }

    int get_or_create_fact(int pred_id, const std::vector<int>& args) {
        join_atom_key_.pred_id = pred_id;
        join_atom_key_.args = args;
        auto it = fact_map_.find(join_atom_key_);
        if (it != fact_map_.end()) {
            return it->second;
        }
        int fid = task_.num_facts++;
        if (!is_derived_[static_cast<std::size_t>(pred_id)]) {
            ++base_fact_count_;
            if (out_base_facts_) *out_base_facts_ = base_fact_count_;
        }
        fact_map_.emplace(GroundAtomKey{pred_id, args}, fid);
        fact_name_buf_.clear();
        fact_name_buf_.push_back('(');
        fact_name_buf_.append(id_to_pred_[static_cast<std::size_t>(pred_id)]);
        for (int a : args) {
            fact_name_buf_.push_back(' ');
            fact_name_buf_.append(id_to_obj_[static_cast<std::size_t>(a)]);
        }
        fact_name_buf_.push_back(')');
        task_.fact_names.push_back(fact_name_buf_);
        fact_is_reachable_.push_back(false);
        fact_id_to_atom_.emplace_back(pred_id, args);
        atom_node_cache_.push_back(-1);
        not_atom_node_cache_.push_back(-1);
        pending_ces_by_fact_.emplace_back();
        return fid;
    }

    int find_unreached_pos_cond(int node_idx) const {
        if (node_idx == NODE_TRUE || node_idx == NODE_FALSE || node_idx < 0) return -1;
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        if (n.kind == CondNode::Kind::Atom) {
            return (!fact_is_reachable_[static_cast<std::size_t>(n.fact_id)]) ? n.fact_id : -1;
        }
        if (n.kind == CondNode::Kind::And) {
            for (int c : n.children) {
                const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(c)];
                if (cn.kind == CondNode::Kind::Atom &&
                    !fact_is_reachable_[static_cast<std::size_t>(cn.fact_id)]) {
                    return cn.fact_id;
                }
            }
        }
        return -1;
    }

    void prescan_when_condition(const Formula* f,
                                bool negated,
                                const std::unordered_map<std::string, int>& env,
                                bool& statically_false,
                                int& existing_unreached_fid,
                                const Formula*& best_missing_atom,
                                int& best_missing_pid) const {
        if (statically_false) return;
        if (!f) {
            if (negated) statically_false = true;
            return;
        }
        switch (f->kind) {
            case Formula::Kind::True:
                if (negated) statically_false = true;
                return;
            case Formula::Kind::False:
                if (!negated) statically_false = true;
                return;
            case Formula::Kind::Not:
                if (!f->children.empty()) {
                    prescan_when_condition(f->children[0].get(), !negated, env, statically_false,
                                           existing_unreached_fid, best_missing_atom, best_missing_pid);
                }
                return;
            case Formula::Kind::And:
                if (!negated) {
                    for (const auto& c : f->children) {
                        prescan_when_condition(c.get(), false, env, statically_false,
                                               existing_unreached_fid, best_missing_atom, best_missing_pid);
                        if (statically_false) return;
                    }
                } else if (f->children.size() == 1) {
                    prescan_when_condition(f->children[0].get(), true, env, statically_false,
                                           existing_unreached_fid, best_missing_atom, best_missing_pid);
                }
                return;
            case Formula::Kind::Or:
                if (negated) {
                    for (const auto& c : f->children) {
                        prescan_when_condition(c.get(), true, env, statically_false,
                                               existing_unreached_fid, best_missing_atom, best_missing_pid);
                        if (statically_false) return;
                    }
                } else if (f->children.empty()) {
                    statically_false = true;
                } else if (f->children.size() == 1) {
                    prescan_when_condition(f->children[0].get(), false, env, statically_false,
                                           existing_unreached_fid, best_missing_atom, best_missing_pid);
                }
                return;
            case Formula::Kind::Imply:
                if (negated && f->children.size() >= 2) {
                    prescan_when_condition(f->children[0].get(), false, env, statically_false,
                                           existing_unreached_fid, best_missing_atom, best_missing_pid);
                    if (!statically_false) {
                        prescan_when_condition(f->children[1].get(), true, env, statically_false,
                                               existing_unreached_fid, best_missing_atom, best_missing_pid);
                    }
                }
                return;
            case Formula::Kind::Equals: {
                const int l = resolve_term(f->eq_lhs, env);
                const int r = resolve_term(f->eq_rhs, env);
                const bool holds = (l == r);
                if (negated ? holds : !holds) statically_false = true;
                return;
            }
            case Formula::Kind::Atom: {
                const int pid = lookup_pred_id_checked(pred_to_id_, f->atom.predicate);
                std::vector<int> args;
                args.reserve(f->atom.args.size());
                for (const auto& t : f->atom.args) args.push_back(resolve_term(t, env));
                if (is_static_[static_cast<std::size_t>(pid)]) {
                    const bool holds = static_fact_sets_[static_cast<std::size_t>(pid)].contains(args);
                    if (negated ? holds : !holds) statically_false = true;
                    return;
                }
                if (v28_split_ground_) {
                    const int ev = eval_partial_static_atom(pid, args);
                    if (ev != 0) {
                        const bool holds = (ev > 0);
                        if (negated ? holds : !holds) statically_false = true;
                        return;
                    }
                }
                if (!negated) {
                    GroundAtomKey key{pid, std::move(args)};
                    auto it = fact_map_.find(key);
                    if (it != fact_map_.end()) {
                        if (!fact_is_reachable_[static_cast<std::size_t>(it->second)] &&
                            existing_unreached_fid < 0) {
                            existing_unreached_fid = it->second;
                        }
                    } else if (best_missing_atom == nullptr ||
                               f->atom.args.size() < best_missing_atom->atom.args.size()) {
                        best_missing_atom = f;
                        best_missing_pid = pid;
                    }
                }
                return;
            }
            default:
                return;
        }
    }

    template <typename ReachFn>
    void activate_deferred_ce(int dce_idx, ReachFn&& reach_one) {
        guard_.check_periodic();
        DeferredCE dce = std::move(deferred_ce_pool_[static_cast<std::size_t>(dce_idx)]);
        deferred_ce_pool_[static_cast<std::size_t>(dce_idx)].activated = true;

        std::unordered_map<std::string, int> env;
        env.reserve(dce.bindings.size() * 2 + 4);
        for (const auto& [name_ptr, oid] : dce.bindings) {
            env[*name_ptr] = oid;
        }

        auto repark = [&](int watch_fid) {
            dce.activated = false;
            deferred_ce_pool_[static_cast<std::size_t>(dce_idx)] = std::move(dce);
            pending_ces_by_fact_[static_cast<std::size_t>(watch_fid)].push_back(dce_idx);
        };

        int combined = dce.outer_cond_node;
        if (!dce.cond_compiled) {
            bool statically_false = false;
            int existing_unreached_fid = -1;
            const Formula* best_missing_atom = nullptr;
            int best_missing_pid = -1;
            prescan_when_condition(dce.when_node->condition.get(), false, env,
                                   statically_false, existing_unreached_fid,
                                   best_missing_atom, best_missing_pid);
            if (statically_false) return;
            if (existing_unreached_fid >= 0) {
                repark(existing_unreached_fid);
                return;
            }
            if (best_missing_atom != nullptr) {
                std::vector<int> margs;
                margs.reserve(best_missing_atom->atom.args.size());
                for (const auto& t : best_missing_atom->atom.args) {
                    margs.push_back(resolve_term(t, env));
                }
                const int watch_fid = get_or_create_fact(best_missing_pid, margs);
                repark(watch_fid);
                return;
            }
            const int cond = compile_formula(dce.when_node->condition.get(), env, false);
            combined = conjoin_nodes(dce.outer_cond_node, cond);
            if (combined == NODE_FALSE) return;
            const int unreached = find_unreached_pos_cond(combined);
            if (unreached >= 0) {
                dce.outer_cond_node = combined;
                dce.cond_compiled = true;
                repark(unreached);
                return;
            }
        } else {
            const int unreached = find_unreached_pos_cond(combined);
            if (unreached >= 0) {
                repark(unreached);
                return;
            }
        }

        GroundOperator dummy_op;
        std::unordered_map<int, std::pair<std::vector<int>, std::vector<int>>> cond_map;
        std::vector<DeferredCEItem> new_deferred;
        double cost_acc = 0.0;
        bool saw_cost = false;
        for (const auto& c : dce.when_node->children) {
            compile_effect_rec(c.get(), env, combined, dummy_op, cond_map, cost_acc, saw_cost,
                               &dce.bindings, &new_deferred);
        }

        for (auto& item : new_deferred) {
            const int new_idx = static_cast<int>(deferred_ce_pool_.size());
            deferred_ce_pool_.push_back(DeferredCE{
                dce.op_idx, item.outer_cond_node, item.when_node, item.cond_compiled, false,
                std::move(item.bindings)});
            if (fact_is_reachable_[static_cast<std::size_t>(item.watch_fid)]) {
                activate_deferred_ce(new_idx, reach_one);
            } else {
                pending_ces_by_fact_[static_cast<std::size_t>(item.watch_fid)].push_back(new_idx);
            }
        }

        if (!dummy_op.add_effects.empty() || !dummy_op.del_effects.empty()) {
            auto& target_op = task_.operators[static_cast<std::size_t>(dce.op_idx)];
            for (int af : dummy_op.add_effects) {
                target_op.add_effects.push_back(af);
                if (!fact_is_reachable_[static_cast<std::size_t>(af)]) {
                    const auto& pa = fact_id_to_atom_[static_cast<std::size_t>(af)];
                    reach_one(pa.first, pa.second, af);
                }
            }
            for (int df : dummy_op.del_effects) target_op.del_effects.push_back(df);
            std::sort(target_op.add_effects.begin(), target_op.add_effects.end());
            target_op.add_effects.erase(
                std::unique(target_op.add_effects.begin(), target_op.add_effects.end()),
                target_op.add_effects.end());
            std::sort(target_op.del_effects.begin(), target_op.del_effects.end());
            target_op.del_effects.erase(
                std::unique(target_op.del_effects.begin(), target_op.del_effects.end()),
                target_op.del_effects.end());
        }

        for (auto& [cnode, eff_pair] : cond_map) {
            CondEffect ce;
            if (!extract_flat_condition(cnode, ce.pos_cond, ce.neg_cond, ce.extra_cond)) {
                continue;
            }
            ce.adds = std::move(eff_pair.first);
            ce.dels = std::move(eff_pair.second);
            std::sort(ce.adds.begin(), ce.adds.end());
            ce.adds.erase(std::unique(ce.adds.begin(), ce.adds.end()), ce.adds.end());
            std::sort(ce.dels.begin(), ce.dels.end());
            ce.dels.erase(std::unique(ce.dels.begin(), ce.dels.end()), ce.dels.end());
            if (ce.adds.empty() && ce.dels.empty()) continue;

            ++total_cond_effects_;
            if ((total_cond_effects_ & 1023ULL) == 0ULL) {
                guard_.check_periodic(false, true);
                guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                              task_.operators.size(),
                                              total_cond_effects_);
            }
            for (int af : ce.adds) {
                if (!fact_is_reachable_[static_cast<std::size_t>(af)]) {
                    const auto& pa = fact_id_to_atom_[static_cast<std::size_t>(af)];
                    reach_one(pa.first, pa.second, af);
                }
            }
            task_.operators[static_cast<std::size_t>(dce.op_idx)].cond_effects.push_back(
                std::move(ce));
        }
    }

    void mark_fact_reachable(int pred_id, const std::vector<int>& args, int fid) {
        if (fact_is_reachable_[static_cast<std::size_t>(fid)]) return;
        std::vector<int> q;
        auto reach_one = [&](int p, const std::vector<int>& a, int f) {
            if (fact_is_reachable_[static_cast<std::size_t>(f)]) return;
            fact_is_reachable_[static_cast<std::size_t>(f)] = true;
            int tuple_idx = static_cast<int>(reachable_fluent_tuples_[static_cast<std::size_t>(p)].size());
            reachable_fluent_tuples_[static_cast<std::size_t>(p)].emplace_back(f, a);
            for (int pos = 0; pos < static_cast<int>(a.size()); ++pos) {
                fluent_arg_index_[PredArgKey{p, pos, a[static_cast<std::size_t>(pos)]}].push_back(tuple_idx);
            }
            newly_reachable_queue_.emplace_back(p, tuple_idx);
            q.push_back(f);
        };
        reach_one(pred_id, args, fid);

        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            const int cur_f = q[qi];
            if (static_cast<std::size_t>(cur_f) >= pending_ces_by_fact_.size() ||
                pending_ces_by_fact_[static_cast<std::size_t>(cur_f)].empty()) {
                continue;
            }
            std::vector<int> local_list = std::move(pending_ces_by_fact_[static_cast<std::size_t>(cur_f)]);
            pending_ces_by_fact_[static_cast<std::size_t>(cur_f)].clear();
            if (v21_fixes_) {
                for (int dce_idx : local_list) {
                    if (deferred_ce_pool_[static_cast<std::size_t>(dce_idx)].activated) continue;
                    activate_deferred_ce(dce_idx, reach_one);
                }
            } else {
                for (int pce_idx : local_list) {
                    PendingCE& pce = pending_ce_pool_[static_cast<std::size_t>(pce_idx)];
                    if (pce.activated) continue;
                    int unreached = -1;
                    for (int cf : pce.ce.pos_cond) {
                        if (!fact_is_reachable_[static_cast<std::size_t>(cf)]) {
                            unreached = cf;
                            break;
                        }
                    }
                    if (unreached >= 0) {
                        pending_ces_by_fact_[static_cast<std::size_t>(unreached)].push_back(pce_idx);
                    } else {
                        pce.activated = true;
                        for (int af : pce.ce.adds) {
                            if (!fact_is_reachable_[static_cast<std::size_t>(af)]) {
                                const auto& pa = fact_id_to_atom_[static_cast<std::size_t>(af)];
                                reach_one(pa.first, pa.second, af);
                            }
                        }
                        task_.operators[static_cast<std::size_t>(pce.op_idx)].cond_effects.push_back(
                            std::move(pce.ce));
                    }
                }
            }
        }
    }

    void ensure_fact_queued(int fid) {
        if (fact_is_reachable_[static_cast<std::size_t>(fid)]) return;
        const auto& pa = fact_id_to_atom_[static_cast<std::size_t>(fid)];
        mark_fact_reachable(pa.first, pa.second, fid);
    }

    inline bool test_mod_bit(int pid, int pos, int oid) const noexcept {
        if (oid < 0 || static_cast<std::size_t>(oid) >= id_to_obj_.size()) return true;
        const auto& bits = mod_obj_bits_[static_cast<std::size_t>(pid)][static_cast<std::size_t>(pos)];
        if (bits.empty()) return true;
        return ((bits[static_cast<std::size_t>(oid) >> 6] >> (oid & 63)) & 1ULL) != 0ULL;
    }

    inline bool test_var_add_bit(int pid, int pos, int oid) const noexcept {
        if (oid < 0 || static_cast<std::size_t>(oid) >= id_to_obj_.size()) return true;
        const auto& bits = var_add_obj_bits_[static_cast<std::size_t>(pid)][static_cast<std::size_t>(pos)];
        if (bits.empty()) return true;
        return ((bits[static_cast<std::size_t>(oid) >> 6] >> (oid & 63)) & 1ULL) != 0ULL;
    }

    bool is_atom_subtype_static(int pid, const std::vector<int>& args) const noexcept {
        if (!v28_split_ground_ ||
            static_cast<std::size_t>(pid) >= has_partial_static_.size() ||
            !has_partial_static_[static_cast<std::size_t>(pid)]) {
            return false;
        }
        const auto& pbits = mod_obj_bits_[static_cast<std::size_t>(pid)];
        if (pbits.size() != args.size()) return false;
        for (std::size_t pos = 0; pos < args.size(); ++pos) {
            if (!test_mod_bit(pid, static_cast<int>(pos), args[pos])) return true;
        }
        return false;
    }

    bool is_atom_var_add_excluded(int pid, const std::vector<int>& args) const noexcept {
        if (!v28_split_ground_ ||
            static_cast<std::size_t>(pid) >= has_partial_add_bound_.size() ||
            !has_partial_add_bound_[static_cast<std::size_t>(pid)]) {
            return false;
        }
        const auto& pbits = var_add_obj_bits_[static_cast<std::size_t>(pid)];
        if (pbits.size() != args.size()) return false;
        for (std::size_t pos = 0; pos < args.size(); ++pos) {
            if (!test_var_add_bit(pid, static_cast<int>(pos), args[pos])) return true;
        }
        return false;
    }

    // Returns +1 if provably ALWAYS TRUE, -1 if provably ALWAYS FALSE, 0 if fluent/unknown.
    int eval_partial_static_atom(int pid, const std::vector<int>& args) const {
        if (!v28_split_ground_) return 0;
        if (is_atom_subtype_static(pid, args)) {
            return partial_init_sets_[static_cast<std::size_t>(pid)].contains(args) ? 1 : -1;
        }
        if (is_atom_var_add_excluded(pid, args)) {
            return fixed_pos_sets_[static_cast<std::size_t>(pid)].contains(args) ? 0 : -1;
        }
        return 0;
    }

    void analyze_partial_static_predicates(
        int num_preds,
        std::vector<std::vector<std::vector<int>>>& out_ground_add_tuples) {
        const std::size_t num_objs = id_to_obj_.size();
        partial_obj_words_ = (num_objs + 63ULL) >> 6;
        has_partial_static_.assign(static_cast<std::size_t>(num_preds), 0);
        has_partial_add_bound_.assign(static_cast<std::size_t>(num_preds), 0);
        mod_obj_bits_.assign(static_cast<std::size_t>(num_preds), {});
        var_add_obj_bits_.assign(static_cast<std::size_t>(num_preds), {});
        partial_init_sets_.assign(static_cast<std::size_t>(num_preds), {});
        partial_static_tuples_.assign(static_cast<std::size_t>(num_preds), {});
        fixed_pos_sets_.assign(static_cast<std::size_t>(num_preds), {});
        fixed_pos_tuples_.assign(static_cast<std::size_t>(num_preds), {});
        out_ground_add_tuples.assign(static_cast<std::size_t>(num_preds), {});
        if (num_objs == 0ULL || partial_obj_words_ == 0ULL) return;

        for (int pid = 0; pid < num_preds; ++pid) {
            if (is_static_[static_cast<std::size_t>(pid)] || is_derived_[static_cast<std::size_t>(pid)]) {
                continue;
            }
            const int ar = pred_arity_[static_cast<std::size_t>(pid)];
            if (ar <= 0) continue;
            mod_obj_bits_[static_cast<std::size_t>(pid)].assign(
                static_cast<std::size_t>(ar),
                std::vector<std::uint64_t>(partial_obj_words_, 0ULL));
            var_add_obj_bits_[static_cast<std::size_t>(pid)].assign(
                static_cast<std::size_t>(ar),
                std::vector<std::uint64_t>(partial_obj_words_, 0ULL));
        }

        auto mark_all_objs = [&](std::vector<std::uint64_t>& bits) {
            for (std::size_t oid = 0; oid < num_objs; ++oid) {
                bits[oid >> 6] |= (1ULL << (oid & 63));
            }
        };
        auto mark_obj = [&](std::vector<std::uint64_t>& bits, int oid) {
            if (oid >= 0 && static_cast<std::size_t>(oid) < num_objs) {
                bits[static_cast<std::size_t>(oid) >> 6] |= (1ULL << (oid & 63));
            }
        };
        auto mark_obj_list = [&](std::vector<std::uint64_t>& bits, const std::vector<int>& objs) {
            for (int oid : objs) mark_obj(bits, oid);
        };

        std::unordered_map<std::string, std::vector<int>> var_dom_env;
        auto walk_effect = [&](auto& self, const Effect* e) -> void {
            if (!e) return;
            switch (e->kind) {
                case Effect::Kind::Empty:
                case Effect::Kind::NumericOp:
                    return;
                case Effect::Kind::And:
                case Effect::Kind::When:
                    for (const auto& c : e->children) self(self, c.get());
                    return;
                case Effect::Kind::Forall: {
                    std::vector<std::pair<std::string, std::pair<bool, std::vector<int>>>> saved;
                    saved.reserve(e->vars.size());
                    for (const auto& v : e->vars) {
                        auto it = var_dom_env.find(v.name);
                        if (it != var_dom_env.end()) {
                            saved.push_back({v.name, {true, std::move(it->second)}});
                        } else {
                            saved.push_back({v.name, {false, {}}});
                        }
                        var_dom_env[v.name] = get_objects_for_typespec(v.type);
                    }
                    for (const auto& c : e->children) self(self, c.get());
                    for (std::size_t si = saved.size(); si-- > 0;) {
                        auto& sv = saved[si];
                        if (sv.second.first) var_dom_env[sv.first] = std::move(sv.second.second);
                        else var_dom_env.erase(sv.first);
                    }
                    return;
                }
                case Effect::Kind::Atom:
                case Effect::Kind::NotAtom: {
                    auto pit = pred_to_id_.find(e->atom.predicate);
                    if (pit == pred_to_id_.end()) return;
                    const int pid = pit->second;
                    const std::size_t upid = static_cast<std::size_t>(pid);
                    if (is_static_[upid] || is_derived_[upid]) return;
                    const std::size_t ar = e->atom.args.size();
                    if (mod_obj_bits_[upid].size() != ar) return;

                    bool any_var = false;
                    bool all_consts_valid = true;
                    std::vector<int> const_tuple;
                    if (e->kind == Effect::Kind::Atom) const_tuple.reserve(ar);

                    for (std::size_t pos = 0; pos < ar; ++pos) {
                        const Term& t = e->atom.args[pos];
                        if (t.is_var) {
                            any_var = true;
                            auto vit = var_dom_env.find(t.name);
                            if (vit != var_dom_env.end()) {
                                mark_obj_list(mod_obj_bits_[upid][pos], vit->second);
                            } else {
                                mark_all_objs(mod_obj_bits_[upid][pos]);
                            }
                        } else {
                            auto oit = obj_to_id_.find(t.name);
                            if (oit != obj_to_id_.end()) {
                                mark_obj(mod_obj_bits_[upid][pos], oit->second);
                                if (e->kind == Effect::Kind::Atom) const_tuple.push_back(oit->second);
                            } else {
                                all_consts_valid = false;
                                mark_all_objs(mod_obj_bits_[upid][pos]);
                            }
                        }
                    }

                    if (e->kind == Effect::Kind::Atom) {
                        if (!any_var && all_consts_valid && const_tuple.size() == ar) {
                            out_ground_add_tuples[upid].push_back(std::move(const_tuple));
                        } else {
                            for (std::size_t pos = 0; pos < ar; ++pos) {
                                const Term& t = e->atom.args[pos];
                                if (t.is_var) {
                                    auto vit = var_dom_env.find(t.name);
                                    if (vit != var_dom_env.end()) {
                                        mark_obj_list(var_add_obj_bits_[upid][pos], vit->second);
                                    } else {
                                        mark_all_objs(var_add_obj_bits_[upid][pos]);
                                    }
                                } else {
                                    auto oit = obj_to_id_.find(t.name);
                                    if (oit != obj_to_id_.end()) {
                                        mark_obj(var_add_obj_bits_[upid][pos], oit->second);
                                    } else {
                                        mark_all_objs(var_add_obj_bits_[upid][pos]);
                                    }
                                }
                            }
                        }
                    }
                    return;
                }
            }
        };

        for (const auto& act : domain_.actions) {
            var_dom_env.clear();
            for (const auto& p : act.params) {
                var_dom_env[p.name] = get_objects_for_typespec(p.type);
            }
            walk_effect(walk_effect, act.effect.get());
        }

        // Only activate per-predicate partial tables when at least one object of the predicate's
        // declared parameter type at some position is excluded from mod_obj_bits_ / var_add_obj_bits_.
        std::vector<const PredicateDecl*> pred_decl_by_id(static_cast<std::size_t>(num_preds), nullptr);
        for (const auto& pd : domain_.predicates) {
            auto pit = pred_to_id_.find(pd.name);
            if (pit != pred_to_id_.end()) {
                pred_decl_by_id[static_cast<std::size_t>(pit->second)] = &pd;
            }
        }

        for (int pid = 0; pid < num_preds; ++pid) {
            const std::size_t upid = static_cast<std::size_t>(pid);
            if (is_static_[upid] || is_derived_[upid]) continue;
            const int ar = pred_arity_[upid];
            if (ar <= 0) continue;
            const PredicateDecl* pdecl = pred_decl_by_id[upid];
            bool any_mod_excl = false;
            bool any_add_excl = false;
            for (int pos = 0; pos < ar; ++pos) {
                std::vector<int> dom;
                if (pdecl && static_cast<std::size_t>(pos) < pdecl->params.size()) {
                    dom = get_objects_for_typespec(pdecl->params[static_cast<std::size_t>(pos)].type);
                } else {
                    dom.resize(num_objs);
                    for (std::size_t o = 0; o < num_objs; ++o) dom[o] = static_cast<int>(o);
                }
                for (int oid : dom) {
                    if (!test_mod_bit(pid, pos, oid)) any_mod_excl = true;
                    if (!test_var_add_bit(pid, pos, oid)) any_add_excl = true;
                    if (any_mod_excl && any_add_excl) break;
                }
                if (any_mod_excl && any_add_excl) break;
            }
            if (any_mod_excl) {
                has_partial_static_[upid] = 1;
            } else {
                mod_obj_bits_[upid].clear();
            }
            if (any_add_excl) {
                has_partial_add_bound_[upid] = 1;
            } else {
                var_add_obj_bits_[upid].clear();
                out_ground_add_tuples[upid].clear();
            }
        }
    }

    void build_predicates_and_init() {
        auto register_pred = [&](const std::string& name, int arity) -> int {
            auto it = pred_to_id_.find(name);
            if (it != pred_to_id_.end()) {
                return it->second;
            }
            int pid = static_cast<int>(id_to_pred_.size());
            pred_to_id_[name] = pid;
            id_to_pred_.push_back(name);
            pred_arity_.push_back(arity);
            is_derived_.push_back(false);
            return pid;
        };

        for (const auto& p : domain_.predicates) {
            register_pred(p.name, static_cast<int>(p.params.size()));
        }
        for (const auto& d : domain_.derived_predicates) {
            int pid = register_pred(d.head.name, static_cast<int>(d.head.params.size()));
            is_derived_[static_cast<std::size_t>(pid)] = true;
        }

        int num_preds = static_cast<int>(id_to_pred_.size());
        std::vector<bool> modified(static_cast<std::size_t>(num_preds), false);
        for (const auto& act : domain_.actions) {
            collect_modified_predicates(act.effect.get(), pred_to_id_, modified);
        }

        for (int i = 0; i < num_preds; ++i) {
            if (is_derived_[static_cast<std::size_t>(i)] && modified[static_cast<std::size_t>(i)]) {
                throw UnsupportedFeatureException(
                    "derived predicate '" + id_to_pred_[static_cast<std::size_t>(i)] +
                    "' cannot be modified by an action effect");
            }
        }

        is_static_.assign(static_cast<std::size_t>(num_preds), false);
        for (int i = 0; i < num_preds; ++i) {
            is_static_[static_cast<std::size_t>(i)] =
                !is_derived_[static_cast<std::size_t>(i)] && !modified[static_cast<std::size_t>(i)];
        }
        pred_stratum_.assign(static_cast<std::size_t>(num_preds), -1);

        static_fact_sets_.resize(static_cast<std::size_t>(num_preds));
        static_tuples_.resize(static_cast<std::size_t>(num_preds));
        reachable_fluent_tuples_.resize(static_cast<std::size_t>(num_preds));

        std::vector<std::vector<std::vector<int>>> ground_add_tuples;
        if (v28_split_ground_) {
            analyze_partial_static_predicates(num_preds, ground_add_tuples);
        }

        if (use_v26_sink_prune()) {
            sink_fact_threshold_ = compute_sink_fact_threshold();
            analyze_goal_only_predicates();
        }

        auto record_partial_static_tuple = [&](int pid, const std::vector<int>& args) {
            const std::size_t upid = static_cast<std::size_t>(pid);
            if (partial_init_sets_[upid].insert(args).second) {
                const int tidx = static_cast<int>(partial_static_tuples_[upid].size());
                partial_static_tuples_[upid].push_back(args);
                for (int pos = 0; pos < static_cast<int>(args.size()); ++pos) {
                    partial_static_arg_index_[PredArgKey{pid, pos, args[static_cast<std::size_t>(pos)]}]
                        .push_back(tidx);
                }
            }
        };
        auto record_fixed_pos_tuple = [&](int pid, const std::vector<int>& args) {
            const std::size_t upid = static_cast<std::size_t>(pid);
            if (fixed_pos_sets_[upid].insert(args).second) {
                const int tidx = static_cast<int>(fixed_pos_tuples_[upid].size());
                fixed_pos_tuples_[upid].push_back(args);
                for (int pos = 0; pos < static_cast<int>(args.size()); ++pos) {
                    fixed_pos_arg_index_[PredArgKey{pid, pos, args[static_cast<std::size_t>(pos)]}]
                        .push_back(tidx);
                }
            }
        };

        for (const auto& a : problem_.init_pos_atoms) {
            int pid = lookup_pred_id_checked(pred_to_id_, a.predicate);
            std::vector<int> args;
            args.reserve(a.args.size());
            for (const auto& t : a.args) {
                auto it = obj_to_id_.find(t.name);
                if (it == obj_to_id_.end()) {
                    throw ParseError("undeclared object '" + t.name + "' in :init");
                }
                args.push_back(it->second);
            }
            if (is_derived_[static_cast<std::size_t>(pid)]) {
                // Derived predicates are computed from base state, never stored as static/base init facts.
                continue;
            }
            if (is_static_[static_cast<std::size_t>(pid)]) {
                if (static_fact_sets_[static_cast<std::size_t>(pid)].insert(args).second) {
                    int tidx = static_cast<int>(static_tuples_[static_cast<std::size_t>(pid)].size());
                    static_tuples_[static_cast<std::size_t>(pid)].push_back(args);
                    for (int pos = 0; pos < static_cast<int>(args.size()); ++pos) {
                        static_arg_index_[PredArgKey{pid, pos, args[static_cast<std::size_t>(pos)]}].push_back(tidx);
                    }
                }
            } else {
                if (v28_split_ground_) {
                    if (is_atom_subtype_static(pid, args)) {
                        record_partial_static_tuple(pid, args);
                    }
                    if (is_atom_var_add_excluded(pid, args)) {
                        record_fixed_pos_tuple(pid, args);
                    }
                }
                if (is_irrelevant_goal_only_atom(pid, args)) {
                    continue;
                }
                int fid = get_or_create_fact(pid, args);
                init_fluent_fact_ids_.push_back(fid);
                mark_fact_reachable(pid, args, fid);
            }
        }

        if (v28_split_ground_) {
            for (int pid = 0; pid < num_preds; ++pid) {
                const std::size_t upid = static_cast<std::size_t>(pid);
                if (!has_partial_add_bound_[upid]) continue;
                for (const auto& gtup : ground_add_tuples[upid]) {
                    if (is_atom_var_add_excluded(pid, gtup)) {
                        record_fixed_pos_tuple(pid, gtup);
                    }
                }
            }
        }

        for (const auto& fl : problem_.init_fluents) {
            std::vector<int> args;
            args.reserve(fl.args.size());
            for (const auto& aname : fl.args) {
                auto it = obj_to_id_.find(aname);
                if (it == obj_to_id_.end()) {
                    throw ParseError("undeclared object '" + aname + "' in :init fluent");
                }
                args.push_back(it->second);
            }
            init_fluents_[fl.func_name][std::move(args)] = fl.value;
        }
    }

    void collect_derived_deps(const Formula* f,
                              bool neg,
                              int head_dense,
                              const std::vector<int>& pred_to_dense,
                              std::vector<std::vector<std::pair<int, bool>>>& adj) const {
        if (!f) return;
        switch (f->kind) {
            case Formula::Kind::True:
            case Formula::Kind::False:
            case Formula::Kind::Equals:
            case Formula::Kind::NumCompare:
                break;
            case Formula::Kind::Atom: {
                int pid = lookup_pred_id_checked(pred_to_id_, f->atom.predicate);
                if (is_derived_[static_cast<std::size_t>(pid)]) {
                    int target_dense = pred_to_dense[static_cast<std::size_t>(pid)];
                    adj[static_cast<std::size_t>(head_dense)].emplace_back(target_dense, neg);
                }
                break;
            }
            case Formula::Kind::Not:
                if (!f->children.empty()) {
                    collect_derived_deps(f->children[0].get(), !neg, head_dense, pred_to_dense, adj);
                }
                break;
            case Formula::Kind::Imply:
                if (f->children.size() >= 1) {
                    collect_derived_deps(f->children[0].get(), !neg, head_dense, pred_to_dense, adj);
                }
                if (f->children.size() >= 2) {
                    collect_derived_deps(f->children[1].get(), neg, head_dense, pred_to_dense, adj);
                }
                break;
            case Formula::Kind::And:
            case Formula::Kind::Or:
            case Formula::Kind::Forall:
            case Formula::Kind::Exists:
                for (const auto& c : f->children) {
                    collect_derived_deps(c.get(), neg, head_dense, pred_to_dense, adj);
                }
                break;
        }
    }

    void validate_and_stratify_derived() {
        if (domain_.derived_predicates.empty()) return;

        int num_preds = static_cast<int>(id_to_pred_.size());
        std::vector<int> dense_to_pred;
        std::vector<int> pred_to_dense(static_cast<std::size_t>(num_preds), -1);
        for (int pid = 0; pid < num_preds; ++pid) {
            if (is_derived_[static_cast<std::size_t>(pid)]) {
                pred_to_dense[static_cast<std::size_t>(pid)] = static_cast<int>(dense_to_pred.size());
                dense_to_pred.push_back(pid);
            }
        }

        int D = static_cast<int>(dense_to_pred.size());
        std::vector<std::vector<std::pair<int, bool>>> adj(static_cast<std::size_t>(D));
        for (const auto& dd : domain_.derived_predicates) {
            int pid = lookup_pred_id_checked(pred_to_id_, dd.head.name);
            int u = pred_to_dense[static_cast<std::size_t>(pid)];
            collect_derived_deps(dd.body.get(), false, u, pred_to_dense, adj);
        }

        // Tarjan's SCC over derived predicates.
        // Edges are u -> v (u depends on v), so SCCs are popped in topological
        // dependency order (leaves / lowest stratum first).
        std::vector<int> index(static_cast<std::size_t>(D), -1);
        std::vector<int> lowlink(static_cast<std::size_t>(D), 0);
        std::vector<bool> on_stack(static_cast<std::size_t>(D), false);
        std::vector<int> st;
        std::vector<int> scc_id(static_cast<std::size_t>(D), -1);
        std::vector<std::vector<int>> sccs;
        int cur_index = 0;

        auto strongconnect = [&](auto& self, int u) -> void {
            index[static_cast<std::size_t>(u)] = cur_index;
            lowlink[static_cast<std::size_t>(u)] = cur_index;
            cur_index++;
            st.push_back(u);
            on_stack[static_cast<std::size_t>(u)] = true;

            for (const auto& [v, _is_neg] : adj[static_cast<std::size_t>(u)]) {
                if (index[static_cast<std::size_t>(v)] < 0) {
                    self(self, v);
                    lowlink[static_cast<std::size_t>(u)] = std::min(
                        lowlink[static_cast<std::size_t>(u)],
                        lowlink[static_cast<std::size_t>(v)]);
                } else if (on_stack[static_cast<std::size_t>(v)]) {
                    lowlink[static_cast<std::size_t>(u)] = std::min(
                        lowlink[static_cast<std::size_t>(u)],
                        index[static_cast<std::size_t>(v)]);
                }
            }

            if (lowlink[static_cast<std::size_t>(u)] == index[static_cast<std::size_t>(u)]) {
                int sid = static_cast<int>(sccs.size());
                sccs.emplace_back();
                while (true) {
                    int w = st.back();
                    st.pop_back();
                    on_stack[static_cast<std::size_t>(w)] = false;
                    scc_id[static_cast<std::size_t>(w)] = sid;
                    sccs.back().push_back(w);
                    if (w == u) break;
                }
            }
        };

        for (int u = 0; u < D; ++u) {
            if (index[static_cast<std::size_t>(u)] < 0) {
                strongconnect(strongconnect, u);
            }
        }

        int num_strata = static_cast<int>(sccs.size());
        task_.strata_axioms.resize(static_cast<std::size_t>(num_strata));
        task_.stratum_is_recursive.assign(static_cast<std::size_t>(num_strata), false);

        for (int s = 0; s < num_strata; ++s) {
            bool rec = (sccs[static_cast<std::size_t>(s)].size() > 1);
            for (int u : sccs[static_cast<std::size_t>(s)]) {
                int pid = dense_to_pred[static_cast<std::size_t>(u)];
                pred_stratum_[static_cast<std::size_t>(pid)] = s;
                for (const auto& [v, is_neg] : adj[static_cast<std::size_t>(u)]) {
                    if (scc_id[static_cast<std::size_t>(v)] == s) {
                        if (is_neg) {
                            throw UnsupportedFeatureException(
                                "unstratifiable negative dependency cycle in :derived predicates involving '" +
                                id_to_pred_[static_cast<std::size_t>(pid)] + "'");
                        }
                        rec = true;
                    }
                }
            }
            task_.stratum_is_recursive[static_cast<std::size_t>(s)] = rec;
        }
    }

    void build_var_incidence(GroundingRuleInfo& info) {
        const std::size_t n = info.param_candidates.size();
        info.var_incidence.assign(n, GroundingRuleInfo::VarIncidence{});
        auto add_atom_list = [&](const std::vector<TopLevelAtom>& atoms, bool is_stat) {
            for (int i = 0; i < static_cast<int>(atoms.size()); ++i) {
                for (const auto& arg : atoms[static_cast<std::size_t>(i)].args) {
                    if (arg.is_param) {
                        auto& inc = info.var_incidence[static_cast<std::size_t>(arg.index)];
                        auto& vec = is_stat ? inc.static_atoms : inc.fluent_atoms;
                        if (vec.empty() || vec.back() != i) {
                            vec.push_back(i);
                        }
                    }
                }
            }
        };
        add_atom_list(info.static_atoms, true);
        add_atom_list(info.fluent_atoms, false);
        // Check multi-argument indexed atoms BEFORE 1-ary atoms so tight index buckets
        // (e.g., conn/2 of size 4) prune before huge 1-ary predicates (e.g., place/1 of size 4356).
        for (std::size_t v = 0; v < n; ++v) {
            auto& sv = info.var_incidence[v].static_atoms;
            std::stable_sort(sv.begin(), sv.end(), [&](int a, int b) {
                return info.static_atoms[static_cast<std::size_t>(a)].args.size() >
                       info.static_atoms[static_cast<std::size_t>(b)].args.size();
            });
            auto& fv = info.var_incidence[v].fluent_atoms;
            std::stable_sort(fv.begin(), fv.end(), [&](int a, int b) {
                return info.fluent_atoms[static_cast<std::size_t>(a)].args.size() >
                       info.fluent_atoms[static_cast<std::size_t>(b)].args.size();
            });
        }
        for (int i = 0; i < static_cast<int>(info.eqs.size()); ++i) {
            const auto& eq = info.eqs[static_cast<std::size_t>(i)];
            if (eq.lhs.is_param) {
                info.var_incidence[static_cast<std::size_t>(eq.lhs.index)].eqs.push_back(i);
            }
            if (eq.rhs.is_param && (!eq.lhs.is_param || eq.rhs.index != eq.lhs.index)) {
                info.var_incidence[static_cast<std::size_t>(eq.rhs.index)].eqs.push_back(i);
            }
        }
        for (int i = 0; i < static_cast<int>(info.neqs.size()); ++i) {
            const auto& neq = info.neqs[static_cast<std::size_t>(i)];
            if (neq.lhs.is_param) {
                info.var_incidence[static_cast<std::size_t>(neq.lhs.index)].neqs.push_back(i);
            }
            if (neq.rhs.is_param && (!neq.lhs.is_param || neq.rhs.index != neq.lhs.index)) {
                info.var_incidence[static_cast<std::size_t>(neq.rhs.index)].neqs.push_back(i);
            }
        }
    }

    bool try_compile_simple_pre(const Formula* f,
                                bool negate,
                                const std::unordered_map<std::string, int>& param_to_idx,
                                CompiledSimpleAction& ca) {
        if (!f) {
            if (negate) ca.always_false = true;
            return true;
        }
        switch (f->kind) {
            case Formula::Kind::True:
                if (negate) ca.always_false = true;
                return true;
            case Formula::Kind::False:
                if (!negate) ca.always_false = true;
                return true;
            case Formula::Kind::Not:
                if (f->children.empty()) {
                    if (negate) ca.always_false = true;
                    return true;
                }
                return try_compile_simple_pre(f->children[0].get(), !negate, param_to_idx, ca);
            case Formula::Kind::And:
                if (negate) return false;
                for (const auto& c : f->children) {
                    if (!try_compile_simple_pre(c.get(), false, param_to_idx, ca)) return false;
                }
                return true;
            case Formula::Kind::Or:
                if (!negate) return false;
                for (const auto& c : f->children) {
                    if (!try_compile_simple_pre(c.get(), true, param_to_idx, ca)) return false;
                }
                return true;
            case Formula::Kind::Atom: {
                int pid = lookup_pred_id_checked(pred_to_id_, f->atom.predicate);
                TopLevelAtom tla;
                tla.pred_id = pid;
                tla.args.reserve(f->atom.args.size());
                for (const auto& a : f->atom.args) {
                    tla.args.push_back(resolve_arg_ref(a, param_to_idx, obj_to_id_));
                }
                if (is_static_[static_cast<std::size_t>(pid)]) {
                    if (!negate) ca.static_pos.push_back(std::move(tla));
                    else ca.static_neg.push_back(std::move(tla));
                } else {
                    if (!negate) ca.fluent_pos_pre.push_back(std::move(tla));
                    else ca.fluent_neg_pre.push_back(std::move(tla));
                }
                return true;
            }
            case Formula::Kind::Equals: {
                auto l = resolve_arg_ref(f->eq_lhs, param_to_idx, obj_to_id_);
                auto r = resolve_arg_ref(f->eq_rhs, param_to_idx, obj_to_id_);
                if (!negate) ca.eqs.push_back(TopLevelEq{l, r});
                else ca.neqs.push_back(TopLevelNeq{l, r});
                return true;
            }
            default:
                return false;
        }
    }

    bool try_compile_simple_eff(const Effect* e,
                                const std::unordered_map<std::string, int>& param_to_idx,
                                CompiledSimpleAction& ca) {
        if (!e) return true;
        switch (e->kind) {
            case Effect::Kind::Empty:
                return true;
            case Effect::Kind::And:
                for (const auto& c : e->children) {
                    if (!try_compile_simple_eff(c.get(), param_to_idx, ca)) return false;
                }
                return true;
            case Effect::Kind::Atom:
            case Effect::Kind::NotAtom: {
                int pid = lookup_pred_id_checked(pred_to_id_, e->atom.predicate);
                TopLevelAtom tla;
                tla.pred_id = pid;
                tla.args.reserve(e->atom.args.size());
                for (const auto& a : e->atom.args) {
                    tla.args.push_back(resolve_arg_ref(a, param_to_idx, obj_to_id_));
                }
                if (e->kind == Effect::Kind::Atom) ca.adds.push_back(std::move(tla));
                else ca.dels.push_back(std::move(tla));
                return true;
            }
            case Effect::Kind::NumericOp: {
                if (e->num_op != "increase" || e->fluent_name != "total-cost" ||
                    !e->fluent_args.empty() || !e->num_expr) {
                    return false;
                }
                if (e->num_expr->kind == NumExpr::Kind::Number) {
                    ca.const_cost += e->num_expr->number_val;
                    ca.saw_cost_increase = true;
                    return true;
                }
                if (e->num_expr->kind == NumExpr::Kind::Fluent &&
                    init_fluents_.contains(e->num_expr->fluent_name)) {
                    CompiledSimpleAction::FluentCostTerm ft;
                    ft.func_name = e->num_expr->fluent_name;
                    ft.args.reserve(e->num_expr->fluent_args.size());
                    for (const auto& t : e->num_expr->fluent_args) {
                        ft.args.push_back(resolve_arg_ref(t, param_to_idx, obj_to_id_));
                    }
                    ca.fluent_cost_terms.push_back(std::move(ft));
                    ca.saw_cost_increase = true;
                    return true;
                }
                return false;
            }
            default:
                return false;
        }
    }

    static bool formula_branch_has_positive_constraint(const Formula* f) {
        if (!f) return false;
        switch (f->kind) {
            case Formula::Kind::False:
            case Formula::Kind::Atom:
            case Formula::Kind::Equals:
                return true;
            case Formula::Kind::And:
                for (const auto& c : f->children) {
                    if (formula_branch_has_positive_constraint(c.get())) return true;
                }
                return false;
            case Formula::Kind::Or:
                if (f->children.empty()) return true;
                for (const auto& c : f->children) {
                    if (!formula_branch_has_positive_constraint(c.get())) return false;
                }
                return true;
            default:
                return false;
        }
    }

    bool tighten_param_candidates_from_static(GroundingRuleInfo& info) const {
        const std::size_t n = info.param_candidates.size();
        for (std::size_t v = 0; v < n; ++v) {
            if (info.param_candidates[v].empty()) return false;
        }
        if (info.static_atoms.empty() && info.eqs.empty()) return true;

        std::vector<int> scratch;
        for (int pass = 0; pass < 4; ++pass) {
            bool new_singleton = false;

            for (const auto& eq : info.eqs) {
                if (!eq.lhs.is_param && !eq.rhs.is_param) {
                    if (eq.lhs.index != eq.rhs.index) return false;
                } else if (eq.lhs.is_param && !eq.rhs.is_param) {
                    auto& dom = info.param_candidates[static_cast<std::size_t>(eq.lhs.index)];
                    if (!std::binary_search(dom.begin(), dom.end(), eq.rhs.index)) return false;
                    if (dom.size() != 1) {
                        dom.assign(1, eq.rhs.index);
                        new_singleton = true;
                    }
                } else if (!eq.lhs.is_param && eq.rhs.is_param) {
                    auto& dom = info.param_candidates[static_cast<std::size_t>(eq.rhs.index)];
                    if (!std::binary_search(dom.begin(), dom.end(), eq.lhs.index)) return false;
                    if (dom.size() != 1) {
                        dom.assign(1, eq.lhs.index);
                        new_singleton = true;
                    }
                } else if (eq.lhs.index != eq.rhs.index) {
                    auto& d1 = info.param_candidates[static_cast<std::size_t>(eq.lhs.index)];
                    auto& d2 = info.param_candidates[static_cast<std::size_t>(eq.rhs.index)];
                    const std::size_t s1 = d1.size(), s2 = d2.size();
                    scratch.clear();
                    std::set_intersection(d1.begin(), d1.end(), d2.begin(), d2.end(),
                                          std::back_inserter(scratch));
                    if (scratch.empty()) return false;
                    if (scratch.size() != s1) {
                        d1 = scratch;
                        if (d1.size() == 1) new_singleton = true;
                    }
                    if (scratch.size() != s2) {
                        d2 = scratch;
                        if (d2.size() == 1) new_singleton = true;
                    }
                }
            }

            for (const auto& sa : info.static_atoms) {
                const int pid = sa.pred_id;
                const int arity = static_cast<int>(sa.args.size());
                if (arity == 0) {
                    if (static_fact_sets_[static_cast<std::size_t>(pid)].empty()) return false;
                    continue;
                }
                const auto& tuples = static_tuples_[static_cast<std::size_t>(pid)];
                if (tuples.empty()) return false;

                std::vector<int> known_val(static_cast<std::size_t>(arity), -1);
                std::vector<int> free_vars;
                const std::vector<int>* best_kbucket = nullptr;
                for (int pos = 0; pos < arity; ++pos) {
                    const auto& ar = sa.args[static_cast<std::size_t>(pos)];
                    int kval = -1;
                    if (!ar.is_param) {
                        kval = ar.index;
                    } else if (info.param_candidates[static_cast<std::size_t>(ar.index)].size() == 1) {
                        kval = info.param_candidates[static_cast<std::size_t>(ar.index)][0];
                    }
                    if (kval >= 0) {
                        known_val[static_cast<std::size_t>(pos)] = kval;
                        auto iit = static_arg_index_.find(PredArgKey{pid, pos, kval});
                        if (iit == static_arg_index_.end() || iit->second.empty()) return false;
                        if (best_kbucket == nullptr || iit->second.size() < best_kbucket->size()) {
                            best_kbucket = &iit->second;
                        }
                    } else {
                        if (std::find(free_vars.begin(), free_vars.end(), ar.index) == free_vars.end()) {
                            free_vars.push_back(ar.index);
                        }
                    }
                }

                if (free_vars.empty()) {
                    if (!static_fact_sets_[static_cast<std::size_t>(pid)].contains(known_val)) {
                        return false;
                    }
                    continue;
                }

                if (free_vars.size() == 1) {
                    const int fv = free_vars[0];
                    auto& dom = info.param_candidates[static_cast<std::size_t>(fv)];
                    const std::size_t old_sz = dom.size();
                    scratch.clear();
                    auto scan_tup = [&](const std::vector<int>& tup) {
                        int fval = -1;
                        for (int pos = 0; pos < arity; ++pos) {
                            const int tv = tup[static_cast<std::size_t>(pos)];
                            if (known_val[static_cast<std::size_t>(pos)] >= 0) {
                                if (tv != known_val[static_cast<std::size_t>(pos)]) return;
                            } else {
                                if (fval < 0) fval = tv;
                                else if (tv != fval) return;
                            }
                        }
                        if (fval >= 0 && std::binary_search(dom.begin(), dom.end(), fval)) {
                            scratch.push_back(fval);
                        }
                    };
                    if (best_kbucket != nullptr) {
                        for (int tidx : *best_kbucket) scan_tup(tuples[static_cast<std::size_t>(tidx)]);
                    } else {
                        for (const auto& tup : tuples) scan_tup(tup);
                    }
                    std::sort(scratch.begin(), scratch.end());
                    scratch.erase(std::unique(scratch.begin(), scratch.end()), scratch.end());
                    if (scratch.empty()) return false;
                    if (scratch.size() < old_sz) {
                        dom = scratch;
                        if (dom.size() == 1) new_singleton = true;
                    }
                } else {
                    if (best_kbucket != nullptr && best_kbucket->size() <= 256) {
                        std::vector<std::vector<int>> allowed(free_vars.size());
                        for (int tidx : *best_kbucket) {
                            const auto& tup = tuples[static_cast<std::size_t>(tidx)];
                            bool ok = true;
                            for (int pos = 0; pos < arity; ++pos) {
                                if (known_val[static_cast<std::size_t>(pos)] >= 0 &&
                                    tup[static_cast<std::size_t>(pos)] != known_val[static_cast<std::size_t>(pos)]) {
                                    ok = false;
                                    break;
                                }
                            }
                            if (!ok) continue;
                            for (int pos = 0; pos < arity; ++pos) {
                                if (known_val[static_cast<std::size_t>(pos)] >= 0) continue;
                                const int v = sa.args[static_cast<std::size_t>(pos)].index;
                                const int tv = tup[static_cast<std::size_t>(pos)];
                                const auto& dom = info.param_candidates[static_cast<std::size_t>(v)];
                                if (!std::binary_search(dom.begin(), dom.end(), tv)) {
                                    ok = false;
                                    break;
                                }
                            }
                            if (!ok) continue;
                            for (int p1 = 0; p1 < arity && ok; ++p1) {
                                if (known_val[static_cast<std::size_t>(p1)] >= 0) continue;
                                for (int p2 = p1 + 1; p2 < arity; ++p2) {
                                    if (known_val[static_cast<std::size_t>(p2)] < 0 &&
                                        sa.args[static_cast<std::size_t>(p1)].index ==
                                            sa.args[static_cast<std::size_t>(p2)].index &&
                                        tup[static_cast<std::size_t>(p1)] != tup[static_cast<std::size_t>(p2)]) {
                                        ok = false;
                                        break;
                                    }
                                }
                            }
                            if (!ok) continue;
                            for (int pos = 0; pos < arity; ++pos) {
                                if (known_val[static_cast<std::size_t>(pos)] >= 0) continue;
                                const int v = sa.args[static_cast<std::size_t>(pos)].index;
                                for (std::size_t fi = 0; fi < free_vars.size(); ++fi) {
                                    if (free_vars[fi] == v) {
                                        allowed[fi].push_back(tup[static_cast<std::size_t>(pos)]);
                                        break;
                                    }
                                }
                            }
                        }
                        for (std::size_t fi = 0; fi < free_vars.size(); ++fi) {
                            auto& avec = allowed[fi];
                            std::sort(avec.begin(), avec.end());
                            avec.erase(std::unique(avec.begin(), avec.end()), avec.end());
                            if (avec.empty()) return false;
                            auto& dom = info.param_candidates[static_cast<std::size_t>(free_vars[fi])];
                            if (avec.size() < dom.size()) {
                                dom = std::move(avec);
                                if (dom.size() == 1) new_singleton = true;
                            }
                        }
                    } else {
                        for (int pos = 0; pos < arity; ++pos) {
                            if (known_val[static_cast<std::size_t>(pos)] >= 0) continue;
                            const int v = sa.args[static_cast<std::size_t>(pos)].index;
                            auto& dom = info.param_candidates[static_cast<std::size_t>(v)];
                            const std::size_t old_sz = dom.size();
                            scratch.clear();
                            scratch.reserve(old_sz);
                            for (int oid : dom) {
                                auto iit = static_arg_index_.find(PredArgKey{pid, pos, oid});
                                if (iit != static_arg_index_.end() && !iit->second.empty()) {
                                    scratch.push_back(oid);
                                }
                            }
                            if (scratch.empty()) return false;
                            if (scratch.size() < old_sz) {
                                dom = scratch;
                                if (dom.size() == 1) new_singleton = true;
                            }
                        }
                    }
                }
            }

            if (!new_singleton) break;
        }
        return true;
    }

    static bool formula_has_num_compare(const Formula* f) {
        if (!f) return false;
        if (f->kind == Formula::Kind::NumCompare) return true;
        for (const auto& c : f->children) {
            if (formula_has_num_compare(c.get())) return true;
        }
        return false;
    }

    static bool effect_has_numeric_or_num_compare(const Effect* e) {
        if (!e) return false;
        if (e->kind == Effect::Kind::NumericOp) return true;
        if (e->kind == Effect::Kind::When && formula_has_num_compare(e->condition.get())) {
            return true;
        }
        for (const auto& c : e->children) {
            if (effect_has_numeric_or_num_compare(c.get())) return true;
        }
        return false;
    }

    void mark_formula_read_preds(const Formula* f, std::vector<bool>& pred_read) const {
        if (!f) return;
        switch (f->kind) {
            case Formula::Kind::Atom: {
                auto it = pred_to_id_.find(f->atom.predicate);
                if (it != pred_to_id_.end()) {
                    pred_read[static_cast<std::size_t>(it->second)] = true;
                }
                break;
            }
            case Formula::Kind::Not:
            case Formula::Kind::And:
            case Formula::Kind::Or:
            case Formula::Kind::Imply:
            case Formula::Kind::Forall:
            case Formula::Kind::Exists:
                for (const auto& c : f->children) {
                    mark_formula_read_preds(c.get(), pred_read);
                }
                break;
            default:
                break;
        }
    }

    void mark_effect_cond_read_preds(const Effect* e, std::vector<bool>& pred_read) const {
        if (!e) return;
        switch (e->kind) {
            case Effect::Kind::When:
                mark_formula_read_preds(e->condition.get(), pred_read);
                for (const auto& c : e->children) {
                    mark_effect_cond_read_preds(c.get(), pred_read);
                }
                break;
            case Effect::Kind::And:
            case Effect::Kind::Forall:
                for (const auto& c : e->children) {
                    mark_effect_cond_read_preds(c.get(), pred_read);
                }
                break;
            default:
                break;
        }
    }

    void mark_formula_neg_preds(const Formula* f, bool neg, std::vector<bool>& pred_neg) const {
        if (!f) return;
        switch (f->kind) {
            case Formula::Kind::Atom: {
                if (neg) {
                    auto it = pred_to_id_.find(f->atom.predicate);
                    if (it != pred_to_id_.end()) {
                        pred_neg[static_cast<std::size_t>(it->second)] = true;
                    }
                }
                break;
            }
            case Formula::Kind::Not:
                if (!f->children.empty()) {
                    mark_formula_neg_preds(f->children[0].get(), !neg, pred_neg);
                }
                break;
            case Formula::Kind::Imply:
                if (f->children.size() >= 1) {
                    mark_formula_neg_preds(f->children[0].get(), !neg, pred_neg);
                }
                if (f->children.size() >= 2) {
                    mark_formula_neg_preds(f->children[1].get(), neg, pred_neg);
                }
                break;
            case Formula::Kind::And:
            case Formula::Kind::Or:
            case Formula::Kind::Forall:
            case Formula::Kind::Exists:
                for (const auto& c : f->children) {
                    mark_formula_neg_preds(c.get(), neg, pred_neg);
                }
                break;
            default:
                break;
        }
    }

    // Identify pure goal-only fluent predicates (never read in any action precondition,
    // conditional-effect condition, or derived axiom body, and appearing only positively
    // and unquantified in the NNF goal) and index their positive ground goal tuples.
    // Under v26_ground_split, also identify pure-monotone fluent predicates (never appearing
    // negatively in any NNF precondition or goal, never in any conditional-effect condition,
    // and never in any derived axiom body).
    void analyze_goal_only_predicates() {
        const std::size_t num_preds = id_to_pred_.size();
        const bool do_v26_sink = use_v26_sink_prune();
        std::vector<bool> pred_read(num_preds, false);
        std::vector<bool> pred_neg(num_preds, false);
        std::vector<bool> pred_in_ce_cond(num_preds, false);
        std::vector<bool> pred_in_axiom_body(num_preds, false);
        for (const auto& act : domain_.actions) {
            mark_formula_read_preds(act.precondition.get(), pred_read);
            mark_effect_cond_read_preds(act.effect.get(), pred_read);
            if (do_v26_sink) {
                mark_formula_neg_preds(act.precondition.get(), false, pred_neg);
                mark_effect_cond_read_preds(act.effect.get(), pred_in_ce_cond);
            }
        }
        for (const auto& dd : domain_.derived_predicates) {
            mark_formula_read_preds(dd.body.get(), pred_read);
            if (do_v26_sink) {
                mark_formula_read_preds(dd.body.get(), pred_in_axiom_body);
            }
        }
        if (do_v26_sink) {
            mark_formula_neg_preds(problem_.goal.get(), false, pred_neg);
        }

        pred_goal_only_.assign(num_preds, false);
        pred_pure_monotone_.assign(num_preds, false);
        for (std::size_t pid = 0; pid < num_preds; ++pid) {
            if (!is_static_[pid] && !is_derived_[pid] && !pred_read[pid]) {
                pred_goal_only_[pid] = true;
            }
            if (do_v26_sink && !is_static_[pid] && !is_derived_[pid] &&
                !pred_neg[pid] && !pred_in_ce_cond[pid] && !pred_in_axiom_body[pid]) {
                pred_pure_monotone_[pid] = true;
            }
        }
        goal_pos_tuples_.assign(num_preds, {});

        auto nnf_goal = nnf_transform(problem_.goal.get(), false);
        auto scan_goal = [&](auto& self, const Formula* f, bool under_neg_or_quant) -> void {
            if (!f) return;
            switch (f->kind) {
                case Formula::Kind::True:
                case Formula::Kind::False:
                case Formula::Kind::Equals:
                case Formula::Kind::NumCompare:
                    break;
                case Formula::Kind::Not:
                case Formula::Kind::Forall:
                case Formula::Kind::Exists:
                    for (const auto& c : f->children) {
                        self(self, c.get(), true);
                    }
                    break;
                case Formula::Kind::Or:
                case Formula::Kind::Imply:
                    for (const auto& c : f->children) {
                        self(self, c.get(), do_v26_sink ? true : under_neg_or_quant);
                    }
                    break;
                case Formula::Kind::And:
                    for (const auto& c : f->children) {
                        self(self, c.get(), under_neg_or_quant);
                    }
                    break;
                case Formula::Kind::Atom: {
                    auto pit = pred_to_id_.find(f->atom.predicate);
                    if (pit == pred_to_id_.end()) break;
                    const int pid = pit->second;
                    if (!pred_goal_only_[static_cast<std::size_t>(pid)]) break;
                    if (under_neg_or_quant) {
                        pred_goal_only_[static_cast<std::size_t>(pid)] = false;
                        goal_pos_tuples_[static_cast<std::size_t>(pid)].clear();
                        break;
                    }
                    std::vector<int> args;
                    args.reserve(f->atom.args.size());
                    bool ok = true;
                    for (const auto& t : f->atom.args) {
                        if (t.is_var) {
                            ok = false;
                            break;
                        }
                        auto oit = obj_to_id_.find(t.name);
                        if (oit == obj_to_id_.end()) {
                            ok = false;
                            break;
                        }
                        args.push_back(oit->second);
                    }
                    if (!ok) {
                        pred_goal_only_[static_cast<std::size_t>(pid)] = false;
                        goal_pos_tuples_[static_cast<std::size_t>(pid)].clear();
                        break;
                    }
                    goal_pos_tuples_[static_cast<std::size_t>(pid)].push_back(std::move(args));
                    break;
                }
            }
        };
        scan_goal(scan_goal, nnf_goal.get(), false);
        for (auto& vec : goal_pos_tuples_) {
            if (vec.size() > 1) {
                std::sort(vec.begin(), vec.end());
                vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            }
        }
    }

    struct LiftedEffectGuard {
        std::vector<TopLevelAtom> static_atoms;
        std::vector<TopLevelAtom> fluent_atoms;
        std::vector<TopLevelEq> eqs;
        std::vector<TopLevelNeq> neqs;

        bool empty() const {
            return static_atoms.empty() && fluent_atoms.empty() && eqs.empty() && neqs.empty();
        }
        void normalize() {
            auto dedup = [](auto& v) {
                if (v.size() > 1) {
                    std::sort(v.begin(), v.end());
                    v.erase(std::unique(v.begin(), v.end()), v.end());
                }
            };
            dedup(static_atoms);
            dedup(fluent_atoms);
            dedup(eqs);
            dedup(neqs);
        }
    };

    bool resolve_safe_action_arg(const Term& t,
                                 const std::unordered_map<std::string, int>& param_to_idx,
                                 const std::unordered_map<std::string, int>& shadow_count,
                                 TopLevelAtom::ArgRef& out) const {
        if (t.is_var) {
            auto sit = shadow_count.find(t.name);
            if (sit != shadow_count.end() && sit->second > 0) return false;
            auto pit = param_to_idx.find(t.name);
            if (pit == param_to_idx.end()) return false;
            out = TopLevelAtom::ArgRef{true, pit->second};
            return true;
        }
        auto oit = obj_to_id_.find(t.name);
        if (oit == obj_to_id_.end()) return false;
        out = TopLevelAtom::ArgRef{false, oit->second};
        return true;
    }

    void collect_safe_when_constraints(const Formula* f,
                                       const std::unordered_map<std::string, int>& param_to_idx,
                                       const std::unordered_map<std::string, int>& shadow_count,
                                       LiftedEffectGuard& out,
                                       bool& statically_false) const {
        if (!f || statically_false) return;
        if (f->kind == Formula::Kind::False) {
            statically_false = true;
            return;
        }
        if (f->kind == Formula::Kind::And) {
            for (const auto& c : f->children) {
                collect_safe_when_constraints(c.get(), param_to_idx, shadow_count, out, statically_false);
                if (statically_false) return;
            }
            return;
        }
        if (f->kind == Formula::Kind::Atom) {
            auto pit = pred_to_id_.find(f->atom.predicate);
            if (pit == pred_to_id_.end()) return;
            const int pid = pit->second;
            TopLevelAtom tla;
            tla.pred_id = pid;
            tla.args.reserve(f->atom.args.size());
            for (const auto& a : f->atom.args) {
                TopLevelAtom::ArgRef ar;
                if (!resolve_safe_action_arg(a, param_to_idx, shadow_count, ar)) return;
                tla.args.push_back(ar);
            }
            if (is_static_[static_cast<std::size_t>(pid)]) {
                out.static_atoms.push_back(std::move(tla));
            } else {
                out.fluent_atoms.push_back(std::move(tla));
            }
        } else if (f->kind == Formula::Kind::Equals) {
            TopLevelAtom::ArgRef l, r;
            if (!resolve_safe_action_arg(f->eq_lhs, param_to_idx, shadow_count, l) ||
                !resolve_safe_action_arg(f->eq_rhs, param_to_idx, shadow_count, r)) {
                return;
            }
            if (r < l) std::swap(l, r);
            out.eqs.push_back(TopLevelEq{l, r});
        } else if (f->kind == Formula::Kind::Not &&
                   f->children.size() == 1 &&
                   f->children[0] &&
                   f->children[0]->kind == Formula::Kind::Equals) {
            const auto& eq = f->children[0];
            TopLevelAtom::ArgRef l, r;
            if (!resolve_safe_action_arg(eq->eq_lhs, param_to_idx, shadow_count, l) ||
                !resolve_safe_action_arg(eq->eq_rhs, param_to_idx, shadow_count, r)) {
                return;
            }
            if (r < l) std::swap(l, r);
            out.neqs.push_back(TopLevelNeq{l, r});
        }
    }

    // Verify that every top-level Atom/Equals/Not(Equals) inside an NNF formula
    // (including across top-level And/Or branches) uses only declared preds/objects
    // and action parameters (so pushing into ActionDNFBuilder cannot throw surprises).
    bool formula_dnf_terms_valid(const Formula* f,
                                 const std::unordered_map<std::string, int>& param_to_idx) const {
        if (!f) return true;
        auto check_term = [&](const Term& t) -> bool {
            if (t.is_var) return param_to_idx.contains(t.name);
            return obj_to_id_.contains(t.name);
        };
        switch (f->kind) {
            case Formula::Kind::True:
            case Formula::Kind::False:
                return true;
            case Formula::Kind::And:
            case Formula::Kind::Or:
                for (const auto& c : f->children) {
                    if (!formula_dnf_terms_valid(c.get(), param_to_idx)) return false;
                }
                return true;
            case Formula::Kind::Atom:
                if (!pred_to_id_.contains(f->atom.predicate)) return false;
                for (const auto& a : f->atom.args) {
                    if (!check_term(a)) return false;
                }
                return true;
            case Formula::Kind::Equals:
                return check_term(f->eq_lhs) && check_term(f->eq_rhs);
            case Formula::Kind::Not:
                if (f->children.size() == 1 && f->children[0] &&
                    f->children[0]->kind == Formula::Kind::Equals) {
                    return check_term(f->children[0]->eq_lhs) && check_term(f->children[0]->eq_rhs);
                }
                return true;
            case Formula::Kind::NumCompare:
                return false;
            default:
                return true;
        }
    }

    // Intersect top-level action-parameter guard constraints across all effect branches.
    // Returns true if every fluent effect branch shares non-empty common guard constraints
    // (and the action has zero unconditional fluent effects and zero numeric effects).
    bool extract_common_effect_guard(const Effect* eff,
                                     const std::unordered_map<std::string, int>& param_to_idx,
                                     LiftedEffectGuard& out_common) const {
        if (!eff || effect_has_numeric_or_num_compare(eff)) return false;
        std::unordered_map<std::string, int> shadow_count;
        bool has_uncond = false;
        bool has_branch = false;
        LiftedEffectGuard acc;

        auto intersect_vec = [](auto& dst, const auto& src) {
            std::decay_t<decltype(dst)> tmp;
            std::set_intersection(dst.begin(), dst.end(), src.begin(), src.end(),
                                  std::back_inserter(tmp));
            dst.swap(tmp);
        };

        auto dfs = [&](auto& self, const Effect* e, const LiftedEffectGuard& inherited) -> void {
            if (!e || has_uncond) return;
            switch (e->kind) {
                case Effect::Kind::Empty:
                    return;
                case Effect::Kind::NumericOp:
                    has_uncond = true;
                    return;
                case Effect::Kind::Atom:
                case Effect::Kind::NotAtom: {
                    if (inherited.empty()) {
                        has_uncond = true;
                        return;
                    }
                    LiftedEffectGuard norm = inherited;
                    norm.normalize();
                    if (!has_branch) {
                        acc = std::move(norm);
                        has_branch = true;
                    } else {
                        intersect_vec(acc.static_atoms, norm.static_atoms);
                        intersect_vec(acc.fluent_atoms, norm.fluent_atoms);
                        intersect_vec(acc.eqs, norm.eqs);
                        intersect_vec(acc.neqs, norm.neqs);
                        if (acc.empty()) {
                            has_uncond = true;
                        }
                    }
                    return;
                }
                case Effect::Kind::And:
                    for (const auto& c : e->children) {
                        self(self, c.get(), inherited);
                        if (has_uncond) return;
                    }
                    return;
                case Effect::Kind::Forall: {
                    for (const auto& v : e->vars) ++shadow_count[v.name];
                    for (const auto& c : e->children) {
                        self(self, c.get(), inherited);
                        if (has_uncond) break;
                    }
                    for (const auto& v : e->vars) --shadow_count[v.name];
                    return;
                }
                case Effect::Kind::When: {
                    auto nnf = nnf_transform(e->condition.get(), false);
                    LiftedEffectGuard next_g = inherited;
                    bool stat_false = false;
                    collect_safe_when_constraints(nnf.get(), param_to_idx, shadow_count,
                                                  next_g, stat_false);
                    if (stat_false) return;
                    for (const auto& c : e->children) {
                        self(self, c.get(), next_g);
                        if (has_uncond) return;
                    }
                    return;
                }
            }
        };

        LiftedEffectGuard empty_guard;
        dfs(dfs, eff, empty_guard);
        if (has_uncond || !has_branch || acc.empty()) return false;
        out_common = std::move(acc);
        return true;
    }

    struct CollapsibleActionAnalysis {
        int param_idx = -1;
        bool has_other_effects = true;
        std::vector<TopLevelAtom> static_neg;
        std::vector<CollapsibleEffectInfo> effects;
        std::vector<int> pure_static_witness_params;
    };

    CollapsibleActionAnalysis analyze_collapsible_param(
        const ActionDecl& act,
        const Formula* nnf_pre,
        const std::unordered_map<std::string, int>& param_to_idx,
        const std::vector<std::vector<int>>& param_cands) const {
        CollapsibleActionAnalysis res;
        const std::size_t nparams = act.params.size();
        if (nparams == 0 || formula_has_num_compare(act.precondition.get())) {
            return res;
        }

        std::vector<bool> pre_bad(nparams, false);
        std::vector<bool> eff_bad(nparams, false);
        std::unordered_map<std::string, int> shadow_count;
        std::vector<TopLevelAtom> all_top_static_neg;
        std::vector<TopLevelAtom> all_top_static_pos;
        std::vector<TopLevelEq> all_top_eqs;
        std::vector<std::vector<int>> top_pos_param_cliques;
        bool bail = false;

        auto lookup_action_param = [&](const Term& t) -> int {
            if (!t.is_var) return -1;
            auto sit = shadow_count.find(t.name);
            if (sit != shadow_count.end() && sit->second > 0) return -1;
            auto pit = param_to_idx.find(t.name);
            return (pit != param_to_idx.end()) ? pit->second : -1;
        };

        auto mark_term_bad = [&](const Term& t, std::vector<bool>& bad_vec) {
            const int pidx = lookup_action_param(t);
            if (pidx >= 0) {
                bad_vec[static_cast<std::size_t>(pidx)] = true;
            }
        };

        auto scan_pre = [&](auto& self, const Formula* f, bool at_top_and) -> void {
            if (!f || bail) return;
            switch (f->kind) {
                case Formula::Kind::True:
                case Formula::Kind::False:
                    return;
                case Formula::Kind::NumCompare:
                    bail = true;
                    return;
                case Formula::Kind::And:
                    for (const auto& c : f->children) {
                        self(self, c.get(), at_top_and);
                    }
                    return;
                case Formula::Kind::Equals:
                    if (!at_top_and) {
                        mark_term_bad(f->eq_lhs, pre_bad);
                        mark_term_bad(f->eq_rhs, pre_bad);
                    } else if (v29_ground_) {
                        const int p1 = lookup_action_param(f->eq_lhs);
                        const int p2 = lookup_action_param(f->eq_rhs);
                        if (p1 >= 0 && p2 >= 0 && p1 != p2) {
                            top_pos_param_cliques.push_back({p1, p2});
                        }
                        TopLevelAtom::ArgRef l, r;
                        if (resolve_safe_action_arg(f->eq_lhs, param_to_idx, shadow_count, l) &&
                            resolve_safe_action_arg(f->eq_rhs, param_to_idx, shadow_count, r)) {
                            all_top_eqs.push_back(TopLevelEq{l, r});
                        }
                    }
                    return;
                case Formula::Kind::Atom: {
                    auto pit = pred_to_id_.find(f->atom.predicate);
                    if (pit == pred_to_id_.end()) {
                        bail = true;
                        return;
                    }
                    const int pid = pit->second;
                    const bool stat = is_static_[static_cast<std::size_t>(pid)];
                    if (!at_top_and || !stat) {
                        for (const auto& a : f->atom.args) mark_term_bad(a, pre_bad);
                    }
                    if (at_top_and && v29_ground_) {
                        std::vector<int> clq;
                        for (const auto& a : f->atom.args) {
                            const int pi = lookup_action_param(a);
                            if (pi >= 0) clq.push_back(pi);
                        }
                        if (clq.size() >= 2ULL) {
                            top_pos_param_cliques.push_back(std::move(clq));
                        }
                        if (stat) {
                            TopLevelAtom tla;
                            tla.pred_id = pid;
                            tla.args.reserve(f->atom.args.size());
                            bool ok = true;
                            for (const auto& a : f->atom.args) {
                                TopLevelAtom::ArgRef ar;
                                if (!resolve_safe_action_arg(a, param_to_idx, shadow_count, ar)) {
                                    ok = false;
                                    break;
                                }
                                tla.args.push_back(ar);
                            }
                            if (ok) {
                                all_top_static_pos.push_back(std::move(tla));
                            }
                        }
                    }
                    return;
                }
                case Formula::Kind::Not: {
                    if (f->children.size() == 1 && f->children[0]) {
                        const Formula* ch = f->children[0].get();
                        if (at_top_and && ch->kind == Formula::Kind::Equals) {
                            return;
                        }
                        if (at_top_and && ch->kind == Formula::Kind::Atom) {
                            auto pit = pred_to_id_.find(ch->atom.predicate);
                            if (pit == pred_to_id_.end()) {
                                bail = true;
                                return;
                            }
                            const int pid = pit->second;
                            if (is_static_[static_cast<std::size_t>(pid)]) {
                                TopLevelAtom tla;
                                tla.pred_id = pid;
                                tla.args.reserve(ch->atom.args.size());
                                bool ok = true;
                                for (const auto& a : ch->atom.args) {
                                    TopLevelAtom::ArgRef ar;
                                    if (!resolve_safe_action_arg(a, param_to_idx, shadow_count, ar)) {
                                        ok = false;
                                        break;
                                    }
                                    tla.args.push_back(ar);
                                }
                                if (ok) {
                                    all_top_static_neg.push_back(std::move(tla));
                                    return;
                                }
                            }
                        }
                    }
                    for (const auto& c : f->children) {
                        self(self, c.get(), false);
                    }
                    return;
                }
                case Formula::Kind::Or:
                case Formula::Kind::Imply:
                    for (const auto& c : f->children) {
                        self(self, c.get(), false);
                    }
                    return;
                case Formula::Kind::Forall:
                case Formula::Kind::Exists:
                    for (const auto& v : f->vars) ++shadow_count[v.name];
                    for (const auto& c : f->children) {
                        self(self, c.get(), false);
                    }
                    for (const auto& v : f->vars) --shadow_count[v.name];
                    return;
            }
        };
        scan_pre(scan_pre, nnf_pre, true);
        if (bail || (nparams < 2 && !v29_ground_)) return res;

        auto mark_all_formula_vars_eff_bad = [&](auto& self, const Formula* f) -> void {
            if (!f) return;
            switch (f->kind) {
                case Formula::Kind::Atom:
                    for (const auto& a : f->atom.args) mark_term_bad(a, eff_bad);
                    return;
                case Formula::Kind::Equals:
                    mark_term_bad(f->eq_lhs, eff_bad);
                    mark_term_bad(f->eq_rhs, eff_bad);
                    return;
                case Formula::Kind::Forall:
                case Formula::Kind::Exists:
                    for (const auto& v : f->vars) ++shadow_count[v.name];
                    for (const auto& c : f->children) self(self, c.get());
                    for (const auto& v : f->vars) --shadow_count[v.name];
                    return;
                case Formula::Kind::NumCompare:
                    bail = true;
                    return;
                default:
                    for (const auto& c : f->children) self(self, c.get());
                    return;
            }
        };

        auto mark_num_expr_vars_eff_bad = [&](auto& self, const NumExpr* ne) -> void {
            if (!ne) return;
            if (ne->kind == NumExpr::Kind::Fluent) {
                for (const auto& a : ne->fluent_args) mark_term_bad(a, eff_bad);
            }
            for (const auto& c : ne->children) self(self, c.get());
        };

        std::vector<TopLevelAtom> goal_only_add_atoms;
        bool has_any_non_goal_only_or_cond_or_del = false;
        bool has_useful_other_effects = false;

        auto scan_eff = [&](auto& self, const Effect* e, bool in_cond) -> void {
            if (!e || bail) return;
            switch (e->kind) {
                case Effect::Kind::Empty:
                    return;
                case Effect::Kind::And:
                    for (const auto& c : e->children) self(self, c.get(), in_cond);
                    return;
                case Effect::Kind::When:
                    has_useful_other_effects = true;
                    mark_all_formula_vars_eff_bad(mark_all_formula_vars_eff_bad, e->condition.get());
                    for (const auto& c : e->children) self(self, c.get(), true);
                    return;
                case Effect::Kind::Forall:
                    for (const auto& v : e->vars) ++shadow_count[v.name];
                    for (const auto& c : e->children) self(self, c.get(), true);
                    for (const auto& v : e->vars) --shadow_count[v.name];
                    return;
                case Effect::Kind::NumericOp:
                    if (e->num_op != "increase" || e->fluent_name != "total-cost" ||
                        !e->fluent_args.empty()) {
                        bail = true;
                        return;
                    }
                    for (const auto& a : e->fluent_args) mark_term_bad(a, eff_bad);
                    mark_num_expr_vars_eff_bad(mark_num_expr_vars_eff_bad, e->num_expr.get());
                    return;
                case Effect::Kind::NotAtom: {
                    has_any_non_goal_only_or_cond_or_del = true;
                    auto pit = pred_to_id_.find(e->atom.predicate);
                    if (in_cond || pit == pred_to_id_.end() || pred_pure_monotone_.empty() ||
                        !pred_pure_monotone_[static_cast<std::size_t>(pit->second)]) {
                        has_useful_other_effects = true;
                    }
                    for (const auto& a : e->atom.args) mark_term_bad(a, eff_bad);
                    return;
                }
                case Effect::Kind::Atom: {
                    auto pit = pred_to_id_.find(e->atom.predicate);
                    if (pit == pred_to_id_.end()) {
                        bail = true;
                        return;
                    }
                    const int pid = pit->second;
                    const bool is_goal_only =
                        v24_ground_opt_ &&
                        static_cast<std::size_t>(pid) < pred_goal_only_.size() &&
                        pred_goal_only_[static_cast<std::size_t>(pid)];
                    if (in_cond || !is_goal_only) {
                        has_any_non_goal_only_or_cond_or_del = true;
                        has_useful_other_effects = true;
                        for (const auto& a : e->atom.args) mark_term_bad(a, eff_bad);
                        return;
                    }
                    TopLevelAtom tla;
                    tla.pred_id = pid;
                    tla.args.reserve(e->atom.args.size());
                    for (const auto& a : e->atom.args) {
                        TopLevelAtom::ArgRef ar;
                        if (!resolve_safe_action_arg(a, param_to_idx, shadow_count, ar)) {
                            bail = true;
                            return;
                        }
                        tla.args.push_back(ar);
                    }
                    goal_only_add_atoms.push_back(std::move(tla));
                    return;
                }
            }
        };
        scan_eff(scan_eff, act.effect.get(), false);
        const bool do_v26_sink = use_v26_sink_prune();
        if (bail) return res;

        int best_goal_z = -1;
        std::size_t best_goal_dom_sz = 0;
        int best_witness_z = -1;
        std::size_t best_witness_dom_sz = 0;
        const bool can_goal_collapse =
            v24_ground_opt_ && nparams >= 2 &&
            ((!do_v26_sink && has_any_non_goal_only_or_cond_or_del) ||
             (do_v26_sink && !goal_only_add_atoms.empty()));
        const bool has_any_eff =
            has_any_non_goal_only_or_cond_or_del || has_useful_other_effects ||
            !goal_only_add_atoms.empty();

        for (std::size_t p = 0; p < nparams; ++p) {
            if (pre_bad[p] || eff_bad[p]) continue;
            const std::size_t dsz = param_cands[p].size();
            if (dsz == 0) continue;
            bool mentions_goal_add = false;
            for (const auto& ga : goal_only_add_atoms) {
                for (const auto& ar : ga.args) {
                    if (ar.is_param && ar.index == static_cast<int>(p)) {
                        mentions_goal_add = true;
                        break;
                    }
                }
                if (mentions_goal_add) break;
            }
            if (mentions_goal_add) {
                if (can_goal_collapse &&
                    (best_goal_z < 0 || dsz > best_goal_dom_sz)) {
                    best_goal_z = static_cast<int>(p);
                    best_goal_dom_sz = dsz;
                }
            } else if (v29_ground_ && has_any_eff) {
                // v29_ground: Pure static-witness parameter (never appears in any fluent
                // precondition, effect, CE, or cost). Emit at most 1 concrete witness per
                // assignment of the non-witness parameters.
                res.pure_static_witness_params.push_back(static_cast<int>(p));
                if (best_witness_z < 0 || dsz > best_witness_dom_sz) {
                    best_witness_z = static_cast<int>(p);
                    best_witness_dom_sz = dsz;
                }
            }
        }
        if (!res.pure_static_witness_params.empty()) {
            std::vector<std::uint8_t> is_wit(nparams, 0);
            for (int wp : res.pure_static_witness_params) {
                is_wit[static_cast<std::size_t>(wp)] = 1;
            }
            // Skip any candidate pure static-witness param p that is functionally determined
            // by non-witness params/constants in any top-level positive static atom (or equality):
            // across static_tuples_[pred_id], every assignment of the other args maps to <= 1
            // distinct value of p, so projecting p yields 0% op reduction while adding
            // collapsible_param overhead and altering op ordering.
            auto is_func_determined = [&](int p) -> bool {
                for (const auto& eq : all_top_eqs) {
                    const bool lhs_is_p = (eq.lhs.is_param && eq.lhs.index == p);
                    const bool rhs_is_p = (eq.rhs.is_param && eq.rhs.index == p);
                    if (lhs_is_p && !rhs_is_p) {
                        if (!eq.rhs.is_param || !is_wit[static_cast<std::size_t>(eq.rhs.index)]) {
                            return true;
                        }
                    } else if (rhs_is_p && !lhs_is_p) {
                        if (!eq.lhs.is_param || !is_wit[static_cast<std::size_t>(eq.lhs.index)]) {
                            return true;
                        }
                    }
                }
                for (const auto& sa : all_top_static_pos) {
                    if (sa.pred_id < 0 ||
                        static_cast<std::size_t>(sa.pred_id) >= static_tuples_.size()) {
                        continue;
                    }
                    bool mentions_p = false;
                    bool other_wit = false;
                    for (const auto& ar : sa.args) {
                        if (ar.is_param) {
                            if (ar.index == p) {
                                mentions_p = true;
                            } else if (is_wit[static_cast<std::size_t>(ar.index)]) {
                                other_wit = true;
                                break;
                            }
                        }
                    }
                    if (!mentions_p || other_wit) continue;

                    const auto& tuples = static_tuples_[static_cast<std::size_t>(sa.pred_id)];
                    if (tuples.size() <= 1ULL) return true;

                    std::vector<int> param_to_slot(nparams, -1);
                    int n_keys = 0;
                    for (const auto& ar : sa.args) {
                        if (ar.is_param && ar.index != p &&
                            param_to_slot[static_cast<std::size_t>(ar.index)] < 0) {
                            param_to_slot[static_cast<std::size_t>(ar.index)] = n_keys++;
                        }
                    }
                    bool functional = true;
                    if (n_keys == 0) {
                        int single_val = -1;
                        for (std::size_t ti = 0; ti < tuples.size(); ++ti) {
                            if ((ti & 4095ULL) == 0ULL) guard_.check_periodic();
                            const auto& tup = tuples[ti];
                            if (tup.size() != sa.args.size()) continue;
                            int p_val = -1;
                            bool match = true;
                            for (std::size_t pos = 0; pos < sa.args.size(); ++pos) {
                                const auto& ar = sa.args[pos];
                                const int tv = tup[pos];
                                if (!ar.is_param) {
                                    if (tv != ar.index) {
                                        match = false;
                                        break;
                                    }
                                } else {
                                    if (p_val < 0) p_val = tv;
                                    else if (p_val != tv) {
                                        match = false;
                                        break;
                                    }
                                }
                            }
                            if (!match || p_val < 0) continue;
                            if (single_val < 0) {
                                single_val = p_val;
                            } else if (single_val != p_val) {
                                functional = false;
                                break;
                            }
                        }
                    } else {
                        std::unordered_map<std::vector<int>, int, VectorIntHash> seen_val;
                        seen_val.reserve(std::min<std::size_t>(tuples.size(), 4096ULL));
                        std::vector<int> key(static_cast<std::size_t>(n_keys), -1);
                        for (std::size_t ti = 0; ti < tuples.size(); ++ti) {
                            if ((ti & 4095ULL) == 0ULL) guard_.check_periodic();
                            const auto& tup = tuples[ti];
                            if (tup.size() != sa.args.size()) continue;
                            std::fill(key.begin(), key.end(), -1);
                            int p_val = -1;
                            bool match = true;
                            for (std::size_t pos = 0; pos < sa.args.size(); ++pos) {
                                const auto& ar = sa.args[pos];
                                const int tv = tup[pos];
                                if (!ar.is_param) {
                                    if (tv != ar.index) {
                                        match = false;
                                        break;
                                    }
                                } else if (ar.index == p) {
                                    if (p_val < 0) p_val = tv;
                                    else if (p_val != tv) {
                                        match = false;
                                        break;
                                    }
                                } else {
                                    const int slot =
                                        param_to_slot[static_cast<std::size_t>(ar.index)];
                                    if (key[static_cast<std::size_t>(slot)] < 0) {
                                        key[static_cast<std::size_t>(slot)] = tv;
                                    } else if (key[static_cast<std::size_t>(slot)] != tv) {
                                        match = false;
                                        break;
                                    }
                                }
                            }
                            if (!match || p_val < 0) continue;
                            auto [it, ins] = seen_val.emplace(key, p_val);
                            if (!ins && it->second != p_val) {
                                functional = false;
                                break;
                            }
                        }
                    }
                    if (functional) return true;
                }
                return false;
            };

            bool changed = true;
            while (changed) {
                changed = false;
                for (std::size_t pi = 0; pi < nparams; ++pi) {
                    if (!is_wit[pi]) continue;
                    if (is_func_determined(static_cast<int>(pi))) {
                        is_wit[pi] = 0;
                        changed = true;
                    }
                }
            }
            std::vector<int> kept_wit;
            kept_wit.reserve(res.pure_static_witness_params.size());
            best_witness_z = -1;
            best_witness_dom_sz = 0;
            for (int wp : res.pure_static_witness_params) {
                if (is_wit[static_cast<std::size_t>(wp)]) {
                    kept_wit.push_back(wp);
                    const std::size_t dsz = param_cands[static_cast<std::size_t>(wp)].size();
                    if (best_witness_z < 0 || dsz > best_witness_dom_sz) {
                        best_witness_z = wp;
                        best_witness_dom_sz = dsz;
                    }
                }
            }
            res.pure_static_witness_params = std::move(kept_wit);

            if (!res.pure_static_witness_params.empty()) {
                bool reject_witness = (res.pure_static_witness_params.size() >= nparams);
                if (!reject_witness) {
                    // Verify that the witness set W does NOT act as a join separator disconnecting
                    // the remaining (fluent/non-witness) parameters X in the positive primal graph.
                    // Deferring a join separator forces Cartesian enumeration of disconnected X
                    // components and interferes with treewidth separator splitting.
                    std::vector<int> par_full(nparams);
                    std::vector<int> par_no_w(nparams);
                    for (std::size_t i = 0; i < nparams; ++i) {
                        par_full[i] = static_cast<int>(i);
                        par_no_w[i] = static_cast<int>(i);
                    }
                    auto dsu_find = [](std::vector<int>& par, int x) -> int {
                        while (par[static_cast<std::size_t>(x)] != x) {
                            par[static_cast<std::size_t>(x)] =
                                par[static_cast<std::size_t>(par[static_cast<std::size_t>(x)])];
                            x = par[static_cast<std::size_t>(x)];
                        }
                        return x;
                    };
                    auto dsu_unite = [&](std::vector<int>& par, int a, int b) {
                        a = dsu_find(par, a);
                        b = dsu_find(par, b);
                        if (a != b) par[static_cast<std::size_t>(a)] = b;
                    };
                    for (const auto& clq : top_pos_param_cliques) {
                        for (std::size_t i = 1; i < clq.size(); ++i) {
                            dsu_unite(par_full, clq[0], clq[i]);
                        }
                        bool has_w = false;
                        for (int pi : clq) {
                            if (is_wit[static_cast<std::size_t>(pi)]) {
                                has_w = true;
                                break;
                            }
                        }
                        if (!has_w) {
                            for (std::size_t i = 1; i < clq.size(); ++i) {
                                dsu_unite(par_no_w, clq[0], clq[i]);
                            }
                        }
                    }
                    for (std::size_t i = 0; i < nparams && !reject_witness; ++i) {
                        if (is_wit[i]) continue;
                        for (std::size_t j = i + 1; j < nparams; ++j) {
                            if (is_wit[j]) continue;
                            if (dsu_find(par_full, static_cast<int>(i)) ==
                                    dsu_find(par_full, static_cast<int>(j)) &&
                                dsu_find(par_no_w, static_cast<int>(i)) !=
                                    dsu_find(par_no_w, static_cast<int>(j))) {
                                reject_witness = true;
                                break;
                            }
                        }
                    }
                }
                if (reject_witness) {
                    res.pure_static_witness_params.clear();
                    best_witness_z = -1;
                }
            }
        }
        const int best_z = (best_goal_z >= 0) ? best_goal_z : best_witness_z;
        if (best_z < 0) return res;

        res.param_idx = best_z;
        if (best_goal_z >= 0) {
            res.has_other_effects =
                do_v26_sink ? has_useful_other_effects : has_any_non_goal_only_or_cond_or_del;
        } else {
            res.has_other_effects = true;
        }
        for (const auto& sn : all_top_static_neg) {
            bool mentions_z = false;
            for (const auto& ar : sn.args) {
                if (ar.is_param && ar.index == best_z) {
                    mentions_z = true;
                    break;
                }
            }
            if (mentions_z) res.static_neg.push_back(sn);
        }

        for (const auto& ga : goal_only_add_atoms) {
            bool mentions_z = false;
            for (const auto& ar : ga.args) {
                if (ar.is_param && ar.index == best_z) {
                    mentions_z = true;
                    break;
                }
            }
            if (!mentions_z) {
                res.has_other_effects = true;
                continue;
            }
            CollapsibleEffectInfo cei;
            cei.pred_id = ga.pred_id;
            std::vector<int> param_to_slot(nparams, -1);
            for (const auto& ar : ga.args) {
                if (ar.is_param && ar.index != best_z &&
                    param_to_slot[static_cast<std::size_t>(ar.index)] < 0) {
                    param_to_slot[static_cast<std::size_t>(ar.index)] =
                        static_cast<int>(cei.key_params.size());
                    cei.key_params.push_back(ar.index);
                }
            }
            const auto& gtuples = goal_pos_tuples_[static_cast<std::size_t>(ga.pred_id)];
            std::vector<int> key(cei.key_params.size(), -1);
            for (const auto& gt : gtuples) {
                if (gt.size() != ga.args.size()) continue;
                std::fill(key.begin(), key.end(), -1);
                int z_val = -1;
                bool match = true;
                for (std::size_t pos = 0; pos < ga.args.size(); ++pos) {
                    const auto& ar = ga.args[pos];
                    const int gv = gt[pos];
                    if (!ar.is_param) {
                        if (gv != ar.index) {
                            match = false;
                            break;
                        }
                    } else if (ar.index == best_z) {
                        if (z_val < 0) z_val = gv;
                        else if (z_val != gv) {
                            match = false;
                            break;
                        }
                    } else {
                        const int slot = param_to_slot[static_cast<std::size_t>(ar.index)];
                        if (key[static_cast<std::size_t>(slot)] < 0) {
                            key[static_cast<std::size_t>(slot)] = gv;
                        } else if (key[static_cast<std::size_t>(slot)] != gv) {
                            match = false;
                            break;
                        }
                    }
                }
                if (match && z_val >= 0) {
                    cei.goal_map[key].push_back(z_val);
                }
            }
            for (auto& [k, vals] : cei.goal_map) {
                if (vals.size() > 1) {
                    std::sort(vals.begin(), vals.end());
                    vals.erase(std::unique(vals.begin(), vals.end()), vals.end());
                }
            }
            res.effects.push_back(std::move(cei));
        }

        return res;
    }

    void prepare_actions() {
        constexpr std::size_t MAX_DNF_PER_ACTION = 16;
        constexpr std::size_t MAX_OR_ARITY = 8;

        pred_to_action_triggers_.resize(id_to_pred_.size());
        action_infos_.clear();
        action_infos_.reserve(domain_.actions.size());
        compiled_actions_.assign(domain_.actions.size(), CompiledSimpleAction{});
        action_has_pure_witness_.assign(domain_.actions.size(), 0);
        action_non_witness_params_.assign(domain_.actions.size(), {});

        struct ActionDNFBuilder {
            std::vector<const Formula*> pending;
            std::vector<TopLevelAtom> static_atoms;
            std::vector<TopLevelAtom> fluent_atoms;
            std::vector<TopLevelEq> eqs;
            std::vector<TopLevelNeq> neqs;
        };

        for (std::size_t aidx = 0; aidx < domain_.actions.size(); ++aidx) {
            const auto& act = domain_.actions[aidx];
            std::unordered_map<std::string, int> param_to_idx;
            std::vector<std::vector<int>> param_cands(act.params.size());
            for (std::size_t p = 0; p < act.params.size(); ++p) {
                param_to_idx[act.params[p].name] = static_cast<int>(p);
                param_cands[p] = get_objects_for_typespec(act.params[p].type);
            }

            // Try compiling into fast zero-allocation integer template (indexed by original aidx)
            CompiledSimpleAction ca;
            if (try_compile_simple_pre(act.precondition.get(), false, param_to_idx, ca) &&
                try_compile_simple_eff(act.effect.get(), param_to_idx, ca)) {
                ca.compiled = true;
                compiled_actions_[aidx] = std::move(ca);
            }

            // Pre-grounding DNF splitting for small top-level Or preconditions whose branches
            // carry static/fluent/equality constraints (e.g., folding rotate-second-pass,
            // recharging-robots move). Each branch shares source_idx = aidx so instantiate_ground_op
            // compiles the exact original precondition and deduplicates via seen_ground_ops_.
            auto nnf_pre = nnf_transform(act.precondition.get(), false);
            ActionDNFBuilder init_b;
            if (nnf_pre) init_b.pending.push_back(nnf_pre.get());

            // v24_ground_opt: Sound Effect-Guard Lifting & Collapsible Parameter Analysis.
            std::vector<std::shared_ptr<const Formula>> kept_guard_nnfs;
            CollapsibleActionAnalysis collapsible;
            if (v24_ground_opt_ || v29_ground_) {
                if (v24_ground_opt_ && act.effect &&
                    !formula_has_num_compare(act.precondition.get()) &&
                    !effect_has_numeric_or_num_compare(act.effect.get())) {
                    // 1. Unwrap any single top-level (when C ...) chain into DNF pending list.
                    const Effect* cur_eff = act.effect.get();
                    while (cur_eff) {
                        if (cur_eff->kind == Effect::Kind::And) {
                            const Effect* only_child = nullptr;
                            int non_empty = 0;
                            for (const auto& c : cur_eff->children) {
                                if (c && c->kind != Effect::Kind::Empty) {
                                    only_child = c.get();
                                    ++non_empty;
                                }
                            }
                            if (non_empty == 1) {
                                cur_eff = only_child;
                                continue;
                            }
                            break;
                        }
                        if (cur_eff->kind == Effect::Kind::When) {
                            auto g_nnf = nnf_transform(cur_eff->condition.get(), false);
                            if (g_nnf && formula_dnf_terms_valid(g_nnf.get(), param_to_idx)) {
                                init_b.pending.push_back(g_nnf.get());
                                kept_guard_nnfs.push_back(std::move(g_nnf));
                            }
                            const Effect* only_child = nullptr;
                            int non_empty = 0;
                            for (const auto& c : cur_eff->children) {
                                if (c && c->kind != Effect::Kind::Empty) {
                                    only_child = c.get();
                                    ++non_empty;
                                }
                            }
                            if (non_empty == 1) {
                                cur_eff = only_child;
                                continue;
                            }
                            break;
                        }
                        break;
                    }
                    // 2. Intersect top-level action-param guards across all conditional branches.
                    LiftedEffectGuard common_guard;
                    if (extract_common_effect_guard(act.effect.get(), param_to_idx, common_guard)) {
                        init_b.static_atoms.insert(init_b.static_atoms.end(),
                                                   common_guard.static_atoms.begin(),
                                                   common_guard.static_atoms.end());
                        init_b.fluent_atoms.insert(init_b.fluent_atoms.end(),
                                                   common_guard.fluent_atoms.begin(),
                                                   common_guard.fluent_atoms.end());
                        init_b.eqs.insert(init_b.eqs.end(),
                                          common_guard.eqs.begin(),
                                          common_guard.eqs.end());
                        init_b.neqs.insert(init_b.neqs.end(),
                                           common_guard.neqs.begin(),
                                           common_guard.neqs.end());
                    }
                }

                collapsible = analyze_collapsible_param(act, nnf_pre.get(), param_to_idx, param_cands);
                if (v29_ground_ && !collapsible.pure_static_witness_params.empty()) {
                    action_has_pure_witness_[aidx] = 1;
                    auto& keep = action_non_witness_params_[aidx];
                    keep.reserve(act.params.size());
                    for (std::size_t pi = 0; pi < act.params.size(); ++pi) {
                        if (std::find(collapsible.pure_static_witness_params.begin(),
                                      collapsible.pure_static_witness_params.end(),
                                      static_cast<int>(pi)) ==
                            collapsible.pure_static_witness_params.end()) {
                            keep.push_back(static_cast<int>(pi));
                        }
                    }
                }
            }

            std::vector<ActionDNFBuilder> work;
            work.push_back(std::move(init_b));
            std::vector<ActionDNFBuilder> done;

            while (!work.empty()) {
                ActionDNFBuilder b = std::move(work.back());
                work.pop_back();
                if (b.pending.empty()) {
                    done.push_back(std::move(b));
                    continue;
                }
                const Formula* f = b.pending.back();
                b.pending.pop_back();
                if (!f || f->kind == Formula::Kind::True) {
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::False) {
                    continue; // Unsatisfiable branch
                }
                if (f->kind == Formula::Kind::And) {
                    for (auto it = f->children.rbegin(); it != f->children.rend(); ++it) {
                        b.pending.push_back(it->get());
                    }
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::Or) {
                    if (f->children.empty()) continue;
                    bool all_constrained = (f->children.size() <= MAX_OR_ARITY);
                    if (all_constrained) {
                        for (const auto& ch : f->children) {
                            if (!formula_branch_has_positive_constraint(ch.get())) {
                                all_constrained = false;
                                break;
                            }
                        }
                    }
                    if (all_constrained &&
                        done.size() + work.size() + f->children.size() <= MAX_DNF_PER_ACTION) {
                        for (auto it = f->children.rbegin(); it != f->children.rend(); ++it) {
                            ActionDNFBuilder b2 = b;
                            b2.pending.push_back(it->get());
                            work.push_back(std::move(b2));
                        }
                        continue;
                    }
                    // Keep unsplit (compile_formula handles it at instantiation time)
                    work.push_back(std::move(b));
                    continue;
                }
                collect_top_level_constraints(
                    f,
                    param_to_idx,
                    pred_to_id_,
                    obj_to_id_,
                    is_static_,
                    b.static_atoms,
                    b.fluent_atoms,
                    b.eqs,
                    b.neqs);
                work.push_back(std::move(b));
            }

            for (auto& db : done) {
                if (v24_ground_opt_) {
                    auto dedup_vec = [](auto& v) {
                        if (v.size() > 1) {
                            std::sort(v.begin(), v.end());
                            v.erase(std::unique(v.begin(), v.end()), v.end());
                        }
                    };
                    dedup_vec(db.static_atoms);
                    dedup_vec(db.fluent_atoms);
                    dedup_vec(db.eqs);
                    dedup_vec(db.neqs);
                }
                const int ridx = static_cast<int>(action_infos_.size());
                GroundingRuleInfo info;
                info.is_derived = false;
                info.source_idx = static_cast<int>(aidx);
                info.rule_idx = ridx;
                info.param_candidates = param_cands;
                info.static_atoms = std::move(db.static_atoms);
                info.fluent_atoms = std::move(db.fluent_atoms);
                info.eqs = std::move(db.eqs);
                info.neqs = std::move(db.neqs);
                if (collapsible.param_idx >= 0) {
                    info.collapsible_param = collapsible.param_idx;
                    info.collapsible_has_other_effects = collapsible.has_other_effects;
                    info.collapsible_static_neg = collapsible.static_neg;
                    info.collapsible_effects = collapsible.effects;
                }
                if (v21_fixes_ && !tighten_param_candidates_from_static(info)) {
                    continue;
                }
                build_var_incidence(info);

                for (std::size_t fidx = 0; fidx < info.fluent_atoms.size(); ++fidx) {
                    int pid = info.fluent_atoms[fidx].pred_id;
                    pred_to_action_triggers_[static_cast<std::size_t>(pid)].emplace_back(
                        ridx, static_cast<int>(fidx));
                }
                action_infos_.push_back(std::move(info));
            }
        }
    }

    void prepare_derived_rules() {
        pred_to_derived_triggers_.resize(id_to_pred_.size());
        if (domain_.derived_predicates.empty()) return;

        struct DerivedBuilder {
            std::vector<TypeSpec> param_types;
            std::vector<ScopedFormula> pending;
            std::vector<TopLevelAtom> static_atoms;
            std::vector<TopLevelAtom> fluent_atoms;
            std::vector<TopLevelEq> eqs;
            std::vector<TopLevelNeq> neqs;
            std::vector<ScopedFormula> runtime_conjuncts;
        };

        for (const auto& dd : domain_.derived_predicates) {
            int head_pid = lookup_pred_id_checked(pred_to_id_, dd.head.name);
            int stratum = pred_stratum_[static_cast<std::size_t>(head_pid)];
            int head_arity = static_cast<int>(dd.head.params.size());

            DerivedBuilder init_b;
            init_b.param_types.reserve(dd.head.params.size());
            std::unordered_map<std::string, int> init_vmap;
            for (int i = 0; i < head_arity; ++i) {
                init_b.param_types.push_back(dd.head.params[static_cast<std::size_t>(i)].type);
                init_vmap[dd.head.params[static_cast<std::size_t>(i)].name] = i;
            }
            init_b.pending.push_back(ScopedFormula{nnf_transform(dd.body.get(), false), std::move(init_vmap)});

            std::vector<DerivedBuilder> work;
            work.push_back(std::move(init_b));
            std::vector<DerivedBuilder> done;

            while (!work.empty()) {
                DerivedBuilder b = std::move(work.back());
                work.pop_back();

                if (b.pending.empty()) {
                    done.push_back(std::move(b));
                    continue;
                }

                ScopedFormula sf = std::move(b.pending.back());
                b.pending.pop_back();
                const Formula* f = sf.formula.get();
                if (!f || f->kind == Formula::Kind::True) {
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::False) {
                    continue;
                }
                if (f->kind == Formula::Kind::And) {
                    // Push in reverse so children are processed in original order
                    for (auto it = f->children.rbegin(); it != f->children.rend(); ++it) {
                        b.pending.push_back(ScopedFormula{*it, sf.var_map});
                    }
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::Exists) {
                    auto vmap2 = sf.var_map;
                    for (const auto& v : f->vars) {
                        int pidx = static_cast<int>(b.param_types.size());
                        b.param_types.push_back(v.type);
                        vmap2[v.name] = pidx;
                    }
                    if (!f->children.empty()) {
                        b.pending.push_back(ScopedFormula{f->children[0], std::move(vmap2)});
                    }
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::Or) {
                    if (f->children.empty()) {
                        continue;
                    }
                    if (done.size() + work.size() + f->children.size() <= MAX_CLAUSES_PER_DERIVED) {
                        for (auto it = f->children.rbegin(); it != f->children.rend(); ++it) {
                            DerivedBuilder b2 = b;
                            b2.pending.push_back(ScopedFormula{*it, sf.var_map});
                            work.push_back(std::move(b2));
                        }
                        continue;
                    }
                    b.runtime_conjuncts.push_back(std::move(sf));
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::Atom) {
                    int pid = lookup_pred_id_checked(pred_to_id_, f->atom.predicate);
                    TopLevelAtom tla;
                    tla.pred_id = pid;
                    tla.args.reserve(f->atom.args.size());
                    for (const auto& a : f->atom.args) {
                        tla.args.push_back(resolve_arg_ref(a, sf.var_map, obj_to_id_));
                    }
                    if (is_static_[static_cast<std::size_t>(pid)]) {
                        b.static_atoms.push_back(std::move(tla));
                    } else {
                        b.fluent_atoms.push_back(std::move(tla));
                    }
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::Equals) {
                    b.eqs.push_back(TopLevelEq{
                        resolve_arg_ref(f->eq_lhs, sf.var_map, obj_to_id_),
                        resolve_arg_ref(f->eq_rhs, sf.var_map, obj_to_id_)});
                    work.push_back(std::move(b));
                    continue;
                }
                if (f->kind == Formula::Kind::Not &&
                    f->children.size() == 1 &&
                    f->children[0]->kind == Formula::Kind::Equals) {
                    const auto& eq = f->children[0];
                    b.neqs.push_back(TopLevelNeq{
                        resolve_arg_ref(eq->eq_lhs, sf.var_map, obj_to_id_),
                        resolve_arg_ref(eq->eq_rhs, sf.var_map, obj_to_id_)});
                    work.push_back(std::move(b));
                    continue;
                }

                b.runtime_conjuncts.push_back(std::move(sf));
                work.push_back(std::move(b));
            }

            for (auto& db : done) {
                int ridx = static_cast<int>(derived_rules_.size());
                GroundingRuleInfo info;
                info.is_derived = true;
                info.source_idx = head_pid;
                info.rule_idx = ridx;
                info.stratum_id = stratum;
                info.head_arity = head_arity;
                info.param_candidates.resize(db.param_types.size());
                for (std::size_t p = 0; p < db.param_types.size(); ++p) {
                    info.param_candidates[p] = get_objects_for_typespec(db.param_types[p]);
                }
                info.static_atoms = std::move(db.static_atoms);
                info.fluent_atoms = std::move(db.fluent_atoms);
                info.eqs = std::move(db.eqs);
                info.neqs = std::move(db.neqs);
                info.runtime_conjuncts = std::move(db.runtime_conjuncts);
                if (v21_fixes_ && !tighten_param_candidates_from_static(info)) {
                    continue;
                }
                build_var_incidence(info);

                for (std::size_t fidx = 0; fidx < info.fluent_atoms.size(); ++fidx) {
                    int pid = info.fluent_atoms[fidx].pred_id;
                    pred_to_derived_triggers_[static_cast<std::size_t>(pid)].emplace_back(
                        ridx, static_cast<int>(fidx));
                }
                derived_rules_.push_back(std::move(info));
            }
        }
    }

    int resolve_term(const Term& t, const std::unordered_map<std::string, int>& env) const {
        if (t.is_var) {
            auto it = env.find(t.name);
            if (it == env.end()) {
                throw ParseError("unbound variable: " + t.name);
            }
            return it->second;
        }
        auto it = obj_to_id_.find(t.name);
        if (it == obj_to_id_.end()) {
            throw ParseError("undeclared object/constant: " + t.name);
        }
        return it->second;
    }

    int make_cond_node(CondNode node) {
        int idx = static_cast<int>(task_.cond_nodes.size());
        task_.cond_nodes.push_back(std::move(node));
        return idx;
    }

    int make_atom_node(int fid, bool negated) {
        if (!negated) {
            int& cached = atom_node_cache_[static_cast<std::size_t>(fid)];
            if (cached < 0) {
                CondNode cn;
                cn.kind = CondNode::Kind::Atom;
                cn.fact_id = fid;
                cached = make_cond_node(std::move(cn));
            }
            return cached;
        } else {
            int& cached_not = not_atom_node_cache_[static_cast<std::size_t>(fid)];
            if (cached_not < 0) {
                int atom_idx = make_atom_node(fid, false);
                CondNode cn;
                cn.kind = CondNode::Kind::Not;
                cn.children.push_back(atom_idx);
                cached_not = make_cond_node(std::move(cn));
            }
            return cached_not;
        }
    }

    int conjoin_nodes(int a, int b) {
        if (a == NODE_TRUE) return b;
        if (b == NODE_TRUE) return a;
        if (a == NODE_FALSE || b == NODE_FALSE) return NODE_FALSE;
        std::vector<int> parts;
        auto push_part = [&](int idx) {
            const auto& sn = task_.cond_nodes[static_cast<std::size_t>(idx)];
            if (sn.kind == CondNode::Kind::And) {
                parts.insert(parts.end(), sn.children.begin(), sn.children.end());
            } else {
                parts.push_back(idx);
            }
        };
        push_part(a);
        push_part(b);
        CondNode cn;
        cn.kind = CondNode::Kind::And;
        cn.children = std::move(parts);
        return make_cond_node(std::move(cn));
    }

    int disjoin_nodes(int a, int b) {
        if (a == NODE_TRUE || b == NODE_TRUE) return NODE_TRUE;
        if (a == NODE_FALSE) return b;
        if (b == NODE_FALSE) return a;
        std::vector<int> parts;
        auto push_part = [&](int idx) {
            const auto& sn = task_.cond_nodes[static_cast<std::size_t>(idx)];
            if (sn.kind == CondNode::Kind::Or) {
                parts.insert(parts.end(), sn.children.begin(), sn.children.end());
            } else {
                parts.push_back(idx);
            }
        };
        push_part(a);
        push_part(b);
        CondNode cn;
        cn.kind = CondNode::Kind::Or;
        cn.children = std::move(parts);
        return make_cond_node(std::move(cn));
    }

    bool try_restrict_forall_var_from_guard(const Formula* g,
                                            const std::string& vname,
                                            const std::unordered_map<std::string, int>& env,
                                            const std::vector<int>& type_dom,
                                            std::vector<int>& out_dom) const {
        if (!g) return false;
        switch (g->kind) {
            case Formula::Kind::False:
                out_dom.clear();
                return true;
            case Formula::Kind::Equals: {
                int target = -1;
                auto resolve_other = [&](const Term& t) -> int {
                    if (t.is_var) {
                        if (t.name == vname) return -2;
                        auto it = env.find(t.name);
                        return (it != env.end()) ? it->second : -1;
                    }
                    auto it = obj_to_id_.find(t.name);
                    return (it != obj_to_id_.end()) ? it->second : -1;
                };
                if (g->eq_lhs.is_var && g->eq_lhs.name == vname) {
                    target = resolve_other(g->eq_rhs);
                } else if (g->eq_rhs.is_var && g->eq_rhs.name == vname) {
                    target = resolve_other(g->eq_lhs);
                } else {
                    return false;
                }
                if (target < 0) return false;
                out_dom.clear();
                if (std::binary_search(type_dom.begin(), type_dom.end(), target)) {
                    out_dom.push_back(target);
                }
                return true;
            }
            case Formula::Kind::Atom: {
                auto pit = pred_to_id_.find(g->atom.predicate);
                if (pit == pred_to_id_.end()) return false;
                const int pid = pit->second;
                const std::size_t upid = static_cast<std::size_t>(pid);
                const int arity = static_cast<int>(g->atom.args.size());
                int v_first_pos = -1;
                int v_count = 0;
                std::vector<int> expected(static_cast<std::size_t>(arity), -1);
                for (int pos = 0; pos < arity; ++pos) {
                    const auto& t = g->atom.args[static_cast<std::size_t>(pos)];
                    if (t.is_var && t.name == vname) {
                        if (v_first_pos < 0) v_first_pos = pos;
                        ++v_count;
                    } else {
                        int val = -1;
                        if (t.is_var) {
                            auto it = env.find(t.name);
                            if (it == env.end()) return false;
                            val = it->second;
                        } else {
                            auto it = obj_to_id_.find(t.name);
                            if (it == obj_to_id_.end()) return false;
                            val = it->second;
                        }
                        expected[static_cast<std::size_t>(pos)] = val;
                    }
                }
                if (v_count == 0) return false;

                const std::vector<std::vector<int>>* tuples_ptr = nullptr;
                const std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash>* idx_ptr = nullptr;
                if (is_static_[upid]) {
                    tuples_ptr = &static_tuples_[upid];
                    idx_ptr = &static_arg_index_;
                } else if (v28_split_ground_ && !is_derived_[upid]) {
                    bool is_ps = false;
                    if (has_partial_static_[upid]) {
                        for (int pos = 0; pos < arity; ++pos) {
                            if (expected[static_cast<std::size_t>(pos)] >= 0) {
                                if (!test_mod_bit(pid, pos, expected[static_cast<std::size_t>(pos)])) {
                                    is_ps = true;
                                    break;
                                }
                            } else {
                                bool all_excl = true;
                                for (int oid : type_dom) {
                                    if (test_mod_bit(pid, pos, oid)) { all_excl = false; break; }
                                }
                                if (all_excl) { is_ps = true; break; }
                            }
                        }
                    }
                    if (is_ps) {
                        tuples_ptr = &partial_static_tuples_[upid];
                        idx_ptr = &partial_static_arg_index_;
                    } else if (has_partial_add_bound_[upid]) {
                        bool is_fp = false;
                        for (int pos = 0; pos < arity; ++pos) {
                            if (expected[static_cast<std::size_t>(pos)] >= 0) {
                                if (!test_var_add_bit(pid, pos, expected[static_cast<std::size_t>(pos)])) {
                                    is_fp = true;
                                    break;
                                }
                            } else {
                                bool all_excl = true;
                                for (int oid : type_dom) {
                                    if (test_var_add_bit(pid, pos, oid)) { all_excl = false; break; }
                                }
                                if (all_excl) { is_fp = true; break; }
                            }
                        }
                        if (is_fp) {
                            tuples_ptr = &fixed_pos_tuples_[upid];
                            idx_ptr = &fixed_pos_arg_index_;
                        }
                    }
                }
                if (tuples_ptr == nullptr) return false;

                std::size_t best_bsz = tuples_ptr->size();
                const std::vector<int>* best_bucket = nullptr;
                for (int pos = 0; pos < arity; ++pos) {
                    const int val = expected[static_cast<std::size_t>(pos)];
                    if (val < 0) continue;
                    auto iit = idx_ptr->find(PredArgKey{pid, pos, val});
                    if (iit == idx_ptr->end() || iit->second.empty()) {
                        out_dom.clear();
                        return true;
                    }
                    if (best_bucket == nullptr || iit->second.size() < best_bsz) {
                        best_bucket = &iit->second;
                        best_bsz = iit->second.size();
                    }
                }
                out_dom.clear();
                const auto& tuples = *tuples_ptr;
                auto check_tup = [&](const std::vector<int>& tup) {
                    const int vval = tup[static_cast<std::size_t>(v_first_pos)];
                    for (int pos = 0; pos < arity; ++pos) {
                        if (expected[static_cast<std::size_t>(pos)] >= 0) {
                            if (tup[static_cast<std::size_t>(pos)] != expected[static_cast<std::size_t>(pos)]) {
                                return;
                            }
                        } else {
                            if (tup[static_cast<std::size_t>(pos)] != vval) return;
                        }
                    }
                    if (std::binary_search(type_dom.begin(), type_dom.end(), vval)) {
                        out_dom.push_back(vval);
                    }
                };
                if (best_bucket != nullptr) {
                    for (int tidx : *best_bucket) check_tup(tuples[static_cast<std::size_t>(tidx)]);
                } else {
                    for (const auto& tup : tuples) check_tup(tup);
                }
                std::sort(out_dom.begin(), out_dom.end());
                out_dom.erase(std::unique(out_dom.begin(), out_dom.end()), out_dom.end());
                return true;
            }
            case Formula::Kind::And: {
                bool any = false;
                std::vector<int> acc;
                std::vector<int> sub;
                for (const auto& c : g->children) {
                    if (try_restrict_forall_var_from_guard(c.get(), vname, env, type_dom, sub)) {
                        if (!any) {
                            acc = std::move(sub);
                            any = true;
                        } else {
                            std::vector<int> inter;
                            std::set_intersection(acc.begin(), acc.end(),
                                                  sub.begin(), sub.end(),
                                                  std::back_inserter(inter));
                            acc.swap(inter);
                        }
                        if (acc.empty()) break;
                    }
                }
                if (!any) return false;
                out_dom = std::move(acc);
                return true;
            }
            case Formula::Kind::Or: {
                if (g->children.empty()) {
                    out_dom.clear();
                    return true;
                }
                std::vector<int> acc;
                std::vector<int> sub;
                for (const auto& c : g->children) {
                    if (!try_restrict_forall_var_from_guard(c.get(), vname, env, type_dom, sub)) {
                        return false;
                    }
                    acc.insert(acc.end(), sub.begin(), sub.end());
                }
                std::sort(acc.begin(), acc.end());
                acc.erase(std::unique(acc.begin(), acc.end()), acc.end());
                out_dom = std::move(acc);
                return true;
            }
            default:
                return false;
        }
    }

    void extract_static_guard_constraints(
        const Formula* g,
        bool need_neg,
        const std::unordered_map<std::string, int>& qvar_to_idx,
        const std::unordered_map<std::string, int>& env,
        const std::vector<std::vector<int>>& qvar_doms,
        QGuardConstraints& out) const {
        if (out.trivially_false) return;
        if (!g) {
            if (need_neg) out.trivially_false = true;
            return;
        }
        auto resolve_qarg = [&](const Term& t, QGuardArg& arg) -> bool {
            if (t.is_var) {
                auto qit = qvar_to_idx.find(t.name);
                if (qit != qvar_to_idx.end()) {
                    arg = QGuardArg{true, qit->second};
                    return true;
                }
                auto eit = env.find(t.name);
                if (eit != env.end()) {
                    arg = QGuardArg{false, eit->second};
                    return true;
                }
                return false;
            }
            auto oit = obj_to_id_.find(t.name);
            if (oit == obj_to_id_.end()) return false;
            arg = QGuardArg{false, oit->second};
            return true;
        };

        switch (g->kind) {
            case Formula::Kind::True:
                if (need_neg) out.trivially_false = true;
                return;
            case Formula::Kind::False:
                if (!need_neg) out.trivially_false = true;
                return;
            case Formula::Kind::Not:
                if (!g->children.empty()) {
                    extract_static_guard_constraints(g->children[0].get(), !need_neg, qvar_to_idx, env, qvar_doms, out);
                }
                return;
            case Formula::Kind::And:
                if (!need_neg) {
                    for (const auto& c : g->children) {
                        extract_static_guard_constraints(c.get(), false, qvar_to_idx, env, qvar_doms, out);
                        if (out.trivially_false) return;
                    }
                } else if (g->children.size() == 1) {
                    extract_static_guard_constraints(g->children[0].get(), true, qvar_to_idx, env, qvar_doms, out);
                }
                return;
            case Formula::Kind::Or:
                if (need_neg) {
                    for (const auto& c : g->children) {
                        extract_static_guard_constraints(c.get(), true, qvar_to_idx, env, qvar_doms, out);
                        if (out.trivially_false) return;
                    }
                } else if (g->children.empty()) {
                    out.trivially_false = true;
                } else if (g->children.size() == 1) {
                    extract_static_guard_constraints(g->children[0].get(), false, qvar_to_idx, env, qvar_doms, out);
                }
                return;
            case Formula::Kind::Imply:
                if (need_neg && g->children.size() >= 2) {
                    extract_static_guard_constraints(g->children[0].get(), false, qvar_to_idx, env, qvar_doms, out);
                    if (!out.trivially_false) {
                        extract_static_guard_constraints(g->children[1].get(), true, qvar_to_idx, env, qvar_doms, out);
                    }
                }
                return;
            case Formula::Kind::Equals: {
                QGuardArg l, r;
                if (!resolve_qarg(g->eq_lhs, l) || !resolve_qarg(g->eq_rhs, r)) return;
                if (!l.is_qvar && !r.is_qvar) {
                    const bool holds = (l.index == r.index);
                    if (need_neg ? holds : !holds) out.trivially_false = true;
                } else if (!need_neg) {
                    out.eqs.push_back(QGuardEq{l, r});
                } else {
                    out.neqs.push_back(QGuardEq{l, r});
                }
                return;
            }
            case Formula::Kind::Atom: {
                auto pit = pred_to_id_.find(g->atom.predicate);
                if (pit == pred_to_id_.end()) return;
                const int pid = pit->second;
                const std::size_t upid = static_cast<std::size_t>(pid);
                const bool global_static = is_static_[upid];
                if (!global_static && (!v28_split_ground_ || is_derived_[upid] ||
                                       (!has_partial_static_[upid] && !has_partial_add_bound_[upid]))) {
                    return;
                }
                QGuardAtom qa;
                qa.pred_id = pid;
                qa.args.reserve(g->atom.args.size());
                bool any_qvar = false;
                for (const auto& t : g->atom.args) {
                    QGuardArg a;
                    if (!resolve_qarg(t, a)) return;
                    if (a.is_qvar) any_qvar = true;
                    qa.args.push_back(a);
                }
                if (global_static) {
                    qa.table = QGuardAtom::GuardTable::Static;
                    if (!any_qvar) {
                        std::vector<int> gargs;
                        gargs.reserve(qa.args.size());
                        for (const auto& a : qa.args) gargs.push_back(a.index);
                        const bool holds = static_fact_sets_[upid].contains(gargs);
                        if (need_neg ? holds : !holds) out.trivially_false = true;
                    } else if (!need_neg) {
                        out.static_pos.push_back(std::move(qa));
                    } else {
                        out.static_neg.push_back(std::move(qa));
                    }
                    return;
                }

                // v28_split_ground: Sound subtype-static (both polarities) & ever-addable (positive only).
                if (!any_qvar) {
                    std::vector<int> gargs;
                    gargs.reserve(qa.args.size());
                    for (const auto& a : qa.args) gargs.push_back(a.index);
                    const int ev = eval_partial_static_atom(pid, gargs);
                    if ((ev > 0 && need_neg) || (ev < 0 && !need_neg)) {
                        out.trivially_false = true;
                    }
                    return;
                }
                if (has_partial_static_[upid]) {
                    bool all_ps = false;
                    for (std::size_t pos = 0; pos < qa.args.size(); ++pos) {
                        const auto& ar = qa.args[pos];
                        if (!ar.is_qvar) {
                            if (!test_mod_bit(pid, static_cast<int>(pos), ar.index)) {
                                all_ps = true;
                                break;
                            }
                        } else {
                            bool excl = true;
                            for (int oid : qvar_doms[static_cast<std::size_t>(ar.index)]) {
                                if (test_mod_bit(pid, static_cast<int>(pos), oid)) { excl = false; break; }
                            }
                            if (excl) { all_ps = true; break; }
                        }
                    }
                    if (all_ps) {
                        qa.table = QGuardAtom::GuardTable::PartialStatic;
                        if (!need_neg) out.static_pos.push_back(std::move(qa));
                        else out.static_neg.push_back(std::move(qa));
                        return;
                    }
                }
                if (!need_neg && has_partial_add_bound_[upid]) {
                    bool all_fp = false;
                    for (std::size_t pos = 0; pos < qa.args.size(); ++pos) {
                        const auto& ar = qa.args[pos];
                        if (!ar.is_qvar) {
                            if (!test_var_add_bit(pid, static_cast<int>(pos), ar.index)) {
                                all_fp = true;
                                break;
                            }
                        } else {
                            bool excl = true;
                            for (int oid : qvar_doms[static_cast<std::size_t>(ar.index)]) {
                                if (test_var_add_bit(pid, static_cast<int>(pos), oid)) { excl = false; break; }
                            }
                            if (excl) { all_fp = true; break; }
                        }
                    }
                    if (all_fp) {
                        qa.table = QGuardAtom::GuardTable::FixedPos;
                        out.static_pos.push_back(std::move(qa));
                    }
                }
                return;
            }
            default:
                return;
        }
    }

    template <typename Callback>
    void enumerate_qguard_tuples(const QGuardConstraints& gc,
                                 const std::vector<std::vector<int>>& doms,
                                 std::size_t k,
                                 const bool& stop_flag,
                                 Callback&& cb) {
        if (gc.trivially_false || stop_flag) return;
        std::array<int, 4> assigned{-1, -1, -1, -1};
        std::vector<int> check_buf;
        std::size_t tick = 0;

        auto in_dom = [&](int qv, int oid) -> bool {
            const auto& d = doms[static_cast<std::size_t>(qv)];
            return std::binary_search(d.begin(), d.end(), oid);
        };

        auto qguard_set_contains = [&](const QGuardAtom& qa, const std::vector<int>& tup) -> bool {
            const std::size_t upid = static_cast<std::size_t>(qa.pred_id);
            switch (qa.table) {
                case QGuardAtom::GuardTable::Static:
                    return static_fact_sets_[upid].contains(tup);
                case QGuardAtom::GuardTable::PartialStatic:
                    return partial_init_sets_[upid].contains(tup);
                case QGuardAtom::GuardTable::FixedPos:
                    return fixed_pos_sets_[upid].contains(tup);
            }
            return false;
        };
        auto qguard_tuples = [&](const QGuardAtom& qa) -> const std::vector<std::vector<int>>& {
            const std::size_t upid = static_cast<std::size_t>(qa.pred_id);
            switch (qa.table) {
                case QGuardAtom::GuardTable::Static:
                    return static_tuples_[upid];
                case QGuardAtom::GuardTable::PartialStatic:
                    return partial_static_tuples_[upid];
                case QGuardAtom::GuardTable::FixedPos:
                    return fixed_pos_tuples_[upid];
            }
            return static_tuples_[upid];
        };
        auto qguard_index = [&](const QGuardAtom& qa)
            -> const std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash>& {
            switch (qa.table) {
                case QGuardAtom::GuardTable::Static:
                    return static_arg_index_;
                case QGuardAtom::GuardTable::PartialStatic:
                    return partial_static_arg_index_;
                case QGuardAtom::GuardTable::FixedPos:
                    return fixed_pos_arg_index_;
            }
            return static_arg_index_;
        };

        auto check_bound = [&]() -> bool {
            for (const auto& neq : gc.neqs) {
                const int l = neq.lhs.is_qvar ? assigned[static_cast<std::size_t>(neq.lhs.index)] : neq.lhs.index;
                const int r = neq.rhs.is_qvar ? assigned[static_cast<std::size_t>(neq.rhs.index)] : neq.rhs.index;
                if (l >= 0 && r >= 0 && l == r) return false;
            }
            for (const auto& sp : gc.static_pos) {
                check_buf.clear();
                bool all = true;
                for (const auto& ar : sp.args) {
                    const int v = ar.is_qvar ? assigned[static_cast<std::size_t>(ar.index)] : ar.index;
                    if (v < 0) { all = false; break; }
                    check_buf.push_back(v);
                }
                if (all && !qguard_set_contains(sp, check_buf)) {
                    return false;
                }
            }
            for (const auto& sn : gc.static_neg) {
                check_buf.clear();
                bool all = true;
                for (const auto& ar : sn.args) {
                    const int v = ar.is_qvar ? assigned[static_cast<std::size_t>(ar.index)] : ar.index;
                    if (v < 0) { all = false; break; }
                    check_buf.push_back(v);
                }
                if (all && qguard_set_contains(sn, check_buf)) {
                    return false;
                }
            }
            return true;
        };

        auto dfs = [&](auto& self) -> void {
            if (stop_flag) return;
            if ((++tick & 255ULL) == 0ULL) {
                guard_.check_periodic(false, true);
            }

            std::array<int, 4> eq_newly{};
            int eq_cnt = 0;
            bool eq_ok = true;
            bool eq_prog = true;
            while (eq_prog && eq_ok) {
                eq_prog = false;
                for (const auto& eq : gc.eqs) {
                    const int l = eq.lhs.is_qvar ? assigned[static_cast<std::size_t>(eq.lhs.index)] : eq.lhs.index;
                    const int r = eq.rhs.is_qvar ? assigned[static_cast<std::size_t>(eq.rhs.index)] : eq.rhs.index;
                    if (l >= 0 && r >= 0) {
                        if (l != r) { eq_ok = false; break; }
                    } else if (l >= 0 && eq.rhs.is_qvar) {
                        if (!in_dom(eq.rhs.index, l)) { eq_ok = false; break; }
                        assigned[static_cast<std::size_t>(eq.rhs.index)] = l;
                        eq_newly[static_cast<std::size_t>(eq_cnt++)] = eq.rhs.index;
                        eq_prog = true;
                    } else if (r >= 0 && eq.lhs.is_qvar) {
                        if (!in_dom(eq.lhs.index, r)) { eq_ok = false; break; }
                        assigned[static_cast<std::size_t>(eq.lhs.index)] = r;
                        eq_newly[static_cast<std::size_t>(eq_cnt++)] = eq.lhs.index;
                        eq_prog = true;
                    }
                }
            }

            auto undo_eqs = [&]() {
                for (int i = 0; i < eq_cnt; ++i) {
                    assigned[static_cast<std::size_t>(eq_newly[static_cast<std::size_t>(i)])] = -1;
                }
            };

            if (!eq_ok || !check_bound()) {
                undo_eqs();
                return;
            }

            int best_free_v = -1;
            std::size_t best_free_sz = std::numeric_limits<std::size_t>::max();
            for (std::size_t v = 0; v < k; ++v) {
                if (assigned[v] < 0) {
                    if (doms[v].size() < best_free_sz) {
                        best_free_sz = doms[v].size();
                        best_free_v = static_cast<int>(v);
                    }
                }
            }

            if (best_free_v < 0) {
                cb(assigned);
                undo_eqs();
                return;
            }
            if (best_free_sz == 0) {
                undo_eqs();
                return;
            }

            int best_atom_idx = -1;
            int best_atom_unbound = 0;
            std::size_t best_atom_sz = std::numeric_limits<std::size_t>::max();
            std::size_t best_atom_prod = 1ULL;
            const std::vector<int>* best_bucket = nullptr;

            for (int ai = 0; ai < static_cast<int>(gc.static_pos.size()); ++ai) {
                const auto& sp = gc.static_pos[static_cast<std::size_t>(ai)];
                const auto& tuples = qguard_tuples(sp);
                const auto& arg_idx = qguard_index(sp);
                int unbound = 0;
                std::uint32_t unbound_mask = 0U;
                std::size_t msz = tuples.size();
                const std::vector<int>* mbucket = nullptr;
                for (int pos = 0; pos < static_cast<int>(sp.args.size()); ++pos) {
                    const auto& ar = sp.args[static_cast<std::size_t>(pos)];
                    const int val = ar.is_qvar ? assigned[static_cast<std::size_t>(ar.index)] : ar.index;
                    if (val < 0) {
                        ++unbound;
                        unbound_mask |= (1U << static_cast<unsigned int>(ar.index));
                    } else {
                        auto iit = arg_idx.find(PredArgKey{sp.pred_id, pos, val});
                        if (iit == arg_idx.end() || iit->second.empty()) {
                            undo_eqs();
                            return;
                        }
                        if (mbucket == nullptr || iit->second.size() < msz) {
                            msz = iit->second.size();
                            mbucket = &iit->second;
                        }
                    }
                }
                if (unbound == 0) continue;
                if (msz == 0) {
                    undo_eqs();
                    return;
                }
                std::size_t uprod = 1ULL;
                for (std::size_t v = 0; v < k; ++v) {
                    if (unbound_mask & (1U << static_cast<unsigned int>(v))) {
                        const std::size_t dsz = doms[v].size();
                        uprod = (uprod > 1000000000ULL / std::max<std::size_t>(1ULL, dsz))
                                    ? 1000000000ULL
                                    : (uprod * dsz);
                    }
                }
                if (msz < best_atom_sz ||
                    (msz == best_atom_sz && unbound > best_atom_unbound)) {
                    best_atom_sz = msz;
                    best_atom_unbound = unbound;
                    best_atom_prod = uprod;
                    best_atom_idx = ai;
                    best_bucket = mbucket;
                    if (best_atom_sz == 1) break;
                }
            }

            if (best_atom_idx >= 0 &&
                (best_atom_sz <= best_free_sz ||
                 (best_atom_unbound >= 2 &&
                  (best_atom_sz <= best_free_sz * 2ULL ||
                   (v28_split_ground_ && best_atom_sz * 2ULL <= best_atom_prod))))) {
                const auto& sp = gc.static_pos[static_cast<std::size_t>(best_atom_idx)];
                const auto& tuples = qguard_tuples(sp);
                const int arity = static_cast<int>(sp.args.size());

                auto try_tup = [&](const std::vector<int>& tup) {
                    if (stop_flag) return;
                    std::array<int, 4> newly{};
                    int ncnt = 0;
                    bool ok = true;
                    for (int p = 0; p < arity; ++p) {
                        const auto& ar = sp.args[static_cast<std::size_t>(p)];
                        const int val = tup[static_cast<std::size_t>(p)];
                        if (ar.is_qvar) {
                            const int cur = assigned[static_cast<std::size_t>(ar.index)];
                            if (cur >= 0) {
                                if (cur != val) { ok = false; break; }
                            } else {
                                if (!in_dom(ar.index, val)) { ok = false; break; }
                                assigned[static_cast<std::size_t>(ar.index)] = val;
                                newly[static_cast<std::size_t>(ncnt++)] = ar.index;
                            }
                        } else if (ar.index != val) {
                            ok = false;
                            break;
                        }
                    }
                    if (ok) self(self);
                    for (int i = 0; i < ncnt; ++i) {
                        assigned[static_cast<std::size_t>(newly[static_cast<std::size_t>(i)])] = -1;
                    }
                };

                if (best_bucket != nullptr) {
                    for (int tidx : *best_bucket) {
                        if (stop_flag) break;
                        try_tup(tuples[static_cast<std::size_t>(tidx)]);
                    }
                } else {
                    for (const auto& tup : tuples) {
                        if (stop_flag) break;
                        try_tup(tup);
                    }
                }
            } else {
                for (int oid : doms[static_cast<std::size_t>(best_free_v)]) {
                    if (stop_flag) break;
                    assigned[static_cast<std::size_t>(best_free_v)] = oid;
                    self(self);
                }
                assigned[static_cast<std::size_t>(best_free_v)] = -1;
            }

            undo_eqs();
        };

        dfs(dfs);
    }

    int compile_formula(const Formula* f,
                        std::unordered_map<std::string, int>& env,
                        bool negate = false) {
        guard_.check_periodic();
        if (!f) return negate ? NODE_FALSE : NODE_TRUE;

        switch (f->kind) {
            case Formula::Kind::True:
                return negate ? NODE_FALSE : NODE_TRUE;
            case Formula::Kind::False:
                return negate ? NODE_TRUE : NODE_FALSE;
            case Formula::Kind::NumCompare:
                throw UnsupportedFeatureException(
                    "numeric comparison '" + f->cmp_op + "' is not supported in v0.2");
            case Formula::Kind::Equals: {
                int l = resolve_term(f->eq_lhs, env);
                int r = resolve_term(f->eq_rhs, env);
                bool eq = (l == r);
                return (negate ? !eq : eq) ? NODE_TRUE : NODE_FALSE;
            }
            case Formula::Kind::Atom: {
                int pid = lookup_pred_id_checked(pred_to_id_, f->atom.predicate);
                std::vector<int> args;
                args.reserve(f->atom.args.size());
                for (const auto& t : f->atom.args) {
                    args.push_back(resolve_term(t, env));
                }
                if (is_static_[static_cast<std::size_t>(pid)]) {
                    bool holds = static_fact_sets_[static_cast<std::size_t>(pid)].contains(args);
                    return (negate ? !holds : holds) ? NODE_TRUE : NODE_FALSE;
                }
                if (v28_split_ground_) {
                    const int ev = eval_partial_static_atom(pid, args);
                    if (ev != 0) {
                        const bool holds = (ev > 0);
                        return (negate ? !holds : holds) ? NODE_TRUE : NODE_FALSE;
                    }
                }
                int fid = get_or_create_fact(pid, args);
                return make_atom_node(fid, negate);
            }
            case Formula::Kind::Not:
                if (f->children.empty()) return negate ? NODE_FALSE : NODE_TRUE;
                return compile_formula(f->children[0].get(), env, !negate);
            case Formula::Kind::Imply: {
                const Formula* lhs_f = (f->children.size() >= 1) ? f->children[0].get() : nullptr;
                const Formula* rhs_f = (f->children.size() >= 2) ? f->children[1].get() : nullptr;
                if (!negate) {
                    // (!A) || B
                    int lhs = compile_formula(lhs_f, env, true);
                    if (lhs == NODE_TRUE) return NODE_TRUE;
                    if (lhs == NODE_FALSE) return compile_formula(rhs_f, env, false);
                    int rhs = compile_formula(rhs_f, env, false);
                    return disjoin_nodes(lhs, rhs);
                } else {
                    // A && (!B)
                    int lhs = compile_formula(lhs_f, env, false);
                    if (lhs == NODE_FALSE) return NODE_FALSE;
                    if (lhs == NODE_TRUE) return compile_formula(rhs_f, env, true);
                    int rhs = compile_formula(rhs_f, env, true);
                    return conjoin_nodes(lhs, rhs);
                }
            }
            case Formula::Kind::And:
            case Formula::Kind::Or: {
                bool is_and = (f->kind == Formula::Kind::And) ? !negate : negate;
                std::vector<int> parts;
                if (is_and) {
                    for (const auto& c : f->children) {
                        int sub = compile_formula(c.get(), env, negate);
                        if (sub == NODE_FALSE) return NODE_FALSE;
                        if (sub == NODE_TRUE) continue;
                        const auto& sn = task_.cond_nodes[static_cast<std::size_t>(sub)];
                        if (sn.kind == CondNode::Kind::And) {
                            parts.insert(parts.end(), sn.children.begin(), sn.children.end());
                        } else {
                            parts.push_back(sub);
                        }
                    }
                    if (parts.empty()) return NODE_TRUE;
                    if (parts.size() == 1) return parts[0];
                    CondNode cn;
                    cn.kind = CondNode::Kind::And;
                    cn.children = std::move(parts);
                    return make_cond_node(std::move(cn));
                } else {
                    for (const auto& c : f->children) {
                        int sub = compile_formula(c.get(), env, negate);
                        if (sub == NODE_TRUE) return NODE_TRUE;
                        if (sub == NODE_FALSE) continue;
                        const auto& sn = task_.cond_nodes[static_cast<std::size_t>(sub)];
                        if (sn.kind == CondNode::Kind::Or) {
                            parts.insert(parts.end(), sn.children.begin(), sn.children.end());
                        } else {
                            parts.push_back(sub);
                        }
                    }
                    if (parts.empty()) return NODE_FALSE;
                    if (parts.size() == 1) return parts[0];
                    CondNode cn;
                    cn.kind = CondNode::Kind::Or;
                    cn.children = std::move(parts);
                    return make_cond_node(std::move(cn));
                }
            }
            case Formula::Kind::Forall:
            case Formula::Kind::Exists: {
                bool is_forall = (f->kind == Formula::Kind::Forall) ? !negate : negate;
                std::vector<const TypedParam*> qvars;
                qvars.reserve(f->vars.size() + 3);
                for (const auto& v : f->vars) qvars.push_back(&v);
                const Formula* body = f->children.empty() ? nullptr : f->children[0].get();
                if (v21_fixes_) {
                    while (body && body->kind == f->kind &&
                           !body->vars.empty() && qvars.size() + body->vars.size() <= 4) {
                        bool clash = false;
                        for (const auto& nv : body->vars) {
                            for (const TypedParam* ev : qvars) {
                                if (nv.name == ev->name) { clash = true; break; }
                            }
                            if (clash) break;
                        }
                        if (clash) break;
                        for (const auto& nv : body->vars) qvars.push_back(&nv);
                        body = body->children.empty() ? nullptr : body->children[0].get();
                    }
                }

                std::vector<std::vector<int>> doms;
                doms.reserve(qvars.size());
                for (const TypedParam* v : qvars) {
                    auto objs = get_objects_for_typespec(v->type);
                    if (objs.empty()) {
                        return is_forall ? NODE_TRUE : NODE_FALSE;
                    }
                    doms.push_back(std::move(objs));
                }

                // Fast static-guard indexing for single-variable universal formulas (including disjunctive Or guards):
                // (forall (?v) (imply <static_guard> <rhs>)) or (forall (?v) (or (not <static_guard>) ...))
                if (is_forall && !negate && qvars.size() == 1 && body) {
                    std::vector<int> restricted;
                    bool got = false;
                    if (body->kind == Formula::Kind::Imply && body->children.size() >= 2) {
                        got = try_restrict_forall_var_from_guard(
                            body->children[0].get(), qvars[0]->name, env, doms[0], restricted);
                    } else if (body->kind == Formula::Kind::Or) {
                        for (const auto& ch : body->children) {
                            if (ch && ch->kind == Formula::Kind::Not && ch->children.size() == 1) {
                                std::vector<int> sub;
                                if (try_restrict_forall_var_from_guard(
                                        ch->children[0].get(), qvars[0]->name, env, doms[0], sub)) {
                                    if (!got || sub.size() < restricted.size()) {
                                        restricted = std::move(sub);
                                        got = true;
                                    }
                                }
                            }
                        }
                    }
                    if (got) {
                        if (restricted.empty()) return NODE_TRUE;
                        doms[0] = std::move(restricted);
                    }
                }

                // Multi-variable (1 <= k <= 4) static-guard restriction via static_arg_index_ MRV join!
                bool use_qguard = false;
                QGuardConstraints gc;
                if (v21_fixes_ && !qvars.empty() && qvars.size() <= 4 && body) {
                    std::unordered_map<std::string, int> qvar_to_idx;
                    qvar_to_idx.reserve(qvars.size() * 2);
                    bool unique_qvars = true;
                    for (std::size_t i = 0; i < qvars.size(); ++i) {
                        if (!qvar_to_idx.emplace(qvars[i]->name, static_cast<int>(i)).second) {
                            unique_qvars = false;
                            break;
                        }
                    }
                    if (unique_qvars) {
                        const bool need_neg = (f->kind == Formula::Kind::Forall);
                        extract_static_guard_constraints(body, need_neg, qvar_to_idx, env, doms, gc);
                        if (gc.trivially_false) {
                            return is_forall ? NODE_TRUE : NODE_FALSE;
                        }
                        if (!gc.static_pos.empty() || !gc.static_neg.empty() ||
                            !gc.eqs.empty() || !gc.neqs.empty()) {
                            use_qguard = true;
                        }
                    }
                }

                std::vector<std::pair<std::string, std::pair<bool, int>>> saved;
                saved.reserve(qvars.size());
                for (const TypedParam* v : qvars) {
                    auto it = env.find(v->name);
                    if (it != env.end()) {
                        saved.push_back({v->name, {true, it->second}});
                    } else {
                        saved.push_back({v->name, {false, -1}});
                    }
                }

                std::vector<int> parts;
                bool short_circuited = false;
                int short_val = NODE_TRUE;

                auto eval_body_leaf = [&]() {
                    int sub = compile_formula(body, env, negate);
                    if (is_forall) {
                        if (sub == NODE_FALSE) {
                            short_circuited = true;
                            short_val = NODE_FALSE;
                            return;
                        }
                        if (sub != NODE_TRUE) {
                            const auto& sn = task_.cond_nodes[static_cast<std::size_t>(sub)];
                            if (sn.kind == CondNode::Kind::And) {
                                parts.insert(parts.end(), sn.children.begin(), sn.children.end());
                            } else {
                                parts.push_back(sub);
                            }
                        }
                    } else {
                        if (sub == NODE_TRUE) {
                            short_circuited = true;
                            short_val = NODE_TRUE;
                            return;
                        }
                        if (sub != NODE_FALSE) {
                            const auto& sn = task_.cond_nodes[static_cast<std::size_t>(sub)];
                            if (sn.kind == CondNode::Kind::Or) {
                                parts.insert(parts.end(), sn.children.begin(), sn.children.end());
                            } else {
                                parts.push_back(sub);
                            }
                        }
                    }
                };

                if (use_qguard) {
                    enumerate_qguard_tuples(gc, doms, qvars.size(), short_circuited,
                                            [&](const std::array<int, 4>& tup) {
                                                for (std::size_t i = 0; i < qvars.size(); ++i) {
                                                    env[qvars[i]->name] = tup[i];
                                                }
                                                eval_body_leaf();
                                            });
                } else {
                    auto dfs = [&](auto& self, std::size_t depth) -> void {
                        if (short_circuited) return;
                        if (depth == qvars.size()) {
                            eval_body_leaf();
                            return;
                        }
                        const std::string& vname = qvars[depth]->name;
                        for (int oid : doms[depth]) {
                            env[vname] = oid;
                            self(self, depth + 1);
                            if (short_circuited) return;
                        }
                    };
                    dfs(dfs, 0);
                }

                for (const auto& sv : saved) {
                    if (sv.second.first) env[sv.first] = sv.second.second;
                    else env.erase(sv.first);
                }

                if (short_circuited) return short_val;
                if (parts.empty()) return is_forall ? NODE_TRUE : NODE_FALSE;
                if (parts.size() == 1) return parts[0];
                CondNode cn;
                cn.kind = is_forall ? CondNode::Kind::And : CondNode::Kind::Or;
                cn.children = std::move(parts);
                return make_cond_node(std::move(cn));
            }
        }
        return NODE_TRUE;
    }

    bool extract_flat_condition(int node_idx,
                                std::vector<int>& pos,
                                std::vector<int>& neg,
                                int& extra_cond) {
        if (node_idx == NODE_TRUE) {
            extra_cond = -1;
            return true;
        }
        if (node_idx == NODE_FALSE) {
            return false;
        }
        const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        if (n.kind == CondNode::Kind::Atom) {
            pos.push_back(n.fact_id);
            extra_cond = -1;
        } else if (n.kind == CondNode::Kind::Not) {
            const CondNode& inner = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
            if (inner.kind == CondNode::Kind::Atom) {
                neg.push_back(inner.fact_id);
                extra_cond = -1;
            } else {
                extra_cond = node_idx;
            }
        } else if (n.kind == CondNode::Kind::And) {
            std::vector<int> rem;
            for (int c : n.children) {
                const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(c)];
                if (cn.kind == CondNode::Kind::Atom) {
                    pos.push_back(cn.fact_id);
                } else if (cn.kind == CondNode::Kind::Not) {
                    const CondNode& inner = task_.cond_nodes[static_cast<std::size_t>(cn.children[0])];
                    if (inner.kind == CondNode::Kind::Atom) {
                        neg.push_back(inner.fact_id);
                    } else {
                        rem.push_back(c);
                    }
                } else {
                    rem.push_back(c);
                }
            }
            if (rem.empty()) {
                extra_cond = -1;
            } else if (rem.size() == 1) {
                extra_cond = rem[0];
            } else {
                CondNode extra;
                extra.kind = CondNode::Kind::And;
                extra.children = std::move(rem);
                extra_cond = make_cond_node(std::move(extra));
            }
        } else {
            extra_cond = node_idx;
        }

        std::sort(pos.begin(), pos.end());
        pos.erase(std::unique(pos.begin(), pos.end()), pos.end());
        std::sort(neg.begin(), neg.end());
        neg.erase(std::unique(neg.begin(), neg.end()), neg.end());
        for (int p : pos) {
            if (std::binary_search(neg.begin(), neg.end(), p)) {
                return false;
            }
        }
        return true;
    }

    double eval_num_expr(const NumExpr* expr, const std::unordered_map<std::string, int>& env) const {
        if (!expr) return 0.0;
        switch (expr->kind) {
            case NumExpr::Kind::Number:
                return expr->number_val;
            case NumExpr::Kind::Fluent: {
                std::vector<int> args;
                args.reserve(expr->fluent_args.size());
                for (const auto& t : expr->fluent_args) {
                    args.push_back(resolve_term(t, env));
                }
                auto fit = init_fluents_.find(expr->fluent_name);
                if (fit == init_fluents_.end()) {
                    throw UnsupportedFeatureException(
                        "uninitialized or dynamic numeric fluent '" + expr->fluent_name + "'");
                }
                auto vit = fit->second.find(args);
                if (vit == fit->second.end()) {
                    return 0.0;
                }
                return vit->second;
            }
            case NumExpr::Kind::Neg:
                return -eval_num_expr(expr->children[0].get(), env);
            case NumExpr::Kind::Add: {
                double s = 0.0;
                for (const auto& c : expr->children) s += eval_num_expr(c.get(), env);
                return s;
            }
            case NumExpr::Kind::Sub:
                return eval_num_expr(expr->children[0].get(), env) -
                       eval_num_expr(expr->children[1].get(), env);
            case NumExpr::Kind::Mul: {
                double p = 1.0;
                for (const auto& c : expr->children) p *= eval_num_expr(c.get(), env);
                return p;
            }
            case NumExpr::Kind::Div: {
                double d = eval_num_expr(expr->children[1].get(), env);
                if (d == 0.0) return 0.0;
                return eval_num_expr(expr->children[0].get(), env) / d;
            }
        }
        return 0.0;
    }

    void compile_effect_rec(
        const Effect* e,
        std::unordered_map<std::string, int>& env,
        int outer_cond_node,
        GroundOperator& op,
        std::unordered_map<int, std::pair<std::vector<int>, std::vector<int>>>& cond_map,
        double& cost_acc,
        bool& saw_cost_increase,
        std::vector<std::pair<const std::string*, int>>* binding_stack = nullptr,
        std::vector<DeferredCEItem>* deferred_out = nullptr) {
        guard_.check_periodic();
        if (!e) return;

        switch (e->kind) {
            case Effect::Kind::Empty:
                break;
            case Effect::Kind::Atom: {
                int pid = lookup_pred_id_checked(pred_to_id_, e->atom.predicate);
                std::vector<int> args;
                args.reserve(e->atom.args.size());
                for (const auto& t : e->atom.args) args.push_back(resolve_term(t, env));
                if (is_irrelevant_goal_only_atom(pid, args)) {
                    break;
                }
                int fid = get_or_create_fact(pid, args);
                if (outer_cond_node == NODE_TRUE) {
                    op.add_effects.push_back(fid);
                } else if (outer_cond_node != NODE_FALSE) {
                    auto [it, inserted] = cond_map.try_emplace(outer_cond_node);
                    it->second.first.push_back(fid);
                    if (inserted && (cond_map.size() & 255ULL) == 0ULL) {
                        guard_.check_periodic(false, true);
                        guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                                      task_.operators.size(),
                                                      total_cond_effects_ + cond_map.size());
                    }
                }
                break;
            }
            case Effect::Kind::NotAtom: {
                int pid = lookup_pred_id_checked(pred_to_id_, e->atom.predicate);
                std::vector<int> args;
                args.reserve(e->atom.args.size());
                for (const auto& t : e->atom.args) args.push_back(resolve_term(t, env));
                if (is_irrelevant_goal_only_atom(pid, args)) {
                    break;
                }
                int fid = get_or_create_fact(pid, args);
                if (outer_cond_node == NODE_TRUE) {
                    op.del_effects.push_back(fid);
                } else if (outer_cond_node != NODE_FALSE) {
                    auto [it, inserted] = cond_map.try_emplace(outer_cond_node);
                    it->second.second.push_back(fid);
                    if (inserted && (cond_map.size() & 255ULL) == 0ULL) {
                        guard_.check_periodic(false, true);
                        guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                                      task_.operators.size(),
                                                      total_cond_effects_ + cond_map.size());
                    }
                }
                break;
            }
            case Effect::Kind::And:
                for (const auto& c : e->children) {
                    compile_effect_rec(c.get(), env, outer_cond_node, op, cond_map, cost_acc,
                                       saw_cost_increase, binding_stack, deferred_out);
                }
                break;
            case Effect::Kind::When: {
                if (v21_fixes_ && binding_stack != nullptr && deferred_out != nullptr) {
                    bool statically_false = false;
                    int existing_unreached_fid = -1;
                    const Formula* best_missing_atom = nullptr;
                    int best_missing_pid = -1;
                    prescan_when_condition(e->condition.get(), false, env,
                                           statically_false, existing_unreached_fid,
                                           best_missing_atom, best_missing_pid);
                    if (statically_false) return;
                    if (existing_unreached_fid >= 0) {
                        deferred_out->push_back(DeferredCEItem{
                            outer_cond_node, e, false, existing_unreached_fid, *binding_stack});
                        if ((deferred_out->size() & 255ULL) == 0ULL) {
                            guard_.check_periodic(false, true);
                        }
                        return;
                    }
                    if (best_missing_atom != nullptr) {
                        std::vector<int> margs;
                        margs.reserve(best_missing_atom->atom.args.size());
                        for (const auto& t : best_missing_atom->atom.args) {
                            margs.push_back(resolve_term(t, env));
                        }
                        const int watch_fid = get_or_create_fact(best_missing_pid, margs);
                        deferred_out->push_back(DeferredCEItem{
                            outer_cond_node, e, false, watch_fid, *binding_stack});
                        if ((deferred_out->size() & 255ULL) == 0ULL) {
                            guard_.check_periodic(false, true);
                        }
                        return;
                    }
                }
                int cond = compile_formula(e->condition.get(), env, false);
                int combined = conjoin_nodes(outer_cond_node, cond);
                if (combined == NODE_FALSE) return;
                if (v21_fixes_ && binding_stack != nullptr && deferred_out != nullptr) {
                    const int unreached = find_unreached_pos_cond(combined);
                    if (unreached >= 0) {
                        deferred_out->push_back(DeferredCEItem{
                            combined, e, true, unreached, *binding_stack});
                        if ((deferred_out->size() & 255ULL) == 0ULL) {
                            guard_.check_periodic(false, true);
                        }
                        return;
                    }
                }
                for (const auto& c : e->children) {
                    compile_effect_rec(c.get(), env, combined, op, cond_map, cost_acc,
                                       saw_cost_increase, binding_stack, deferred_out);
                }
                break;
            }
            case Effect::Kind::Forall: {
                std::vector<const TypedParam*> qvars;
                qvars.reserve(e->vars.size() + 3);
                for (const auto& v : e->vars) qvars.push_back(&v);
                const auto* eff_children = &e->children;
                if (v21_fixes_) {
                    while (eff_children->size() == 1 && (*eff_children)[0] &&
                           (*eff_children)[0]->kind == Effect::Kind::Forall &&
                           !(*eff_children)[0]->vars.empty() &&
                           qvars.size() + (*eff_children)[0]->vars.size() <= 4) {
                        const Effect* inner = (*eff_children)[0].get();
                        bool clash = false;
                        for (const auto& nv : inner->vars) {
                            for (const TypedParam* ev : qvars) {
                                if (nv.name == ev->name) { clash = true; break; }
                            }
                            if (clash) break;
                        }
                        if (clash) break;
                        for (const auto& nv : inner->vars) qvars.push_back(&nv);
                        eff_children = &inner->children;
                    }
                }

                std::vector<std::vector<int>> doms;
                doms.reserve(qvars.size());
                for (const TypedParam* v : qvars) {
                    auto objs = get_objects_for_typespec(v->type);
                    if (objs.empty()) return;
                    doms.push_back(std::move(objs));
                }

                // Fast static-guard indexing for single-variable (forall (?v) (when <static_guard> <eff>))
                if (qvars.size() == 1 && eff_children->size() == 1 &&
                    (*eff_children)[0] && (*eff_children)[0]->kind == Effect::Kind::When) {
                    std::vector<int> restricted;
                    if (try_restrict_forall_var_from_guard(
                            (*eff_children)[0]->condition.get(), qvars[0]->name, env, doms[0], restricted)) {
                        if (restricted.empty()) return;
                        doms[0] = std::move(restricted);
                    }
                }

                // Multi-variable (1 <= k <= 4) static-guard restriction for (forall (?v1..?vk) (when <guard> ...))
                bool use_qguard = false;
                QGuardConstraints gc;
                if (v21_fixes_ && !qvars.empty() && qvars.size() <= 4 &&
                    eff_children->size() == 1 && (*eff_children)[0] &&
                    (*eff_children)[0]->kind == Effect::Kind::When) {
                    std::unordered_map<std::string, int> qvar_to_idx;
                    qvar_to_idx.reserve(qvars.size() * 2);
                    bool unique_qvars = true;
                    for (std::size_t i = 0; i < qvars.size(); ++i) {
                        if (!qvar_to_idx.emplace(qvars[i]->name, static_cast<int>(i)).second) {
                            unique_qvars = false;
                            break;
                        }
                    }
                    if (unique_qvars) {
                        const Effect* w = (*eff_children)[0].get();
                        while (w && w->kind == Effect::Kind::When) {
                            extract_static_guard_constraints(w->condition.get(), false, qvar_to_idx, env, doms, gc);
                            if (gc.trivially_false) return;
                            if (w->children.size() == 1 && w->children[0] &&
                                w->children[0]->kind == Effect::Kind::When) {
                                w = w->children[0].get();
                            } else {
                                break;
                            }
                        }
                        if (!gc.static_pos.empty() || !gc.static_neg.empty() ||
                            !gc.eqs.empty() || !gc.neqs.empty()) {
                            use_qguard = true;
                        }
                    }
                }

                std::vector<std::pair<std::string, std::pair<bool, int>>> saved;
                saved.reserve(qvars.size());
                for (const TypedParam* v : qvars) {
                    auto it = env.find(v->name);
                    if (it != env.end()) saved.push_back({v->name, {true, it->second}});
                    else saved.push_back({v->name, {false, -1}});
                }

                if (use_qguard) {
                    const bool never_stop = false;
                    enumerate_qguard_tuples(gc, doms, qvars.size(), never_stop,
                                            [&](const std::array<int, 4>& tup) {
                                                const std::size_t bs_sz =
                                                    binding_stack ? binding_stack->size() : 0;
                                                for (std::size_t i = 0; i < qvars.size(); ++i) {
                                                    env[qvars[i]->name] = tup[i];
                                                    if (binding_stack) {
                                                        binding_stack->emplace_back(&qvars[i]->name, tup[i]);
                                                    }
                                                }
                                                for (const auto& c : *eff_children) {
                                                    compile_effect_rec(c.get(), env, outer_cond_node, op,
                                                                       cond_map, cost_acc, saw_cost_increase,
                                                                       binding_stack, deferred_out);
                                                }
                                                if (binding_stack) binding_stack->resize(bs_sz);
                                            });
                } else {
                    auto dfs = [&](auto& self, std::size_t depth) -> void {
                        if (depth == qvars.size()) {
                            for (const auto& c : *eff_children) {
                                compile_effect_rec(c.get(), env, outer_cond_node, op, cond_map, cost_acc,
                                                   saw_cost_increase, binding_stack, deferred_out);
                            }
                            return;
                        }
                        const std::string& vname = qvars[depth]->name;
                        std::size_t iter = 0;
                        for (int oid : doms[depth]) {
                            if ((++iter & 255ULL) == 0ULL) {
                                guard_.check_periodic(false, true);
                            }
                            env[vname] = oid;
                            if (binding_stack) binding_stack->emplace_back(&vname, oid);
                            self(self, depth + 1);
                            if (binding_stack) binding_stack->pop_back();
                        }
                    };
                    dfs(dfs, 0);
                }

                for (const auto& sv : saved) {
                    if (sv.second.first) env[sv.first] = sv.second.second;
                    else env.erase(sv.first);
                }
                break;
            }
            case Effect::Kind::NumericOp: {
                if (e->num_op == "increase" && e->fluent_name == "total-cost" && e->fluent_args.empty()) {
                    if (outer_cond_node != NODE_TRUE) {
                        throw UnsupportedFeatureException("conditional total-cost increase is not supported in v0.2");
                    }
                    cost_acc += eval_num_expr(e->num_expr.get(), env);
                    saw_cost_increase = true;
                } else {
                    throw UnsupportedFeatureException(
                        "numeric effect '" + e->num_op + " " + e->fluent_name + "' is not supported in v0.2");
                }
                break;
            }
        }
    }

    bool check_atom_bound(const TopLevelAtom& a, const std::vector<int>& assigned, bool is_stat) {
        if (is_stat) {
            join_tuple_buf_.clear();
            for (const auto& arg : a.args) {
                int val = arg.is_param ? assigned[static_cast<std::size_t>(arg.index)] : arg.index;
                if (val < 0) return true;
                join_tuple_buf_.push_back(val);
            }
            return static_fact_sets_[static_cast<std::size_t>(a.pred_id)].contains(join_tuple_buf_);
        } else {
            join_atom_key_.pred_id = a.pred_id;
            join_atom_key_.args.clear();
            for (const auto& arg : a.args) {
                int val = arg.is_param ? assigned[static_cast<std::size_t>(arg.index)] : arg.index;
                if (val < 0) return true;
                join_atom_key_.args.push_back(val);
            }
            auto it = fact_map_.find(join_atom_key_);
            return it != fact_map_.end() && fact_is_reachable_[static_cast<std::size_t>(it->second)];
        }
    }

    bool check_partial_constraints(const GroundingRuleInfo& info, const std::vector<int>& assigned) {
        for (const auto& eq : info.eqs) {
            int l = eq.lhs.is_param ? assigned[static_cast<std::size_t>(eq.lhs.index)] : eq.lhs.index;
            int r = eq.rhs.is_param ? assigned[static_cast<std::size_t>(eq.rhs.index)] : eq.rhs.index;
            if (l >= 0 && r >= 0 && l != r) return false;
        }
        for (const auto& neq : info.neqs) {
            int l = neq.lhs.is_param ? assigned[static_cast<std::size_t>(neq.lhs.index)] : neq.lhs.index;
            int r = neq.rhs.is_param ? assigned[static_cast<std::size_t>(neq.rhs.index)] : neq.rhs.index;
            if (l >= 0 && r >= 0 && l == r) return false;
        }
        for (const auto& a : info.static_atoms) {
            if (!check_atom_bound(a, assigned, true)) return false;
        }
        for (const auto& a : info.fluent_atoms) {
            if (!check_atom_bound(a, assigned, false)) return false;
        }
        return true;
    }

    bool check_partial_constraints_for_var(const GroundingRuleInfo& info,
                                           const std::vector<int>& assigned,
                                           int var) {
        const auto& inc = info.var_incidence[static_cast<std::size_t>(var)];
        for (int idx : inc.eqs) {
            const auto& eq = info.eqs[static_cast<std::size_t>(idx)];
            int l = eq.lhs.is_param ? assigned[static_cast<std::size_t>(eq.lhs.index)] : eq.lhs.index;
            int r = eq.rhs.is_param ? assigned[static_cast<std::size_t>(eq.rhs.index)] : eq.rhs.index;
            if (l >= 0 && r >= 0 && l != r) return false;
        }
        for (int idx : inc.neqs) {
            const auto& neq = info.neqs[static_cast<std::size_t>(idx)];
            int l = neq.lhs.is_param ? assigned[static_cast<std::size_t>(neq.lhs.index)] : neq.lhs.index;
            int r = neq.rhs.is_param ? assigned[static_cast<std::size_t>(neq.rhs.index)] : neq.rhs.index;
            if (l >= 0 && r >= 0 && l == r) return false;
        }
        for (int idx : inc.static_atoms) {
            if (!check_atom_bound(info.static_atoms[static_cast<std::size_t>(idx)], assigned, true)) {
                return false;
            }
        }
        for (int idx : inc.fluent_atoms) {
            if (!check_atom_bound(info.fluent_atoms[static_cast<std::size_t>(idx)], assigned, false)) {
                return false;
            }
        }
        return true;
    }

    void instantiate_ground_op(int action_idx, const std::vector<int>& args) {
        guard_.check_periodic();
        op_key_buf_.resize(1 + args.size());
        op_key_buf_[0] = action_idx;
        std::copy(args.begin(), args.end(), op_key_buf_.begin() + 1);
        if (!seen_ground_ops_.insert(op_key_buf_.data(), op_key_buf_.size())) {
            return;
        }

        const auto& act = domain_.actions[static_cast<std::size_t>(action_idx)];
        const auto& ca = compiled_actions_[static_cast<std::size_t>(action_idx)];
        if (ca.compiled) {
            if (ca.always_false) return;
            if (v24_ground_opt_ && ca.adds.empty() && ca.dels.empty()) return;
            for (const auto& eq : ca.eqs) {
                const int l = eq.lhs.is_param ? args[static_cast<std::size_t>(eq.lhs.index)] : eq.lhs.index;
                const int r = eq.rhs.is_param ? args[static_cast<std::size_t>(eq.rhs.index)] : eq.rhs.index;
                if (l != r) return;
            }
            for (const auto& neq : ca.neqs) {
                const int l = neq.lhs.is_param ? args[static_cast<std::size_t>(neq.lhs.index)] : neq.lhs.index;
                const int r = neq.rhs.is_param ? args[static_cast<std::size_t>(neq.rhs.index)] : neq.rhs.index;
                if (l == r) return;
            }
            auto fill_args = [&](const TopLevelAtom& tla, std::vector<int>& out) {
                out.clear();
                for (const auto& ar : tla.args) {
                    out.push_back(ar.is_param ? args[static_cast<std::size_t>(ar.index)] : ar.index);
                }
            };
            for (const auto& sa : ca.static_pos) {
                fill_args(sa, join_tuple_buf_);
                if (!static_fact_sets_[static_cast<std::size_t>(sa.pred_id)].contains(join_tuple_buf_)) {
                    return;
                }
            }
            for (const auto& sa : ca.static_neg) {
                fill_args(sa, join_tuple_buf_);
                if (static_fact_sets_[static_cast<std::size_t>(sa.pred_id)].contains(join_tuple_buf_)) {
                    return;
                }
            }
            if (v29_ground_ && action_has_pure_witness_[static_cast<std::size_t>(action_idx)]) {
                const auto& keep = action_non_witness_params_[static_cast<std::size_t>(action_idx)];
                proj_key_buf_.clear();
                proj_key_buf_.reserve(1ULL + keep.size());
                proj_key_buf_.push_back(action_idx);
                for (int kp : keep) proj_key_buf_.push_back(args[static_cast<std::size_t>(kp)]);
                if (!seen_projected_ops_.insert(proj_key_buf_.data(), proj_key_buf_.size())) {
                    return;
                }
            }

            GroundOperator op;
            op.pos_pre.reserve(ca.fluent_pos_pre.size());
            for (const auto& fa : ca.fluent_pos_pre) {
                fill_args(fa, join_tuple_buf_);
                if (v28_split_ground_) {
                    const int ev = eval_partial_static_atom(fa.pred_id, join_tuple_buf_);
                    if (ev < 0) return;
                    if (ev > 0) continue;
                }
                op.pos_pre.push_back(get_or_create_fact(fa.pred_id, join_tuple_buf_));
            }
            op.neg_pre.reserve(ca.fluent_neg_pre.size());
            for (const auto& fa : ca.fluent_neg_pre) {
                fill_args(fa, join_tuple_buf_);
                if (v28_split_ground_) {
                    const int ev = eval_partial_static_atom(fa.pred_id, join_tuple_buf_);
                    if (ev > 0) return;
                    if (ev < 0) continue;
                }
                op.neg_pre.push_back(get_or_create_fact(fa.pred_id, join_tuple_buf_));
            }
            if (op.pos_pre.size() > 1) {
                std::sort(op.pos_pre.begin(), op.pos_pre.end());
                op.pos_pre.erase(std::unique(op.pos_pre.begin(), op.pos_pre.end()), op.pos_pre.end());
            }
            if (op.neg_pre.size() > 1) {
                std::sort(op.neg_pre.begin(), op.neg_pre.end());
                op.neg_pre.erase(std::unique(op.neg_pre.begin(), op.neg_pre.end()), op.neg_pre.end());
            }
            if (!op.neg_pre.empty()) {
                for (int pf : op.pos_pre) {
                    if (std::binary_search(op.neg_pre.begin(), op.neg_pre.end(), pf)) return;
                }
            }

            if (ca.saw_cost_increase) {
                double cost_acc = ca.const_cost;
                for (const auto& ft : ca.fluent_cost_terms) {
                    cost_args_buf_.clear();
                    for (const auto& ar : ft.args) {
                        cost_args_buf_.push_back(ar.is_param ? args[static_cast<std::size_t>(ar.index)] : ar.index);
                    }
                    const auto& fmap = init_fluents_.at(ft.func_name);
                    auto vit = fmap.find(cost_args_buf_);
                    if (vit != fmap.end()) cost_acc += vit->second;
                }
                op.cost = std::max(0.0, cost_acc);
            } else {
                op.cost = has_action_costs_ ? 0.0 : 1.0;
            }

            op.add_effects.reserve(ca.adds.size());
            for (const auto& fa : ca.adds) {
                fill_args(fa, join_tuple_buf_);
                if (is_irrelevant_goal_only_atom(fa.pred_id, join_tuple_buf_)) {
                    continue;
                }
                op.add_effects.push_back(get_or_create_fact(fa.pred_id, join_tuple_buf_));
            }
            if (use_v26_sink_prune() && op.add_effects.empty() && op.cost >= 0.0 &&
                !pred_pure_monotone_.empty()) {
                bool any_kept_del = false;
                bool all_dels_pure_monotone = true;
                for (const auto& fa : ca.dels) {
                    fill_args(fa, join_tuple_buf_);
                    if (is_irrelevant_goal_only_atom(fa.pred_id, join_tuple_buf_)) {
                        continue;
                    }
                    any_kept_del = true;
                    if (!pred_pure_monotone_[static_cast<std::size_t>(fa.pred_id)]) {
                        all_dels_pure_monotone = false;
                    }
                }
                if (!any_kept_del || all_dels_pure_monotone) {
                    return;
                }
            }
            op.del_effects.reserve(ca.dels.size());
            for (const auto& fa : ca.dels) {
                fill_args(fa, join_tuple_buf_);
                if (is_irrelevant_goal_only_atom(fa.pred_id, join_tuple_buf_)) {
                    continue;
                }
                op.del_effects.push_back(get_or_create_fact(fa.pred_id, join_tuple_buf_));
            }
            if (op.add_effects.size() > 1) {
                std::sort(op.add_effects.begin(), op.add_effects.end());
                op.add_effects.erase(std::unique(op.add_effects.begin(), op.add_effects.end()), op.add_effects.end());
            }
            if (op.del_effects.size() > 1) {
                std::sort(op.del_effects.begin(), op.del_effects.end());
                op.del_effects.erase(std::unique(op.del_effects.begin(), op.del_effects.end()), op.del_effects.end());
            }
            if (v24_ground_opt_ && op.add_effects.empty() && op.del_effects.empty()) {
                return;
            }

            op_name_buf_.clear();
            op_name_buf_.append(act.name);
            for (int oid : args) {
                op_name_buf_.push_back(' ');
                op_name_buf_.append(id_to_obj_[static_cast<std::size_t>(oid)]);
            }
            op.name_offset = static_cast<std::uint32_t>(task_.op_name_pool.size());
            op.name_len = static_cast<std::uint32_t>(op_name_buf_.size());
            task_.op_name_pool.insert(task_.op_name_pool.end(), op_name_buf_.begin(), op_name_buf_.end());

            const int op_idx = static_cast<int>(task_.operators.size());
            task_.operators.push_back(std::move(op));
            const auto& adds_ref = task_.operators[static_cast<std::size_t>(op_idx)].add_effects;
            for (std::size_t ai = 0; ai < adds_ref.size(); ++ai) {
                // Re-read index safely because ensure_fact_queued never modifies task_.operators for simple ops
                ensure_fact_queued(task_.operators[static_cast<std::size_t>(op_idx)].add_effects[ai]);
            }
            guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                          task_.operators.size(),
                                          total_cond_effects_);
            if (soft_op_limit_ > 0ULL && task_.operators.size() > soft_op_limit_) {
                throw SplitFallbackTrigger{};
            }
            return;
        }

        std::unordered_map<std::string, int> env;
        env.reserve(act.params.size());
        std::vector<std::pair<const std::string*, int>> binding_stack;
        if (v21_fixes_) binding_stack.reserve(act.params.size() + 4);
        for (std::size_t i = 0; i < act.params.size(); ++i) {
            env[act.params[i].name] = args[i];
            if (v21_fixes_) binding_stack.emplace_back(&act.params[i].name, args[i]);
        }

        int pre_node = compile_formula(act.precondition.get(), env, false);
        if (pre_node == NODE_FALSE) {
            return;
        }
        if (v29_ground_ && action_has_pure_witness_[static_cast<std::size_t>(action_idx)]) {
            const auto& keep = action_non_witness_params_[static_cast<std::size_t>(action_idx)];
            proj_key_buf_.clear();
            proj_key_buf_.reserve(1ULL + keep.size());
            proj_key_buf_.push_back(action_idx);
            for (int kp : keep) proj_key_buf_.push_back(args[static_cast<std::size_t>(kp)]);
            if (!seen_projected_ops_.insert(proj_key_buf_.data(), proj_key_buf_.size())) {
                return;
            }
        }

        GroundOperator op;
        if (!extract_flat_condition(pre_node, op.pos_pre, op.neg_pre, op.extra_cond)) {
            return;
        }

        std::unordered_map<int, std::pair<std::vector<int>, std::vector<int>>> cond_map;
        std::vector<DeferredCEItem> local_deferred;
        double cost_acc = 0.0;
        bool saw_cost = false;
        compile_effect_rec(act.effect.get(), env, NODE_TRUE, op, cond_map, cost_acc, saw_cost,
                           v21_fixes_ ? &binding_stack : nullptr,
                           v21_fixes_ ? &local_deferred : nullptr);

        if (saw_cost) {
            op.cost = std::max(0.0, cost_acc);
        } else {
            op.cost = has_action_costs_ ? 0.0 : 1.0;
        }

        std::sort(op.add_effects.begin(), op.add_effects.end());
        op.add_effects.erase(std::unique(op.add_effects.begin(), op.add_effects.end()), op.add_effects.end());
        std::sort(op.del_effects.begin(), op.del_effects.end());
        op.del_effects.erase(std::unique(op.del_effects.begin(), op.del_effects.end()), op.del_effects.end());

        std::vector<CondEffect> pending_ces;
        std::size_t ce_iter = 0;
        for (auto& [cnode, eff_pair] : cond_map) {
            if ((++ce_iter & 255ULL) == 0ULL) {
                guard_.check_periodic(false, true);
            }
            CondEffect ce;
            if (!extract_flat_condition(cnode, ce.pos_cond, ce.neg_cond, ce.extra_cond)) {
                continue;
            }
            ce.adds = std::move(eff_pair.first);
            ce.dels = std::move(eff_pair.second);
            std::sort(ce.adds.begin(), ce.adds.end());
            ce.adds.erase(std::unique(ce.adds.begin(), ce.adds.end()), ce.adds.end());
            std::sort(ce.dels.begin(), ce.dels.end());
            ce.dels.erase(std::unique(ce.dels.begin(), ce.dels.end()), ce.dels.end());
            if (ce.adds.empty() && ce.dels.empty()) {
                continue;
            }

            if (v21_fixes_) {
                // All cond_map entries under v21_fixes_ are already condition-reachable!
                ++total_cond_effects_;
                if ((total_cond_effects_ & 1023ULL) == 0ULL) {
                    guard_.check_periodic(false, true);
                    guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                                  task_.operators.size(),
                                                  total_cond_effects_);
                }
                op.cond_effects.push_back(std::move(ce));
            } else {
                ++total_cond_effects_;
                if ((total_cond_effects_ & 1023ULL) == 0ULL) {
                    guard_.check_periodic(false, true);
                    guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                                  task_.operators.size(),
                                                  total_cond_effects_);
                }

                int unreached = -1;
                for (int cf : ce.pos_cond) {
                    if (!fact_is_reachable_[static_cast<std::size_t>(cf)]) {
                        unreached = cf;
                        break;
                    }
                }
                if (unreached < 0) {
                    op.cond_effects.push_back(std::move(ce));
                } else {
                    pending_ces.push_back(std::move(ce));
                }
            }
        }

        if (v24_ground_opt_ &&
            op.add_effects.empty() &&
            op.del_effects.empty() &&
            op.cond_effects.empty() &&
            local_deferred.empty() &&
            pending_ces.empty()) {
            return;
        }
        if (use_v26_sink_prune() &&
            op.add_effects.empty() &&
            op.cond_effects.empty() &&
            local_deferred.empty() &&
            pending_ces.empty() &&
            op.cost >= 0.0 &&
            !op.del_effects.empty() &&
            !pred_pure_monotone_.empty()) {
            bool all_mono = true;
            for (int df : op.del_effects) {
                const int dpid = fact_id_to_atom_[static_cast<std::size_t>(df)].first;
                if (!pred_pure_monotone_[static_cast<std::size_t>(dpid)]) {
                    all_mono = false;
                    break;
                }
            }
            if (all_mono) {
                return;
            }
        }

        op_name_buf_.clear();
        op_name_buf_.append(act.name);
        for (int oid : args) {
            op_name_buf_.push_back(' ');
            op_name_buf_.append(id_to_obj_[static_cast<std::size_t>(oid)]);
        }
        op.name_offset = static_cast<std::uint32_t>(task_.op_name_pool.size());
        op.name_len = static_cast<std::uint32_t>(op_name_buf_.size());
        task_.op_name_pool.insert(task_.op_name_pool.end(), op_name_buf_.begin(), op_name_buf_.end());

        const int op_idx = static_cast<int>(task_.operators.size());
        task_.operators.push_back(std::move(op));

        if (v21_fixes_) {
            for (auto& item : local_deferred) {
                const int dce_idx = static_cast<int>(deferred_ce_pool_.size());
                deferred_ce_pool_.push_back(DeferredCE{
                    op_idx, item.outer_cond_node, item.when_node, item.cond_compiled, false,
                    std::move(item.bindings)});
                pending_ces_by_fact_[static_cast<std::size_t>(item.watch_fid)].push_back(dce_idx);
            }
        } else {
            for (auto& pce_ce : pending_ces) {
                int unreached = -1;
                for (int cf : pce_ce.pos_cond) {
                    if (!fact_is_reachable_[static_cast<std::size_t>(cf)]) {
                        unreached = cf;
                        break;
                    }
                }
                if (unreached < 0) {
                    task_.operators[static_cast<std::size_t>(op_idx)].cond_effects.push_back(std::move(pce_ce));
                } else {
                    const int pce_idx = static_cast<int>(pending_ce_pool_.size());
                    pending_ce_pool_.push_back(PendingCE{op_idx, std::move(pce_ce), false});
                    pending_ces_by_fact_[static_cast<std::size_t>(unreached)].push_back(pce_idx);
                }
            }
        }

        std::vector<int> initial_adds = task_.operators[static_cast<std::size_t>(op_idx)].add_effects;
        const std::size_t num_init_ces = task_.operators[static_cast<std::size_t>(op_idx)].cond_effects.size();
        for (std::size_t i = 0; i < num_init_ces; ++i) {
            const auto& ce_adds = task_.operators[static_cast<std::size_t>(op_idx)].cond_effects[i].adds;
            initial_adds.insert(initial_adds.end(), ce_adds.begin(), ce_adds.end());
        }
        for (int fid : initial_adds) {
            ensure_fact_queued(fid);
        }

        guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                      task_.operators.size(),
                                      total_cond_effects_);
        if (soft_op_limit_ > 0ULL && task_.operators.size() > soft_op_limit_) {
            throw SplitFallbackTrigger{};
        }
    }

    void instantiate_ground_axiom(const GroundingRuleInfo& rule, const std::vector<int>& args) {
        guard_.check_periodic();
        ax_key_buf_.resize(1 + args.size());
        ax_key_buf_[0] = rule.rule_idx;
        std::copy(args.begin(), args.end(), ax_key_buf_.begin() + 1);
        if (!seen_ground_axioms_.insert(ax_key_buf_.data(), ax_key_buf_.size())) {
            return;
        }

        std::vector<int> head_args;
        head_args.reserve(static_cast<std::size_t>(rule.head_arity));
        for (int i = 0; i < rule.head_arity; ++i) {
            head_args.push_back(args[static_cast<std::size_t>(i)]);
        }
        int head_fid = get_or_create_fact(rule.source_idx, head_args);

        Axiom ax;
        ax.head_fact_id = head_fid;

        for (const auto& tla : rule.fluent_atoms) {
            std::vector<int> fargs;
            fargs.reserve(tla.args.size());
            for (const auto& a : tla.args) {
                fargs.push_back(a.is_param ? args[static_cast<std::size_t>(a.index)] : a.index);
            }
            if (v28_split_ground_) {
                const int ev = eval_partial_static_atom(tla.pred_id, fargs);
                if (ev < 0) return;
                if (ev > 0) continue;
            }
            int fid = get_or_create_fact(tla.pred_id, fargs);
            ax.pos_cond.push_back(fid);
        }

        int combined = NODE_TRUE;
        for (const auto& sf : rule.runtime_conjuncts) {
            std::unordered_map<std::string, int> env;
            env.reserve(sf.var_map.size());
            for (const auto& [vname, pidx] : sf.var_map) {
                env[vname] = args[static_cast<std::size_t>(pidx)];
            }
            int sub = compile_formula(sf.formula.get(), env, false);
            if (sub == NODE_FALSE) {
                return;
            }
            combined = conjoin_nodes(combined, sub);
        }

        if (!extract_flat_condition(combined, ax.pos_cond, ax.neg_cond, ax.extra_cond)) {
            return;
        }

        // Skip trivial self-supporting axioms where head is required positively.
        if (std::binary_search(ax.pos_cond.begin(), ax.pos_cond.end(), head_fid)) {
            return;
        }

        ensure_fact_queued(head_fid);
        task_.strata_axioms[static_cast<std::size_t>(rule.stratum_id)].push_back(std::move(ax));
        guard_.check_grounding_limits(static_cast<std::size_t>(task_.num_facts),
                                      task_.operators.size(),
                                      total_cond_effects_);
        if (soft_op_limit_ > 0ULL && task_.operators.size() > soft_op_limit_) {
            throw SplitFallbackTrigger{};
        }
    }

    void handle_collapsible_param(const GroundingRuleInfo& info,
                                  std::vector<int>& assigned) {
        const int z = info.collapsible_param;
        const auto& z_dom = info.param_candidates[static_cast<std::size_t>(z)];
        if (z_dom.empty()) return;

        auto z_holds = [&]() -> bool {
            if (!check_partial_constraints_for_var(info, assigned, z)) return false;
            for (const auto& sn : info.collapsible_static_neg) {
                join_tuple_buf_.clear();
                for (const auto& ar : sn.args) {
                    join_tuple_buf_.push_back(
                        ar.is_param ? assigned[static_cast<std::size_t>(ar.index)] : ar.index);
                }
                if (static_fact_sets_[static_cast<std::size_t>(sn.pred_id)].contains(join_tuple_buf_)) {
                    return false;
                }
            }
            return true;
        };

        // 1. Ground all goal-relevant values of z matching the currently bound other parameters.
        std::vector<int> goal_z_vals;
        std::vector<int> key_buf;
        for (const auto& ce : info.collapsible_effects) {
            if (ce.goal_map.empty()) continue;
            key_buf.clear();
            key_buf.reserve(ce.key_params.size());
            for (int kp : ce.key_params) {
                key_buf.push_back(assigned[static_cast<std::size_t>(kp)]);
            }
            auto it = ce.goal_map.find(key_buf);
            if (it != ce.goal_map.end()) {
                goal_z_vals.insert(goal_z_vals.end(), it->second.begin(), it->second.end());
            }
        }
        if (goal_z_vals.size() > 1) {
            std::sort(goal_z_vals.begin(), goal_z_vals.end());
            goal_z_vals.erase(std::unique(goal_z_vals.begin(), goal_z_vals.end()), goal_z_vals.end());
        }

        bool emitted_any = false;
        for (int zv : goal_z_vals) {
            if (!std::binary_search(z_dom.begin(), z_dom.end(), zv)) continue;
            assigned[static_cast<std::size_t>(z)] = zv;
            if (z_holds()) {
                instantiate_ground_op(info.source_idx, assigned);
                emitted_any = true;
            }
        }
        assigned[static_cast<std::size_t>(z)] = -1;

        if (emitted_any || !info.collapsible_has_other_effects) {
            return;
        }

        // 2. No goal-relevant value was valid, and the action has other effects not mentioning z:
        //    keep at most ONE valid static-satisfying witness value of z.
        const auto& inc = info.var_incidence[static_cast<std::size_t>(z)];
        for (int eq_idx : inc.eqs) {
            const auto& eq = info.eqs[static_cast<std::size_t>(eq_idx)];
            int target = -1;
            if (eq.lhs.is_param && eq.lhs.index == z) {
                if (!eq.rhs.is_param) target = eq.rhs.index;
                else if (eq.rhs.index != z) target = assigned[static_cast<std::size_t>(eq.rhs.index)];
            } else if (eq.rhs.is_param && eq.rhs.index == z) {
                if (!eq.lhs.is_param) target = eq.lhs.index;
                else if (eq.lhs.index != z) target = assigned[static_cast<std::size_t>(eq.lhs.index)];
            }
            if (target >= 0) {
                if (std::binary_search(z_dom.begin(), z_dom.end(), target)) {
                    assigned[static_cast<std::size_t>(z)] = target;
                    if (z_holds()) {
                        instantiate_ground_op(info.source_idx, assigned);
                    }
                    assigned[static_cast<std::size_t>(z)] = -1;
                }
                return;
            }
        }

        const std::vector<int>* best_bucket = nullptr;
        int best_atom_idx = -1;
        int best_z_pos = -1;
        std::size_t best_sz = z_dom.size() + 1;
        for (int a_idx : inc.static_atoms) {
            const auto& a = info.static_atoms[static_cast<std::size_t>(a_idx)];
            int z_pos = -1;
            const std::vector<int>* mbucket = nullptr;
            std::size_t msz = static_tuples_[static_cast<std::size_t>(a.pred_id)].size();
            if (msz == 0) return;
            for (int pos = 0; pos < static_cast<int>(a.args.size()); ++pos) {
                const auto& ar = a.args[static_cast<std::size_t>(pos)];
                if (ar.is_param && ar.index == z) {
                    if (z_pos < 0) z_pos = pos;
                } else {
                    const int bval = ar.is_param ? assigned[static_cast<std::size_t>(ar.index)] : ar.index;
                    auto it = static_arg_index_.find(PredArgKey{a.pred_id, pos, bval});
                    if (it == static_arg_index_.end() || it->second.empty()) return;
                    if (mbucket == nullptr || it->second.size() < msz) {
                        mbucket = &it->second;
                        msz = it->second.size();
                    }
                }
            }
            if (z_pos >= 0 && msz < best_sz) {
                best_sz = msz;
                best_bucket = mbucket;
                best_atom_idx = a_idx;
                best_z_pos = z_pos;
            }
        }

        if (best_atom_idx >= 0) {
            const auto& a = info.static_atoms[static_cast<std::size_t>(best_atom_idx)];
            const auto& tuples = static_tuples_[static_cast<std::size_t>(a.pred_id)];
            auto try_tup = [&](const std::vector<int>& tup) -> bool {
                const int zv = tup[static_cast<std::size_t>(best_z_pos)];
                if (!std::binary_search(z_dom.begin(), z_dom.end(), zv)) return false;
                for (int pos = 0; pos < static_cast<int>(a.args.size()); ++pos) {
                    const auto& ar = a.args[static_cast<std::size_t>(pos)];
                    const int exp = (ar.is_param && ar.index == z)
                        ? zv
                        : (ar.is_param ? assigned[static_cast<std::size_t>(ar.index)] : ar.index);
                    if (tup[static_cast<std::size_t>(pos)] != exp) return false;
                }
                assigned[static_cast<std::size_t>(z)] = zv;
                if (z_holds()) {
                    instantiate_ground_op(info.source_idx, assigned);
                    assigned[static_cast<std::size_t>(z)] = -1;
                    return true;
                }
                assigned[static_cast<std::size_t>(z)] = -1;
                return false;
            };
            if (best_bucket != nullptr) {
                for (int tidx : *best_bucket) {
                    if (try_tup(tuples[static_cast<std::size_t>(tidx)])) return;
                }
            } else {
                for (const auto& tup : tuples) {
                    if (try_tup(tup)) return;
                }
            }
            return;
        }

        for (int zv : z_dom) {
            assigned[static_cast<std::size_t>(z)] = zv;
            if (z_holds()) {
                instantiate_ground_op(info.source_idx, assigned);
                assigned[static_cast<std::size_t>(z)] = -1;
                return;
            }
        }
        assigned[static_cast<std::size_t>(z)] = -1;
    }

    void backtrack_assign(const GroundingRuleInfo& info,
                          std::vector<int>& assigned,
                          std::size_t depth) {
        guard_.check_periodic();

        const std::size_t num_params = assigned.size();
        const int defer_z = info.collapsible_param;
        if (defer_z >= 0 && assigned[static_cast<std::size_t>(defer_z)] < 0) {
            bool any_other_unbound = false;
            for (std::size_t v = 0; v < num_params; ++v) {
                if (static_cast<int>(v) != defer_z && assigned[v] < 0) {
                    any_other_unbound = true;
                    break;
                }
            }
            if (!any_other_unbound) {
                handle_collapsible_param(info, assigned);
                return;
            }
        }

        if (join_best_cands_.size() <= num_params) {
            join_best_cands_.resize(num_params + 1);
        }
        if (join_best_tidx_.size() <= num_params) {
            join_best_tidx_.resize(num_params + 1);
        }

        int best_var = -1;
        bool best_is_restricted = false;
        std::size_t best_size = std::numeric_limits<std::size_t>::max();
        for (std::size_t v = 0; v < num_params; ++v) {
            if (assigned[v] >= 0) continue;
            if (static_cast<int>(v) == defer_z) continue;

            bool found_restricted = false;
            join_cand_buf_.clear();
            std::size_t cur_size = info.param_candidates[v].size();
            const auto& inc = info.var_incidence[v];

            // Check top-level equality constraints (= ?v const) or (= ?v ?bound)
            for (int eq_idx : inc.eqs) {
                const auto& eq = info.eqs[static_cast<std::size_t>(eq_idx)];
                int target = -1;
                if (eq.lhs.is_param && eq.lhs.index == static_cast<int>(v)) {
                    if (!eq.rhs.is_param) target = eq.rhs.index;
                    else if (eq.rhs.index != static_cast<int>(v) &&
                             assigned[static_cast<std::size_t>(eq.rhs.index)] >= 0) {
                        target = assigned[static_cast<std::size_t>(eq.rhs.index)];
                    }
                } else if (eq.rhs.is_param && eq.rhs.index == static_cast<int>(v)) {
                    if (!eq.lhs.is_param) target = eq.lhs.index;
                    else if (eq.lhs.index != static_cast<int>(v) &&
                             assigned[static_cast<std::size_t>(eq.lhs.index)] >= 0) {
                        target = assigned[static_cast<std::size_t>(eq.lhs.index)];
                    }
                }
                if (target >= 0) {
                    const auto& type_dom = info.param_candidates[v];
                    if (!std::binary_search(type_dom.begin(), type_dom.end(), target)) {
                        return;
                    }
                    found_restricted = true;
                    join_cand_buf_.assign(1, target);
                    cur_size = 1;
                    break;
                }
            }

            auto try_atom_indices = [&](const std::vector<int>& atom_indices,
                                        const std::vector<TopLevelAtom>& atoms,
                                        bool is_stat) -> bool {
                if (found_restricted && cur_size <= 1) return true;
                for (int a_idx : atom_indices) {
                    const auto& a = atoms[static_cast<std::size_t>(a_idx)];
                    int unbound_pos = -1;
                    int bound_pos = -1;
                    int bound_val = -1;
                    int unbound_count = 0;
                    bool matches_v = false;
                    for (int pos = 0; pos < static_cast<int>(a.args.size()); ++pos) {
                        const auto& arg = a.args[static_cast<std::size_t>(pos)];
                        if (arg.is_param) {
                            if (assigned[static_cast<std::size_t>(arg.index)] < 0) {
                                unbound_count++;
                                unbound_pos = pos;
                                if (arg.index == static_cast<int>(v)) {
                                    matches_v = true;
                                }
                            } else {
                                bound_pos = pos;
                                bound_val = assigned[static_cast<std::size_t>(arg.index)];
                            }
                        } else {
                            bound_pos = pos;
                            bound_val = arg.index;
                        }
                    }
                    if (!matches_v || unbound_count != 1) continue;

                    // Estimate raw candidate list size BEFORE materializing/sorting join_local_cands_.
                    // If raw_sz == 0, prune immediately; if raw_sz >= cur_size (and cur_size is already
                    // bounded), skip scanning/sorting huge unary/wide lists like (place ?p) in Grid!
                    std::size_t raw_sz = 0;
                    const std::vector<int>* stat_idx_ptr = nullptr;
                    const std::vector<int>* flu_idx_ptr = nullptr;
                    if (is_stat) {
                        if (bound_pos >= 0) {
                            auto it = static_arg_index_.find(PredArgKey{a.pred_id, bound_pos, bound_val});
                            if (it == static_arg_index_.end() || it->second.empty()) return false;
                            stat_idx_ptr = &it->second;
                            raw_sz = stat_idx_ptr->size();
                        } else {
                            raw_sz = static_tuples_[static_cast<std::size_t>(a.pred_id)].size();
                            if (raw_sz == 0) return false;
                        }
                    } else {
                        if (bound_pos >= 0) {
                            auto it = fluent_arg_index_.find(PredArgKey{a.pred_id, bound_pos, bound_val});
                            if (it == fluent_arg_index_.end() || it->second.empty()) return false;
                            flu_idx_ptr = &it->second;
                            raw_sz = flu_idx_ptr->size();
                        } else {
                            raw_sz = reachable_fluent_tuples_[static_cast<std::size_t>(a.pred_id)].size();
                            if (raw_sz == 0) return false;
                        }
                    }
                    // Also pick the SMALLEST bound_pos bucket when multiple args are bound!
                    if (a.args.size() >= 3 && bound_pos >= 0) {
                        for (int pos2 = 0; pos2 < static_cast<int>(a.args.size()); ++pos2) {
                            if (pos2 == unbound_pos || pos2 == bound_pos) continue;
                            const auto& arg2 = a.args[static_cast<std::size_t>(pos2)];
                            const int bval2 = arg2.is_param ? assigned[static_cast<std::size_t>(arg2.index)] : arg2.index;
                            if (bval2 < 0) continue;
                            if (is_stat) {
                                auto it2 = static_arg_index_.find(PredArgKey{a.pred_id, pos2, bval2});
                                if (it2 == static_arg_index_.end() || it2->second.empty()) return false;
                                if (it2->second.size() < raw_sz) {
                                    stat_idx_ptr = &it2->second;
                                    raw_sz = stat_idx_ptr->size();
                                    bound_pos = pos2;
                                    bound_val = bval2;
                                }
                            } else {
                                auto it2 = fluent_arg_index_.find(PredArgKey{a.pred_id, pos2, bval2});
                                if (it2 == fluent_arg_index_.end() || it2->second.empty()) return false;
                                if (it2->second.size() < raw_sz) {
                                    flu_idx_ptr = &it2->second;
                                    raw_sz = flu_idx_ptr->size();
                                    bound_pos = pos2;
                                    bound_val = bval2;
                                }
                            }
                        }
                    }
                    // Skip materializing & sorting large lists when we already have a tighter (or equal) bound
                    // and this atom has only 1 argument (exact size == raw_sz) or raw_sz is much larger than cur_size.
                    if (a.args.size() == 1 && raw_sz >= cur_size) continue;
                    if (found_restricted && cur_size <= 8 && raw_sz >= cur_size * 4ULL) continue;
                    if (found_restricted && raw_sz >= cur_size && a.args.size() <= 2) continue;

                    join_local_cands_.clear();
                    if (is_stat) {
                        if (stat_idx_ptr != nullptr) {
                            for (int tidx : *stat_idx_ptr) {
                                const auto& tup = static_tuples_[static_cast<std::size_t>(a.pred_id)][static_cast<std::size_t>(tidx)];
                                bool ok = true;
                                for (int p2 = 0; p2 < static_cast<int>(tup.size()); ++p2) {
                                    if (p2 == unbound_pos) continue;
                                    const auto& arg2 = a.args[static_cast<std::size_t>(p2)];
                                    int expected = arg2.is_param ? assigned[static_cast<std::size_t>(arg2.index)] : arg2.index;
                                    if (tup[static_cast<std::size_t>(p2)] != expected) {
                                        ok = false;
                                        break;
                                    }
                                }
                                if (ok) {
                                    join_local_cands_.push_back(tup[static_cast<std::size_t>(unbound_pos)]);
                                }
                            }
                        } else {
                            for (const auto& tup : static_tuples_[static_cast<std::size_t>(a.pred_id)]) {
                                join_local_cands_.push_back(tup[static_cast<std::size_t>(unbound_pos)]);
                            }
                        }
                    } else {
                        if (flu_idx_ptr != nullptr) {
                            for (int tidx : *flu_idx_ptr) {
                                const auto& tup = reachable_fluent_tuples_[static_cast<std::size_t>(a.pred_id)][static_cast<std::size_t>(tidx)].second;
                                bool ok = true;
                                for (int p2 = 0; p2 < static_cast<int>(tup.size()); ++p2) {
                                    if (p2 == unbound_pos) continue;
                                    const auto& arg2 = a.args[static_cast<std::size_t>(p2)];
                                    int expected = arg2.is_param ? assigned[static_cast<std::size_t>(arg2.index)] : arg2.index;
                                    if (tup[static_cast<std::size_t>(p2)] != expected) {
                                        ok = false;
                                        break;
                                    }
                                }
                                if (ok) {
                                    join_local_cands_.push_back(tup[static_cast<std::size_t>(unbound_pos)]);
                                }
                            }
                        } else {
                            for (const auto& pair_tup : reachable_fluent_tuples_[static_cast<std::size_t>(a.pred_id)]) {
                                join_local_cands_.push_back(pair_tup.second[static_cast<std::size_t>(unbound_pos)]);
                            }
                        }
                    }

                    const auto& type_dom = info.param_candidates[v];
                    std::sort(join_local_cands_.begin(), join_local_cands_.end());
                    join_local_cands_.erase(std::unique(join_local_cands_.begin(), join_local_cands_.end()),
                                            join_local_cands_.end());
                    join_filtered_.clear();
                    for (int oid : join_local_cands_) {
                        if (std::binary_search(type_dom.begin(), type_dom.end(), oid)) {
                            join_filtered_.push_back(oid);
                        }
                    }
                    if (join_filtered_.empty()) return false;
                    if (!found_restricted || join_filtered_.size() < join_cand_buf_.size()) {
                        found_restricted = true;
                        join_cand_buf_.swap(join_filtered_);
                        cur_size = join_cand_buf_.size();
                        if (cur_size == 1) return true;
                    }
                }
                return true;
            };

            if (!try_atom_indices(inc.static_atoms, info.static_atoms, true)) return;
            if (!try_atom_indices(inc.fluent_atoms, info.fluent_atoms, false)) return;

            if (cur_size == 0) return;
            if (cur_size < best_size) {
                best_size = cur_size;
                best_var = static_cast<int>(v);
                if (found_restricted) {
                    join_best_cands_[depth].swap(join_cand_buf_);
                    best_is_restricted = true;
                } else {
                    best_is_restricted = false;
                }
                if (best_size == 1) break;
            }
        }

        if (best_var < 0) {
            if (info.is_derived) {
                instantiate_ground_axiom(info, assigned);
            } else {
                instantiate_ground_op(info.source_idx, assigned);
            }
            return;
        }

        // Full-relation multi-variable atom-tuple join:
        // When single-variable restriction has branching > 1 (or is unrestricted), check if any
        // partially-bound static or fluent atom with >= 2 unbound parameters offers a smaller
        // tuple fanout, binding all of its unbound parameters simultaneously in one step.
        if (best_size > 1) {
            bool best_tup_found = false;
            bool best_tup_is_stat = false;
            int best_tup_atom_idx = -1;
            int best_tup_bound_pos = -1;
            int best_tup_bound_val = -1;
            std::size_t best_tup_est = std::numeric_limits<std::size_t>::max();
            int best_tup_unbound = 0;

            auto consider_atoms = [&](const std::vector<TopLevelAtom>& atoms, bool is_stat) -> bool {
                for (int a_idx = 0; a_idx < static_cast<int>(atoms.size()); ++a_idx) {
                    const auto& a = atoms[static_cast<std::size_t>(a_idx)];
                    int unbound_cnt = 0;
                    bool mentions_defer_z = false;
                    int min_bucket_pos = -1;
                    int min_bucket_val = -1;
                    std::size_t est = is_stat
                        ? static_tuples_[static_cast<std::size_t>(a.pred_id)].size()
                        : reachable_fluent_tuples_[static_cast<std::size_t>(a.pred_id)].size();
                    if (est == 0) return false; // unsatisfiable atom -> immediate prune!

                    for (int pos = 0; pos < static_cast<int>(a.args.size()); ++pos) {
                        const auto& arg = a.args[static_cast<std::size_t>(pos)];
                        int bval = -1;
                        if (arg.is_param) {
                            if (arg.index == defer_z) mentions_defer_z = true;
                            bval = assigned[static_cast<std::size_t>(arg.index)];
                            if (bval < 0) {
                                ++unbound_cnt;
                                continue;
                            }
                        } else {
                            bval = arg.index;
                        }
                        const PredArgKey pk{a.pred_id, pos, bval};
                        if (is_stat) {
                            auto it = static_arg_index_.find(pk);
                            if (it == static_arg_index_.end()) return false;
                            if (it->second.size() < est) {
                                est = it->second.size();
                                min_bucket_pos = pos;
                                min_bucket_val = bval;
                            }
                        } else {
                            auto it = fluent_arg_index_.find(pk);
                            if (it == fluent_arg_index_.end()) return false;
                            if (it->second.size() < est) {
                                est = it->second.size();
                                min_bucket_pos = pos;
                                min_bucket_val = bval;
                            }
                        }
                    }

                    if (unbound_cnt >= 2 && !mentions_defer_z) {
                        // Prefer multi-variable tuple join whenever single-var is unrestricted,
                        // or when tuple fanout is smaller than single-var (or <= 2*best_size since
                        // it binds >= 2 variables simultaneously).
                        const bool better_than_single =
                            !best_is_restricted || (est <= best_size * 2ULL);
                        if (better_than_single &&
                            (!best_tup_found || est < best_tup_est ||
                             (est == best_tup_est && unbound_cnt > best_tup_unbound))) {
                            best_tup_found = true;
                            best_tup_is_stat = is_stat;
                            best_tup_atom_idx = a_idx;
                            best_tup_bound_pos = min_bucket_pos;
                            best_tup_bound_val = min_bucket_val;
                            best_tup_est = est;
                            best_tup_unbound = unbound_cnt;
                        }
                    }
                }
                return true;
            };

            if (!consider_atoms(info.static_atoms, true)) return;
            if (!consider_atoms(info.fluent_atoms, false)) return;

            if (best_tup_found) {
                const TopLevelAtom& a = best_tup_is_stat
                    ? info.static_atoms[static_cast<std::size_t>(best_tup_atom_idx)]
                    : info.fluent_atoms[static_cast<std::size_t>(best_tup_atom_idx)];
                auto& tidx_buf = join_best_tidx_[depth];
                tidx_buf.clear();

                if (best_tup_bound_pos >= 0) {
                    const PredArgKey pk{a.pred_id, best_tup_bound_pos, best_tup_bound_val};
                    const auto& idx_vec = best_tup_is_stat
                        ? static_arg_index_.at(pk)
                        : fluent_arg_index_.at(pk);
                    tidx_buf.assign(idx_vec.begin(), idx_vec.end());
                } else {
                    const std::size_t n_all = best_tup_is_stat
                        ? static_tuples_[static_cast<std::size_t>(a.pred_id)].size()
                        : reachable_fluent_tuples_[static_cast<std::size_t>(a.pred_id)].size();
                    tidx_buf.resize(n_all);
                    for (std::size_t i = 0; i < n_all; ++i) tidx_buf[i] = static_cast<int>(i);
                }

                // Copy tuple indices count; note reachable_fluent_tuples_ may grow during recursion,
                // so we always index by tidx (never hold pointers/references across recursion).
                std::vector<int> newly_bound;
                newly_bound.reserve(a.args.size());
                for (std::size_t ci = 0; ci < tidx_buf.size(); ++ci) {
                    const int tidx = tidx_buf[ci];
                    const std::vector<int>& tup = best_tup_is_stat
                        ? static_tuples_[static_cast<std::size_t>(a.pred_id)][static_cast<std::size_t>(tidx)]
                        : reachable_fluent_tuples_[static_cast<std::size_t>(a.pred_id)][static_cast<std::size_t>(tidx)].second;

                    bool ok = true;
                    newly_bound.clear();
                    for (std::size_t pos = 0; pos < a.args.size(); ++pos) {
                        const auto& arg = a.args[pos];
                        const int tv = tup[pos];
                        if (!arg.is_param) {
                            if (tv != arg.index) {
                                ok = false;
                                break;
                            }
                        } else {
                            const int pv = arg.index;
                            if (assigned[static_cast<std::size_t>(pv)] >= 0) {
                                if (assigned[static_cast<std::size_t>(pv)] != tv) {
                                    ok = false;
                                    break;
                                }
                            } else {
                                const auto& dom = info.param_candidates[static_cast<std::size_t>(pv)];
                                if (!std::binary_search(dom.begin(), dom.end(), tv)) {
                                    ok = false;
                                    break;
                                }
                                assigned[static_cast<std::size_t>(pv)] = tv;
                                newly_bound.push_back(pv);
                            }
                        }
                    }

                    if (ok) {
                        for (int pv : newly_bound) {
                            if (!check_partial_constraints_for_var(info, assigned, pv)) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (ok) {
                        backtrack_assign(info, assigned, depth + 1);
                    }
                    for (int pv : newly_bound) {
                        assigned[static_cast<std::size_t>(pv)] = -1;
                    }
                }
                return;
            }
        }

        const std::vector<int>& cands = best_is_restricted
            ? join_best_cands_[depth]
            : info.param_candidates[static_cast<std::size_t>(best_var)];
        for (std::size_t ci = 0; ci < cands.size(); ++ci) {
            const int oid = cands[ci];
            assigned[static_cast<std::size_t>(best_var)] = oid;
            if (check_partial_constraints_for_var(info, assigned, best_var)) {
                backtrack_assign(info, assigned, depth + 1);
            }
        }
        assigned[static_cast<std::size_t>(best_var)] = -1;
    }

    void trigger_rule_with_fact(const GroundingRuleInfo& info,
                                int fluent_atom_idx,
                                const std::vector<int>& fact_args) {
        if (info.statically_dead) return;
        const TopLevelAtom& trig = info.fluent_atoms[static_cast<std::size_t>(fluent_atom_idx)];
        trig_assigned_buf_.assign(info.param_candidates.size(), -1);

        for (std::size_t i = 0; i < trig.args.size(); ++i) {
            const auto& arg = trig.args[i];
            int val = fact_args[i];
            if (arg.is_param) {
                int pidx = arg.index;
                if (trig_assigned_buf_[static_cast<std::size_t>(pidx)] >= 0) {
                    if (trig_assigned_buf_[static_cast<std::size_t>(pidx)] != val) {
                        return;
                    }
                } else {
                    const auto& dom = info.param_candidates[static_cast<std::size_t>(pidx)];
                    if (!std::binary_search(dom.begin(), dom.end(), val)) {
                        return;
                    }
                    trig_assigned_buf_[static_cast<std::size_t>(pidx)] = val;
                }
            } else {
                if (arg.index != val) {
                    return;
                }
            }
        }
        if (check_partial_constraints(info, trig_assigned_buf_)) {
            backtrack_assign(info, trig_assigned_buf_, 0);
        }
    }

    // v25_ground_opt: Exact fixed-point static AC-3 domain tightening before ground_reachable().
    // Soundness: an object that participates in ZERO matching static tuples of a top-level
    // positive static precondition can NEVER appear in any valid ground instance of the rule.
    void tighten_rules_static_ac3() {
        const std::size_t num_objs = id_to_obj_.size();
        if (num_objs == 0) return;
        const std::size_t num_words = (num_objs + 63ULL) >> 6;
        const double ac3_deadline = guard_.elapsed_sec() + 0.05;
        std::size_t total_scans = 0;
        static constexpr std::size_t kMaxTotalScans = 2000000ULL;
        static constexpr std::size_t kMaxAtomScans = 200000ULL;
        static constexpr int kMaxPasses = 6;

        std::vector<std::uint64_t> dom_bits;
        std::vector<std::uint64_t> supp_bits;
        std::vector<std::size_t> dom_size;
        std::vector<int> dom_singleton;
        std::vector<std::uint8_t> var_dirty;
        std::vector<int> local_vars;
        std::vector<int> pos_to_local;
        std::vector<int> pos_first_same;
        std::vector<std::pair<int, int>> local_eqs;
        std::vector<std::pair<int, int>> local_neqs;
        std::vector<int> bucket_oids;
        std::vector<int> const_tup;

        auto test_bit = [&](const std::vector<std::uint64_t>& bits, std::size_t row, int oid) noexcept -> bool {
            const std::size_t u = static_cast<std::size_t>(oid);
            return (bits[row * num_words + (u >> 6)] >> (u & 63ULL)) & 1ULL;
        };
        auto set_bit = [&](std::vector<std::uint64_t>& bits, std::size_t row, int oid) noexcept {
            const std::size_t u = static_cast<std::size_t>(oid);
            bits[row * num_words + (u >> 6)] |= (1ULL << (u & 63ULL));
        };
        auto find_singleton = [&](std::size_t row) noexcept -> int {
            const std::size_t base = row * num_words;
            for (std::size_t w = 0; w < num_words; ++w) {
                const std::uint64_t word = dom_bits[base + w];
                if (word != 0ULL) {
                    return static_cast<int>((w << 6) + static_cast<std::size_t>(std::countr_zero(word)));
                }
            }
            return -1;
        };

        auto tighten_one = [&](GroundingRuleInfo& info) -> bool {
            const std::size_t n = info.param_candidates.size();
            if (info.statically_dead || n < 2 || info.static_atoms.empty()) return true;
            if (total_scans >= kMaxTotalScans || guard_.elapsed_sec() >= ac3_deadline) return false;
            guard_.check_periodic();

            dom_bits.assign(n * num_words, 0ULL);
            dom_size.assign(n, 0ULL);
            dom_singleton.assign(n, -1);
            var_dirty.assign(n, 0);

            bool dead = false;
            for (std::size_t v = 0; v < n; ++v) {
                const auto& cand = info.param_candidates[v];
                if (cand.empty()) {
                    dead = true;
                    break;
                }
                for (int oid : cand) {
                    set_bit(dom_bits, v, oid);
                }
                dom_size[v] = cand.size();
                if (cand.size() == 1) dom_singleton[v] = cand[0];
            }

            auto clear_val_from_var = [&](std::size_t v, int oid, bool& changed) {
                if (oid < 0 || static_cast<std::size_t>(oid) >= num_objs) return;
                const std::size_t u = static_cast<std::size_t>(oid);
                std::uint64_t& word = dom_bits[v * num_words + (u >> 6)];
                const std::uint64_t mask = 1ULL << (u & 63ULL);
                if ((word & mask) != 0ULL) {
                    word &= ~mask;
                    --dom_size[v];
                    var_dirty[v] = 1;
                    changed = true;
                    if (dom_size[v] == 0) {
                        dead = true;
                    } else if (dom_size[v] == 1) {
                        dom_singleton[v] = find_singleton(v);
                    }
                }
            };

            for (int pass = 0; pass < kMaxPasses && !dead; ++pass) {
                bool changed = false;

                for (const auto& eq : info.eqs) {
                    if (!eq.lhs.is_param && !eq.rhs.is_param) {
                        if (eq.lhs.index != eq.rhs.index) { dead = true; break; }
                    } else if (eq.lhs.is_param && !eq.rhs.is_param) {
                        const std::size_t v = static_cast<std::size_t>(eq.lhs.index);
                        if (!test_bit(dom_bits, v, eq.rhs.index)) { dead = true; break; }
                        if (dom_size[v] > 1) {
                            std::fill_n(dom_bits.data() + v * num_words, num_words, 0ULL);
                            set_bit(dom_bits, v, eq.rhs.index);
                            dom_size[v] = 1;
                            dom_singleton[v] = eq.rhs.index;
                            var_dirty[v] = 1;
                            changed = true;
                        }
                    } else if (!eq.lhs.is_param && eq.rhs.is_param) {
                        const std::size_t v = static_cast<std::size_t>(eq.rhs.index);
                        if (!test_bit(dom_bits, v, eq.lhs.index)) { dead = true; break; }
                        if (dom_size[v] > 1) {
                            std::fill_n(dom_bits.data() + v * num_words, num_words, 0ULL);
                            set_bit(dom_bits, v, eq.lhs.index);
                            dom_size[v] = 1;
                            dom_singleton[v] = eq.lhs.index;
                            var_dirty[v] = 1;
                            changed = true;
                        }
                    } else if (eq.lhs.index != eq.rhs.index) {
                        const std::size_t v1 = static_cast<std::size_t>(eq.lhs.index);
                        const std::size_t v2 = static_cast<std::size_t>(eq.rhs.index);
                        std::size_t cnt = 0;
                        for (std::size_t w = 0; w < num_words; ++w) {
                            const std::uint64_t inter = dom_bits[v1 * num_words + w] & dom_bits[v2 * num_words + w];
                            dom_bits[v1 * num_words + w] = inter;
                            dom_bits[v2 * num_words + w] = inter;
                            cnt += static_cast<std::size_t>(std::popcount(inter));
                        }
                        if (cnt == 0) { dead = true; break; }
                        if (cnt < dom_size[v1]) {
                            dom_size[v1] = cnt;
                            if (cnt == 1) dom_singleton[v1] = find_singleton(v1);
                            var_dirty[v1] = 1;
                            changed = true;
                        }
                        if (cnt < dom_size[v2]) {
                            dom_size[v2] = cnt;
                            if (cnt == 1) dom_singleton[v2] = find_singleton(v2);
                            var_dirty[v2] = 1;
                            changed = true;
                        }
                    }
                }
                if (dead) break;

                for (const auto& neq : info.neqs) {
                    if (!neq.lhs.is_param && !neq.rhs.is_param) {
                        if (neq.lhs.index == neq.rhs.index) { dead = true; break; }
                    } else if (neq.lhs.is_param && !neq.rhs.is_param) {
                        clear_val_from_var(static_cast<std::size_t>(neq.lhs.index), neq.rhs.index, changed);
                    } else if (!neq.lhs.is_param && neq.rhs.is_param) {
                        clear_val_from_var(static_cast<std::size_t>(neq.rhs.index), neq.lhs.index, changed);
                    } else if (neq.lhs.index == neq.rhs.index) {
                        dead = true;
                        break;
                    } else {
                        const std::size_t v1 = static_cast<std::size_t>(neq.lhs.index);
                        const std::size_t v2 = static_cast<std::size_t>(neq.rhs.index);
                        if (dom_size[v1] == 1) {
                            clear_val_from_var(v2, dom_singleton[v1], changed);
                        }
                        if (!dead && dom_size[v2] == 1) {
                            clear_val_from_var(v1, dom_singleton[v2], changed);
                        }
                    }
                    if (dead) break;
                }
                if (dead) break;

                for (const auto& sa : info.static_atoms) {
                    const int pid = sa.pred_id;
                    const int arity = static_cast<int>(sa.args.size());
                    if (arity == 0) {
                        if (static_fact_sets_[static_cast<std::size_t>(pid)].empty()) {
                            dead = true;
                            break;
                        }
                        continue;
                    }
                    const auto& tuples = static_tuples_[static_cast<std::size_t>(pid)];
                    if (tuples.empty()) {
                        dead = true;
                        break;
                    }

                    local_vars.clear();
                    pos_to_local.assign(static_cast<std::size_t>(arity), -1);
                    pos_first_same.assign(static_cast<std::size_t>(arity), -1);
                    for (int pos = 0; pos < arity; ++pos) {
                        if (!sa.args[static_cast<std::size_t>(pos)].is_param) continue;
                        const int v = sa.args[static_cast<std::size_t>(pos)].index;
                        int lv = -1;
                        for (std::size_t i = 0; i < local_vars.size(); ++i) {
                            if (local_vars[i] == v) {
                                lv = static_cast<int>(i);
                                break;
                            }
                        }
                        if (lv < 0) {
                            lv = static_cast<int>(local_vars.size());
                            local_vars.push_back(v);
                        } else {
                            for (int p0 = 0; p0 < pos; ++p0) {
                                if (sa.args[static_cast<std::size_t>(p0)].is_param &&
                                    sa.args[static_cast<std::size_t>(p0)].index == v) {
                                    pos_first_same[static_cast<std::size_t>(pos)] = p0;
                                    break;
                                }
                            }
                        }
                        pos_to_local[static_cast<std::size_t>(pos)] = lv;
                    }

                    if (local_vars.empty()) {
                        const_tup.resize(static_cast<std::size_t>(arity));
                        for (int pos = 0; pos < arity; ++pos) {
                            const_tup[static_cast<std::size_t>(pos)] = sa.args[static_cast<std::size_t>(pos)].index;
                        }
                        if (!static_fact_sets_[static_cast<std::size_t>(pid)].contains(const_tup)) {
                            dead = true;
                            break;
                        }
                        continue;
                    }

                    // Select cheapest index bucket source: constant/singleton pos, small-domain var, or full table
                    const std::vector<int>* single_bucket = nullptr;
                    int multi_pos = -1;
                    std::size_t best_scans = tuples.size();
                    for (int pos = 0; pos < arity; ++pos) {
                        const auto& ar = sa.args[static_cast<std::size_t>(pos)];
                        int kval = -1;
                        if (!ar.is_param) {
                            kval = ar.index;
                        } else if (dom_size[static_cast<std::size_t>(ar.index)] == 1) {
                            kval = dom_singleton[static_cast<std::size_t>(ar.index)];
                        }
                        if (kval >= 0) {
                            auto iit = static_arg_index_.find(PredArgKey{pid, pos, kval});
                            if (iit == static_arg_index_.end() || iit->second.empty()) {
                                dead = true;
                                break;
                            }
                            if (single_bucket == nullptr || iit->second.size() < best_scans) {
                                single_bucket = &iit->second;
                                multi_pos = -1;
                                best_scans = iit->second.size();
                            }
                        }
                    }
                    if (dead) break;

                    if (single_bucket == nullptr) {
                        for (int pos = 0; pos < arity; ++pos) {
                            const auto& ar = sa.args[static_cast<std::size_t>(pos)];
                            if (!ar.is_param) continue;
                            const std::size_t v = static_cast<std::size_t>(ar.index);
                            if (dom_size[v] > 32) continue;
                            std::size_t sum_sz = 0;
                            const std::size_t base = v * num_words;
                            for (std::size_t w = 0; w < num_words; ++w) {
                                std::uint64_t word = dom_bits[base + w];
                                while (word != 0ULL) {
                                    const int oid = static_cast<int>(
                                        (w << 6) + static_cast<std::size_t>(std::countr_zero(word)));
                                    word &= (word - 1ULL);
                                    auto iit = static_arg_index_.find(PredArgKey{pid, pos, oid});
                                    if (iit != static_arg_index_.end()) {
                                        sum_sz += iit->second.size();
                                        if (sum_sz >= best_scans) break;
                                    }
                                }
                                if (sum_sz >= best_scans) break;
                            }
                            if (sum_sz == 0) {
                                dead = true;
                                break;
                            }
                            if (sum_sz < best_scans) {
                                best_scans = sum_sz;
                                multi_pos = pos;
                            }
                        }
                    }
                    if (dead) break;

                    if (best_scans > kMaxAtomScans || total_scans + best_scans > kMaxTotalScans) {
                        continue;
                    }

                    // Precompute local eq/neq pairs whose variables both appear in this atom
                    local_eqs.clear();
                    local_neqs.clear();
                    if (local_vars.size() >= 2) {
                        auto first_pos_of_var = [&](int v) -> int {
                            for (int pos = 0; pos < arity; ++pos) {
                                if (sa.args[static_cast<std::size_t>(pos)].is_param &&
                                    sa.args[static_cast<std::size_t>(pos)].index == v) {
                                    return pos;
                                }
                            }
                            return -1;
                        };
                        for (const auto& eq : info.eqs) {
                            if (eq.lhs.is_param && eq.rhs.is_param && eq.lhs.index != eq.rhs.index) {
                                const int p1 = first_pos_of_var(eq.lhs.index);
                                const int p2 = first_pos_of_var(eq.rhs.index);
                                if (p1 >= 0 && p2 >= 0) local_eqs.emplace_back(p1, p2);
                            }
                        }
                        for (const auto& neq : info.neqs) {
                            if (neq.lhs.is_param && neq.rhs.is_param && neq.lhs.index != neq.rhs.index) {
                                const int p1 = first_pos_of_var(neq.lhs.index);
                                const int p2 = first_pos_of_var(neq.rhs.index);
                                if (p1 >= 0 && p2 >= 0) local_neqs.emplace_back(p1, p2);
                            }
                        }
                    }

                    supp_bits.assign(local_vars.size() * num_words, 0ULL);

                    auto test_tuple = [&](const std::vector<int>& tup) {
                        ++total_scans;
                        for (int pos = 0; pos < arity; ++pos) {
                            const int tv = tup[static_cast<std::size_t>(pos)];
                            const auto& ar = sa.args[static_cast<std::size_t>(pos)];
                            if (!ar.is_param) {
                                if (tv != ar.index) return;
                            } else {
                                if (!test_bit(dom_bits, static_cast<std::size_t>(ar.index), tv)) return;
                                const int p0 = pos_first_same[static_cast<std::size_t>(pos)];
                                if (p0 >= 0 && tup[static_cast<std::size_t>(p0)] != tv) return;
                            }
                        }
                        for (const auto& [p1, p2] : local_eqs) {
                            if (tup[static_cast<std::size_t>(p1)] != tup[static_cast<std::size_t>(p2)]) return;
                        }
                        for (const auto& [p1, p2] : local_neqs) {
                            if (tup[static_cast<std::size_t>(p1)] == tup[static_cast<std::size_t>(p2)]) return;
                        }
                        for (int pos = 0; pos < arity; ++pos) {
                            const int lv = pos_to_local[static_cast<std::size_t>(pos)];
                            if (lv >= 0) {
                                set_bit(supp_bits, static_cast<std::size_t>(lv), tup[static_cast<std::size_t>(pos)]);
                            }
                        }
                    };

                    if (single_bucket != nullptr) {
                        for (int tidx : *single_bucket) {
                            test_tuple(tuples[static_cast<std::size_t>(tidx)]);
                        }
                    } else if (multi_pos >= 0) {
                        const std::size_t mv =
                            static_cast<std::size_t>(sa.args[static_cast<std::size_t>(multi_pos)].index);
                        bucket_oids.clear();
                        const std::size_t base = mv * num_words;
                        for (std::size_t w = 0; w < num_words; ++w) {
                            std::uint64_t word = dom_bits[base + w];
                            while (word != 0ULL) {
                                bucket_oids.push_back(static_cast<int>(
                                    (w << 6) + static_cast<std::size_t>(std::countr_zero(word))));
                                word &= (word - 1ULL);
                            }
                        }
                        for (int oid : bucket_oids) {
                            auto iit = static_arg_index_.find(PredArgKey{pid, multi_pos, oid});
                            if (iit == static_arg_index_.end()) continue;
                            for (int tidx : iit->second) {
                                test_tuple(tuples[static_cast<std::size_t>(tidx)]);
                            }
                        }
                    } else {
                        for (const auto& tup : tuples) {
                            test_tuple(tup);
                        }
                    }

                    for (std::size_t lv = 0; lv < local_vars.size(); ++lv) {
                        const std::size_t v = static_cast<std::size_t>(local_vars[lv]);
                        std::size_t cnt = 0;
                        for (std::size_t w = 0; w < num_words; ++w) {
                            const std::uint64_t inter =
                                dom_bits[v * num_words + w] & supp_bits[lv * num_words + w];
                            dom_bits[v * num_words + w] = inter;
                            cnt += static_cast<std::size_t>(std::popcount(inter));
                        }
                        if (cnt == 0) {
                            dead = true;
                            break;
                        }
                        if (cnt < dom_size[v]) {
                            dom_size[v] = cnt;
                            if (cnt == 1) dom_singleton[v] = find_singleton(v);
                            var_dirty[v] = 1;
                            changed = true;
                        }
                    }
                    if (dead) break;
                }

                if (!changed || guard_.elapsed_sec() >= ac3_deadline || total_scans >= kMaxTotalScans) {
                    break;
                }
            }

            if (dead) {
                info.statically_dead = true;
                for (auto& d : info.param_candidates) d.clear();
            } else {
                for (std::size_t v = 0; v < n; ++v) {
                    if (!var_dirty[v]) continue;
                    auto& cand = info.param_candidates[v];
                    cand.clear();
                    cand.reserve(dom_size[v]);
                    const std::size_t base = v * num_words;
                    for (std::size_t w = 0; w < num_words; ++w) {
                        std::uint64_t word = dom_bits[base + w];
                        while (word != 0ULL) {
                            cand.push_back(static_cast<int>(
                                (w << 6) + static_cast<std::size_t>(std::countr_zero(word))));
                            word &= (word - 1ULL);
                        }
                    }
                }
            }
            return true;
        };

        for (auto& info : action_infos_) {
            if (!tighten_one(info)) break;
        }
        for (auto& info : derived_rules_) {
            if (!tighten_one(info)) break;
        }
    }

    void ground_reachable() {
        // Ground all action schemas and derived rules with zero positive fluent body atoms once
        for (const auto& info : action_infos_) {
            if (info.statically_dead) continue;
            if (info.fluent_atoms.empty()) {
                trig_assigned_buf_.assign(info.param_candidates.size(), -1);
                if (check_partial_constraints(info, trig_assigned_buf_)) {
                    backtrack_assign(info, trig_assigned_buf_, 0);
                }
            }
        }
        for (const auto& info : derived_rules_) {
            if (info.statically_dead) continue;
            if (info.fluent_atoms.empty()) {
                trig_assigned_buf_.assign(info.param_candidates.size(), -1);
                if (check_partial_constraints(info, trig_assigned_buf_)) {
                    backtrack_assign(info, trig_assigned_buf_, 0);
                }
            }
        }

        while (!newly_reachable_queue_.empty()) {
            guard_.check_periodic();
            auto [pred_id, tuple_idx] = newly_reachable_queue_.front();
            newly_reachable_queue_.pop_front();
            cur_fact_args_ =
                reachable_fluent_tuples_[static_cast<std::size_t>(pred_id)][static_cast<std::size_t>(tuple_idx)].second;

            for (const auto& [ridx, fidx] : pred_to_derived_triggers_[static_cast<std::size_t>(pred_id)]) {
                trigger_rule_with_fact(derived_rules_[static_cast<std::size_t>(ridx)], fidx, cur_fact_args_);
            }
            for (const auto& [aidx, fidx] : pred_to_action_triggers_[static_cast<std::size_t>(pred_id)]) {
                trigger_rule_with_fact(action_infos_[static_cast<std::size_t>(aidx)], fidx, cur_fact_args_);
            }
        }
    }

    int simplify_cond_with_reachability(int node_idx, std::vector<int>& memo) {
        if (node_idx < 0) return -1;
        if (node_idx == NODE_TRUE) return NODE_TRUE;
        if (node_idx == NODE_FALSE) return NODE_FALSE;
        if (static_cast<std::size_t>(node_idx) < memo.size() &&
            memo[static_cast<std::size_t>(node_idx)] != -2) {
            return memo[static_cast<std::size_t>(node_idx)];
        }

        const CondNode n = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
        int res = node_idx;
        switch (n.kind) {
            case CondNode::Kind::True:
                res = NODE_TRUE;
                break;
            case CondNode::Kind::False:
                res = NODE_FALSE;
                break;
            case CondNode::Kind::Atom:
                if (n.fact_id < 0 || !fact_is_reachable_[static_cast<std::size_t>(n.fact_id)]) {
                    res = NODE_FALSE;
                } else {
                    res = node_idx;
                }
                break;
            case CondNode::Kind::Not: {
                int c = simplify_cond_with_reachability(n.children[0], memo);
                if (c == NODE_FALSE) {
                    res = NODE_TRUE;
                } else if (c == NODE_TRUE) {
                    res = NODE_FALSE;
                } else if (c == n.children[0]) {
                    res = node_idx;
                } else {
                    CondNode nn;
                    nn.kind = CondNode::Kind::Not;
                    nn.children.push_back(c);
                    res = make_cond_node(std::move(nn));
                }
                break;
            }
            case CondNode::Kind::And: {
                std::vector<int> parts;
                bool changed = false;
                bool is_false = false;
                for (int c : n.children) {
                    int sc = simplify_cond_with_reachability(c, memo);
                    if (sc != c) changed = true;
                    if (sc == NODE_FALSE) {
                        is_false = true;
                        break;
                    }
                    if (sc == NODE_TRUE) continue;
                    const auto& sn = task_.cond_nodes[static_cast<std::size_t>(sc)];
                    if (sn.kind == CondNode::Kind::And) {
                        parts.insert(parts.end(), sn.children.begin(), sn.children.end());
                        changed = true;
                    } else {
                        parts.push_back(sc);
                    }
                }
                if (is_false) {
                    res = NODE_FALSE;
                } else if (parts.empty()) {
                    res = NODE_TRUE;
                } else if (parts.size() == 1) {
                    res = parts[0];
                } else if (!changed) {
                    res = node_idx;
                } else {
                    CondNode nn;
                    nn.kind = CondNode::Kind::And;
                    nn.children = std::move(parts);
                    res = make_cond_node(std::move(nn));
                }
                break;
            }
            case CondNode::Kind::Or: {
                std::vector<int> parts;
                bool changed = false;
                bool is_true = false;
                for (int c : n.children) {
                    int sc = simplify_cond_with_reachability(c, memo);
                    if (sc != c) changed = true;
                    if (sc == NODE_TRUE) {
                        is_true = true;
                        break;
                    }
                    if (sc == NODE_FALSE) continue;
                    const auto& sn = task_.cond_nodes[static_cast<std::size_t>(sc)];
                    if (sn.kind == CondNode::Kind::Or) {
                        parts.insert(parts.end(), sn.children.begin(), sn.children.end());
                        changed = true;
                    } else {
                        parts.push_back(sc);
                    }
                }
                if (is_true) {
                    res = NODE_TRUE;
                } else if (parts.empty()) {
                    res = NODE_FALSE;
                } else if (parts.size() == 1) {
                    res = parts[0];
                } else if (!changed) {
                    res = node_idx;
                } else {
                    CondNode nn;
                    nn.kind = CondNode::Kind::Or;
                    nn.children = std::move(parts);
                    res = make_cond_node(std::move(nn));
                }
                break;
            }
        }
        if (static_cast<std::size_t>(node_idx) >= memo.size()) {
            memo.resize(static_cast<std::size_t>(node_idx) + 1, -2);
        }
        memo[static_cast<std::size_t>(node_idx)] = res;
        return res;
    }

    void finalize_conditional_effects() {
        decltype(pending_ce_pool_)().swap(pending_ce_pool_);
        decltype(deferred_ce_pool_)().swap(deferred_ce_pool_);
        decltype(pending_ces_by_fact_)().swap(pending_ces_by_fact_);

        std::vector<int> memo(task_.cond_nodes.size(), -2);
        std::vector<int> extra_pos;
        std::vector<int> extra_neg;

        for (std::size_t oi = 0; oi < task_.operators.size(); ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            GroundOperator& op = task_.operators[oi];
            if (op.cond_effects.empty()) continue;
            guard_.check_periodic();
            std::size_t write_idx = 0;
            for (std::size_t i = 0; i < op.cond_effects.size(); ++i) {
                CondEffect& ce = op.cond_effects[i];
                if (ce.extra_cond >= 0) {
                    int simplified = simplify_cond_with_reachability(ce.extra_cond, memo);
                    if (simplified == NODE_FALSE) {
                        continue;
                    }
                    if (simplified == NODE_TRUE) {
                        ce.extra_cond = -1;
                    } else if (simplified != ce.extra_cond) {
                        extra_pos.clear();
                        extra_neg.clear();
                        int new_extra = -1;
                        if (!extract_flat_condition(simplified, extra_pos, extra_neg, new_extra)) {
                            continue;
                        }
                        ce.extra_cond = new_extra;
                        if (!extra_pos.empty()) {
                            ce.pos_cond.insert(ce.pos_cond.end(), extra_pos.begin(), extra_pos.end());
                            std::sort(ce.pos_cond.begin(), ce.pos_cond.end());
                            ce.pos_cond.erase(std::unique(ce.pos_cond.begin(), ce.pos_cond.end()), ce.pos_cond.end());
                        }
                        if (!extra_neg.empty()) {
                            ce.neg_cond.insert(ce.neg_cond.end(), extra_neg.begin(), extra_neg.end());
                            std::sort(ce.neg_cond.begin(), ce.neg_cond.end());
                            ce.neg_cond.erase(std::unique(ce.neg_cond.begin(), ce.neg_cond.end()), ce.neg_cond.end());
                        }
                        bool contra = false;
                        for (int p : ce.pos_cond) {
                            if (std::binary_search(ce.neg_cond.begin(), ce.neg_cond.end(), p)) {
                                contra = true;
                                break;
                            }
                        }
                        if (contra) continue;
                    }
                }
                if (write_idx != i) {
                    op.cond_effects[write_idx] = std::move(ce);
                }
                ++write_idx;
            }
            op.cond_effects.resize(write_idx);
        }

        if (v24_ground_opt_) {
            std::size_t op_wr = 0;
            for (std::size_t i = 0; i < task_.operators.size(); ++i) {
                GroundOperator& op = task_.operators[i];
                if (op.add_effects.empty() && op.del_effects.empty() && op.cond_effects.empty()) {
                    continue;
                }
                if (use_v26_sink_prune() && op.add_effects.empty() && op.cond_effects.empty() &&
                    op.cost >= 0.0 && !op.del_effects.empty() && !pred_pure_monotone_.empty()) {
                    bool all_mono = true;
                    for (int df : op.del_effects) {
                        const int dpid = fact_id_to_atom_[static_cast<std::size_t>(df)].first;
                        if (!pred_pure_monotone_[static_cast<std::size_t>(dpid)]) {
                            all_mono = false;
                            break;
                        }
                    }
                    if (all_mono) {
                        continue;
                    }
                }
                if (op_wr != i) {
                    task_.operators[op_wr] = std::move(op);
                }
                ++op_wr;
            }
            task_.operators.resize(op_wr);
        }
    }

    void compile_goal() {
        std::unordered_map<std::string, int> empty_env;
        int gnode = compile_formula(problem_.goal.get(), empty_env, false);
        if (!extract_flat_condition(gnode, task_.goal_pos, task_.goal_neg, task_.goal_extra_cond)) {
            task_.goal_extra_cond = NODE_FALSE;
        }
    }

    void compact_op_name_pool_if_large(std::size_t old_num_ops) {
        if (task_.operators.size() < old_num_ops && task_.op_name_pool.size() > (1ULL << 20)) {
            std::size_t new_bytes = 0;
            for (const auto& op : task_.operators) new_bytes += op.name_len;
            std::vector<char> new_pool;
            new_pool.reserve(new_bytes);
            for (auto& op : task_.operators) {
                const std::uint32_t old_off = op.name_offset;
                op.name_offset = static_cast<std::uint32_t>(new_pool.size());
                if (op.name_len > 0) {
                    new_pool.insert(
                        new_pool.end(),
                        task_.op_name_pool.begin() + static_cast<std::ptrdiff_t>(old_off),
                        task_.op_name_pool.begin() + static_cast<std::ptrdiff_t>(old_off + op.name_len));
                }
            }
            task_.op_name_pool.swap(new_pool);
        }
    }

    // v30_ground: Exact cost-preserving bisimilar write-once conduit fact collapse.
    // Identifies base facts f that start false, never appear in goals/axioms/extra_conds/CEs/
    // neg_pre/del_effects, and whose producers/consumers each touch at most one conduit fact.
    // Equivalence classes with identical canonical (sorted producer sigs, sorted consumer sigs)
    // collapse to a single representative f_1, pruning producers & consumers of f_2..f_m cleanly.
    void collapse_bisimilar_conduit_facts() {
        const int nf = task_.num_facts;
        const std::size_t num_ops = task_.operators.size();
        if (nf < 2 || num_ops < 6ULL) return;
        const std::size_t nf_sz = static_cast<std::size_t>(nf);

        std::vector<std::uint8_t> cand(nf_sz, 0);
        for (int f = 0; f < nf; ++f) {
            if (!fact_is_reachable_[static_cast<std::size_t>(f)]) continue;
            const int pid = fact_id_to_atom_[static_cast<std::size_t>(f)].first;
            if (!is_derived_[static_cast<std::size_t>(pid)]) {
                cand[static_cast<std::size_t>(f)] = 1;
            }
        }
        auto disq = [&](int f) noexcept {
            if (f >= 0 && f < nf) cand[static_cast<std::size_t>(f)] = 0;
        };

        for (int f : init_fluent_fact_ids_) disq(f);
        for (int f : task_.goal_pos) disq(f);
        for (int f : task_.goal_neg) disq(f);

        std::vector<std::uint8_t> node_vis(task_.cond_nodes.size(), 0);
        std::vector<int> node_stk;
        auto disq_cond_node = [&](int root) {
            if (root < 2 || static_cast<std::size_t>(root) >= task_.cond_nodes.size()) return;
            if (node_vis[static_cast<std::size_t>(root)]) return;
            node_vis[static_cast<std::size_t>(root)] = 1;
            node_stk.push_back(root);
            while (!node_stk.empty()) {
                const int idx = node_stk.back();
                node_stk.pop_back();
                const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(idx)];
                if (cn.kind == CondNode::Kind::Atom) {
                    disq(cn.fact_id);
                } else {
                    for (int ch : cn.children) {
                        if (ch >= 2 && static_cast<std::size_t>(ch) < task_.cond_nodes.size() &&
                            !node_vis[static_cast<std::size_t>(ch)]) {
                            node_vis[static_cast<std::size_t>(ch)] = 1;
                            node_stk.push_back(ch);
                        }
                    }
                }
            }
        };

        disq_cond_node(task_.goal_extra_cond);
        for (const auto& stratum : task_.strata_axioms) {
            for (const Axiom& ax : stratum) {
                disq(ax.head_fact_id);
                for (int f : ax.pos_cond) disq(f);
                for (int f : ax.neg_cond) disq(f);
                disq_cond_node(ax.extra_cond);
            }
        }

        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            disq_cond_node(op.extra_cond);
            for (int f : op.del_effects) disq(f);
            for (int f : op.neg_pre) disq(f);
            for (const CondEffect& ce : op.cond_effects) {
                disq_cond_node(ce.extra_cond);
                for (int f : ce.pos_cond) disq(f);
                for (int f : ce.neg_cond) disq(f);
                for (int f : ce.adds) disq(f);
                for (int f : ce.dels) disq(f);
            }
        }

        std::size_t cand_count = 0;
        for (std::size_t f = 0; f < nf_sz; ++f) {
            if (cand[f]) ++cand_count;
        }
        if (cand_count < 2ULL) return;

        // Disqualify any candidate fact f that appears in BOTH pos_pre and add_effects of the
        // same operator (cannot be a clean write-once conduit producer/consumer).
        // Note: an operator may touch a non-collapsed write-once world flag alongside a conduit
        // fact; isolation across committed equivalence classes is enforced below once classes are
        // formed, so non-collapsed write-once facts never block bisimilar conduit collapse.
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            for (int f : op.add_effects) {
                if (f >= 0 && f < nf && cand[static_cast<std::size_t>(f)] &&
                    std::binary_search(op.pos_pre.begin(), op.pos_pre.end(), f)) {
                    cand[static_cast<std::size_t>(f)] = 0;
                }
            }
        }
        cand_count = 0;
        for (std::size_t f = 0; f < nf_sz; ++f) {
            if (cand[f]) ++cand_count;
        }
        if (cand_count < 2ULL) return;

        // Count producers/consumers per candidate fact.
        std::vector<std::uint32_t> prod_cnt(nf_sz, 0);
        std::vector<std::uint32_t> cons_cnt(nf_sz, 0);

        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            for (int f : op.add_effects) {
                if (f >= 0 && f < nf && cand[static_cast<std::size_t>(f)]) {
                    ++prod_cnt[static_cast<std::size_t>(f)];
                }
            }
            for (int f : op.pos_pre) {
                if (f >= 0 && f < nf && cand[static_cast<std::size_t>(f)]) {
                    ++cons_cnt[static_cast<std::size_t>(f)];
                }
            }
        }

        // Only true conduit facts (prod_cnt >= 1 && cons_cnt >= 1) sharing (prod_cnt, cons_cnt)
        // with >= 1 other fact can collapse (0-consumer sink facts are left for sink/backward pruning).
        std::unordered_map<std::uint64_t, std::uint32_t> deg_freq;
        deg_freq.reserve(cand_count * 2ULL + 8ULL);
        for (int f = 0; f < nf; ++f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (!cand[uf] || prod_cnt[uf] == 0U || cons_cnt[uf] == 0U) continue;
            const std::uint64_t key =
                (static_cast<std::uint64_t>(prod_cnt[uf]) << 32) |
                static_cast<std::uint64_t>(cons_cnt[uf]);
            ++deg_freq[key];
        }

        std::vector<int> active_facts;
        std::vector<int> fact_to_active(nf_sz, -1);
        for (int f = 0; f < nf; ++f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (!cand[uf] || prod_cnt[uf] == 0U || cons_cnt[uf] == 0U) continue;
            const std::uint64_t key =
                (static_cast<std::uint64_t>(prod_cnt[uf]) << 32) |
                static_cast<std::uint64_t>(cons_cnt[uf]);
            auto it = deg_freq.find(key);
            if (it != deg_freq.end() && it->second >= 2U) {
                fact_to_active[uf] = static_cast<int>(active_facts.size());
                active_facts.push_back(f);
            }
        }
        if (active_facts.size() < 2ULL) return;

        const std::size_t n_act = active_facts.size();
        std::vector<std::uint32_t> prod_off(n_act + 1ULL, 0);
        std::vector<std::uint32_t> cons_off(n_act + 1ULL, 0);
        for (std::size_t ai = 0; ai < n_act; ++ai) {
            const std::size_t uf = static_cast<std::size_t>(active_facts[ai]);
            prod_off[ai + 1ULL] = prod_off[ai] + prod_cnt[uf];
            cons_off[ai + 1ULL] = cons_off[ai] + cons_cnt[uf];
        }
        std::vector<int> prod_ops(prod_off.back(), 0);
        std::vector<int> cons_ops(cons_off.back(), 0);
        std::vector<std::uint32_t> pcur = prod_off;
        std::vector<std::uint32_t> ccur = cons_off;

        auto cmp_vec = [](const std::vector<int>& a, const std::vector<int>& b) noexcept -> int {
            const std::size_t n = std::min(a.size(), b.size());
            for (std::size_t i = 0; i < n; ++i) {
                if (a[i] != b[i]) return (a[i] < b[i]) ? -1 : 1;
            }
            if (a.size() != b.size()) return (a.size() < b.size()) ? -1 : 1;
            return 0;
        };
        auto cmp_vec_skip = [](const std::vector<int>& a, int skip_a,
                               const std::vector<int>& b, int skip_b) noexcept -> int {
            std::size_t i = 0;
            std::size_t j = 0;
            while (true) {
                while (i < a.size() && a[i] == skip_a) ++i;
                while (j < b.size() && b[j] == skip_b) ++j;
                if (i == a.size() && j == b.size()) return 0;
                if (i == a.size()) return -1;
                if (j == b.size()) return 1;
                if (a[i] != b[j]) return (a[i] < b[j]) ? -1 : 1;
                ++i;
                ++j;
            }
        };
        auto cmp_ce = [&](const CondEffect& x, const CondEffect& y) noexcept -> int {
            if (x.extra_cond != y.extra_cond) return (x.extra_cond < y.extra_cond) ? -1 : 1;
            if (int c = cmp_vec(x.pos_cond, y.pos_cond); c != 0) return c;
            if (int c = cmp_vec(x.neg_cond, y.neg_cond); c != 0) return c;
            if (int c = cmp_vec(x.adds, y.adds); c != 0) return c;
            return cmp_vec(x.dels, y.dels);
        };

        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            GroundOperator& op = task_.operators[oi];
            bool touched_any = false;
            for (int f : op.add_effects) {
                if (f >= 0 && f < nf) {
                    const int ai = fact_to_active[static_cast<std::size_t>(f)];
                    if (ai >= 0) {
                        prod_ops[pcur[static_cast<std::size_t>(ai)]++] = static_cast<int>(oi);
                        touched_any = true;
                    }
                }
            }
            for (int f : op.pos_pre) {
                if (f >= 0 && f < nf) {
                    const int ai = fact_to_active[static_cast<std::size_t>(f)];
                    if (ai >= 0) {
                        cons_ops[ccur[static_cast<std::size_t>(ai)]++] = static_cast<int>(oi);
                        touched_any = true;
                    }
                }
            }
            if (touched_any && op.cond_effects.size() > 1ULL) {
                std::sort(op.cond_effects.begin(), op.cond_effects.end(),
                          [&](const CondEffect& x, const CondEffect& y) noexcept {
                              return cmp_ce(x, y) < 0;
                          });
            }
        }
        decltype(pcur)().swap(pcur);
        decltype(ccur)().swap(ccur);

        auto mix64 = [](std::uint64_t h, std::uint64_t x) noexcept -> std::uint64_t {
            x += 0x9e3779b97f4a7c15ULL;
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
            x ^= (x >> 31);
            return h ^ (x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2));
        };
        auto cost_bits = [](double c) noexcept -> std::uint64_t {
            const double norm = (c == 0.0) ? 0.0 : c;
            return std::bit_cast<std::uint64_t>(norm);
        };
        auto cmp_op_sig = [&](int oi_a, int skip_pre_a, int skip_add_a,
                              int oi_b, int skip_pre_b, int skip_add_b) noexcept -> int {
            const GroundOperator& a = task_.operators[static_cast<std::size_t>(oi_a)];
            const GroundOperator& b = task_.operators[static_cast<std::size_t>(oi_b)];
            const std::uint64_t ca = cost_bits(a.cost);
            const std::uint64_t cb = cost_bits(b.cost);
            if (ca != cb) return (ca < cb) ? -1 : 1;
            if (a.extra_cond != b.extra_cond) return (a.extra_cond < b.extra_cond) ? -1 : 1;
            if (int c = cmp_vec_skip(a.pos_pre, skip_pre_a, b.pos_pre, skip_pre_b); c != 0) return c;
            if (int c = cmp_vec(a.neg_pre, b.neg_pre); c != 0) return c;
            if (int c = cmp_vec_skip(a.add_effects, skip_add_a, b.add_effects, skip_add_b); c != 0) return c;
            if (int c = cmp_vec(a.del_effects, b.del_effects); c != 0) return c;
            if (a.cond_effects.size() != b.cond_effects.size()) {
                return (a.cond_effects.size() < b.cond_effects.size()) ? -1 : 1;
            }
            for (std::size_t i = 0; i < a.cond_effects.size(); ++i) {
                if (int c = cmp_ce(a.cond_effects[i], b.cond_effects[i]); c != 0) return c;
            }
            return 0;
        };
        auto hash_op_sig = [&](int oi, int skip_pre, int skip_add) noexcept -> std::uint64_t {
            const GroundOperator& op = task_.operators[static_cast<std::size_t>(oi)];
            std::uint64_t h = 0x243f6a8885a308d3ULL;
            h = mix64(h, cost_bits(op.cost));
            h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(op.extra_cond)));
            h = mix64(h, 0x1111111111111111ULL);
            for (int f : op.pos_pre) {
                if (f != skip_pre) h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
            }
            h = mix64(h, 0x2222222222222222ULL);
            for (int f : op.neg_pre) {
                h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
            }
            h = mix64(h, 0x3333333333333333ULL);
            for (int f : op.add_effects) {
                if (f != skip_add) h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
            }
            h = mix64(h, 0x4444444444444444ULL);
            for (int f : op.del_effects) {
                h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
            }
            h = mix64(h, 0x5555555555555555ULL ^ static_cast<std::uint64_t>(op.cond_effects.size()));
            for (const CondEffect& ce : op.cond_effects) {
                h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(ce.extra_cond)));
                for (int f : ce.pos_cond) h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
                h = mix64(h, 0x6666666666666666ULL);
                for (int f : ce.neg_cond) h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
                h = mix64(h, 0x7777777777777777ULL);
                for (int f : ce.adds) h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
                h = mix64(h, 0x8888888888888888ULL);
                for (int f : ce.dels) h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(f)));
                h = mix64(h, 0x9999999999999999ULL);
            }
            return h;
        };

        std::unordered_map<std::uint64_t, std::vector<int>> buckets;
        buckets.reserve(n_act * 2ULL + 8ULL);
        for (std::size_t ai = 0; ai < n_act; ++ai) {
            if ((ai & 255ULL) == 0ULL) guard_.check_periodic();
            const int f = active_facts[ai];
            const std::uint32_t pb = prod_off[ai];
            const std::uint32_t pe = prod_off[ai + 1ULL];
            if (pe - pb > 1U) {
                std::sort(prod_ops.begin() + static_cast<std::ptrdiff_t>(pb),
                          prod_ops.begin() + static_cast<std::ptrdiff_t>(pe),
                          [&](int oa, int ob) noexcept {
                              return cmp_op_sig(oa, -1, f, ob, -1, f) < 0;
                          });
            }
            const std::uint32_t cb = cons_off[ai];
            const std::uint32_t ce = cons_off[ai + 1ULL];
            if (ce - cb > 1U) {
                std::sort(cons_ops.begin() + static_cast<std::ptrdiff_t>(cb),
                          cons_ops.begin() + static_cast<std::ptrdiff_t>(ce),
                          [&](int oa, int ob) noexcept {
                              return cmp_op_sig(oa, f, -1, ob, f, -1) < 0;
                          });
            }
            std::uint64_t fh = 0x13198a2e03707344ULL;
            fh = mix64(fh, static_cast<std::uint64_t>(pe - pb));
            for (std::uint32_t k = pb; k < pe; ++k) {
                fh = mix64(fh, hash_op_sig(prod_ops[k], -1, f));
            }
            fh = mix64(fh, 0xa4093822299f31d0ULL ^ static_cast<std::uint64_t>(ce - cb));
            for (std::uint32_t k = cb; k < ce; ++k) {
                fh = mix64(fh, hash_op_sig(cons_ops[k], f, -1));
            }
            buckets[fh].push_back(static_cast<int>(ai));
        }

        auto facts_equal = [&](int ai1, int ai2) noexcept -> bool {
            const std::uint32_t pb1 = prod_off[static_cast<std::size_t>(ai1)];
            const std::uint32_t pe1 = prod_off[static_cast<std::size_t>(ai1) + 1ULL];
            const std::uint32_t pb2 = prod_off[static_cast<std::size_t>(ai2)];
            const std::uint32_t pe2 = prod_off[static_cast<std::size_t>(ai2) + 1ULL];
            if (pe1 - pb1 != pe2 - pb2) return false;

            const std::uint32_t cb1 = cons_off[static_cast<std::size_t>(ai1)];
            const std::uint32_t ce1 = cons_off[static_cast<std::size_t>(ai1) + 1ULL];
            const std::uint32_t cb2 = cons_off[static_cast<std::size_t>(ai2)];
            const std::uint32_t ce2 = cons_off[static_cast<std::size_t>(ai2) + 1ULL];
            if (ce1 - cb1 != ce2 - cb2) return false;

            const int f1 = active_facts[static_cast<std::size_t>(ai1)];
            const int f2 = active_facts[static_cast<std::size_t>(ai2)];
            for (std::uint32_t k = 0; k < pe1 - pb1; ++k) {
                if (cmp_op_sig(prod_ops[pb1 + k], -1, f1, prod_ops[pb2 + k], -1, f2) != 0) {
                    return false;
                }
            }
            for (std::uint32_t k = 0; k < ce1 - cb1; ++k) {
                if (cmp_op_sig(cons_ops[cb1 + k], f1, -1, cons_ops[cb2 + k], f2, -1) != 0) {
                    return false;
                }
            }
            return true;
        };

        std::vector<std::uint8_t> op_pruned(num_ops, 0);
        std::vector<std::uint8_t> op_claimed(num_ops, 0);
        std::size_t pruned_ops = 0;
        std::vector<std::vector<int>> classes_in_bucket;
        for (auto& [hval, bvec] : buckets) {
            (void)hval;
            if (bvec.size() < 2ULL) continue;
            guard_.check_periodic();
            std::sort(bvec.begin(), bvec.end(), [&](int a, int b) noexcept {
                return active_facts[static_cast<std::size_t>(a)] <
                       active_facts[static_cast<std::size_t>(b)];
            });
            classes_in_bucket.clear();
            for (int ai : bvec) {
                bool matched = false;
                const std::size_t max_cmp = std::min<std::size_t>(classes_in_bucket.size(), 32ULL);
                for (std::size_t ri = 0; ri < max_cmp; ++ri) {
                    if (facts_equal(classes_in_bucket[ri][0], ai)) {
                        classes_in_bucket[ri].push_back(ai);
                        matched = true;
                        break;
                    }
                }
                if (!matched) {
                    classes_in_bucket.push_back({ai});
                }
            }

            for (const auto& cls : classes_in_bucket) {
                if (cls.size() < 2ULL) continue;
                // Verify strict single-conduit-per-operator isolation across ALL committed classes:
                // every producer/consumer op of every f in cls must be distinct from ops claimed
                // by other classes AND distinct across members of cls itself!
                bool class_isolated = true;
                std::vector<int> touched_ops;
                for (int ai : cls) {
                    const std::uint32_t pb = prod_off[static_cast<std::size_t>(ai)];
                    const std::uint32_t pe = prod_off[static_cast<std::size_t>(ai) + 1ULL];
                    for (std::uint32_t k = pb; k < pe; ++k) {
                        const int oi = prod_ops[k];
                        if (op_claimed[static_cast<std::size_t>(oi)]) {
                            class_isolated = false;
                            break;
                        }
                        op_claimed[static_cast<std::size_t>(oi)] = 1;
                        touched_ops.push_back(oi);
                    }
                    if (!class_isolated) break;
                    const std::uint32_t cb = cons_off[static_cast<std::size_t>(ai)];
                    const std::uint32_t ce = cons_off[static_cast<std::size_t>(ai) + 1ULL];
                    for (std::uint32_t k = cb; k < ce; ++k) {
                        const int oi = cons_ops[k];
                        if (op_claimed[static_cast<std::size_t>(oi)]) {
                            class_isolated = false;
                            break;
                        }
                        op_claimed[static_cast<std::size_t>(oi)] = 1;
                        touched_ops.push_back(oi);
                    }
                    if (!class_isolated) break;
                }
                if (!class_isolated) {
                    for (int oi : touched_ops) op_claimed[static_cast<std::size_t>(oi)] = 0;
                    continue;
                }

                // Keep cls[0] (smallest fact ID) as representative; prune cls[1..m-1].
                for (std::size_t ci = 1; ci < cls.size(); ++ci) {
                    const int ai = cls[ci];
                    const int f = active_facts[static_cast<std::size_t>(ai)];
                    fact_is_reachable_[static_cast<std::size_t>(f)] = false;
                    const std::uint32_t pb = prod_off[static_cast<std::size_t>(ai)];
                    const std::uint32_t pe = prod_off[static_cast<std::size_t>(ai) + 1ULL];
                    for (std::uint32_t k = pb; k < pe; ++k) {
                        const std::size_t oi = static_cast<std::size_t>(prod_ops[k]);
                        if (!op_pruned[oi]) {
                            op_pruned[oi] = 1;
                            ++pruned_ops;
                        }
                    }
                    const std::uint32_t cb = cons_off[static_cast<std::size_t>(ai)];
                    const std::uint32_t ce = cons_off[static_cast<std::size_t>(ai) + 1ULL];
                    for (std::uint32_t k = cb; k < ce; ++k) {
                        const std::size_t oi = static_cast<std::size_t>(cons_ops[k]);
                        if (!op_pruned[oi]) {
                            op_pruned[oi] = 1;
                            ++pruned_ops;
                        }
                    }
                }
            }
        }

        if (pruned_ops == 0ULL) return;
        std::size_t wr = 0;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if (op_pruned[oi]) continue;
            if (wr != oi) task_.operators[wr] = std::move(task_.operators[oi]);
            ++wr;
        }
        task_.operators.resize(wr);
        compact_op_name_pool_if_large(num_ops);
    }

    // v30_ground: Structural transaction-lock zero-world-effect commit pruning.
    // Syntactically detects an exact 1-of-k (2 <= k <= 64) DAG transaction-lock variable V_lock
    // with initially true idle fact f_idle, partitions transient buffer facts B_tx by predicate
    // group, propagates exact per-group cardinality upper bounds max_true[p][g] across all
    // reachable phases in DAG topo order to disqualify leaked groups, computes pure-intermediate
    // phases T_pure, and prunes zero-world-effect commits p -> f_idle guaranteed to restore the
    // concrete state at non-negative cost.
    void prune_tx_lock_zero_world_commits() {
        const int nf = task_.num_facts;
        const std::size_t num_ops = task_.operators.size();
        if (!task_.strata_axioms.empty() || !domain_.derived_predicates.empty()) return;
        if (nf < 2 || num_ops < 1000ULL) return;
        const std::size_t nf_sz = static_cast<std::size_t>(nf);
        const double t0 = guard_.elapsed_sec();
        auto timed_out = [&]() -> bool { return (guard_.elapsed_sec() - t0) >= 0.25; };

        auto vec_contains = [](const std::vector<int>& v, int x) noexcept -> bool {
            return std::binary_search(v.begin(), v.end(), x);
        };

        std::vector<std::uint8_t> is_init(nf_sz, 0);
        for (int f : init_fluent_fact_ids_) {
            if (f >= 0 && f < nf) is_init[static_cast<std::size_t>(f)] = 1;
        }

        std::vector<std::uint8_t> in_ce_or_extra(nf_sz, 0);
        {
            std::vector<std::uint8_t> node_vis(task_.cond_nodes.size(), 0);
            std::vector<int> stk;
            auto mark_node = [&](int root) {
                if (root < 2 || static_cast<std::size_t>(root) >= task_.cond_nodes.size()) return;
                if (node_vis[static_cast<std::size_t>(root)]) return;
                node_vis[static_cast<std::size_t>(root)] = 1;
                stk.push_back(root);
                while (!stk.empty()) {
                    const int idx = stk.back();
                    stk.pop_back();
                    const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(idx)];
                    if (cn.kind == CondNode::Kind::Atom) {
                        if (cn.fact_id >= 0 && cn.fact_id < nf) {
                            in_ce_or_extra[static_cast<std::size_t>(cn.fact_id)] = 1;
                        }
                    } else {
                        for (int ch : cn.children) {
                            if (ch >= 2 && static_cast<std::size_t>(ch) < task_.cond_nodes.size() &&
                                !node_vis[static_cast<std::size_t>(ch)]) {
                                node_vis[static_cast<std::size_t>(ch)] = 1;
                                stk.push_back(ch);
                            }
                        }
                    }
                }
            };
            mark_node(task_.goal_extra_cond);
            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
                const GroundOperator& op = task_.operators[oi];
                if (op.pos_pre.empty()) return; // Every op must test either f_idle or a lock phase
                mark_node(op.extra_cond);
                for (const CondEffect& ce : op.cond_effects) {
                    mark_node(ce.extra_cond);
                    for (int f : ce.pos_cond) if (f >= 0 && f < nf) in_ce_or_extra[static_cast<std::size_t>(f)] = 1;
                    for (int f : ce.neg_cond) if (f >= 0 && f < nf) in_ce_or_extra[static_cast<std::size_t>(f)] = 1;
                    for (int f : ce.adds) if (f >= 0 && f < nf) in_ce_or_extra[static_cast<std::size_t>(f)] = 1;
                    for (int f : ce.dels) if (f >= 0 && f < nf) in_ce_or_extra[static_cast<std::size_t>(f)] = 1;
                }
            }
        }

        // Single-pass transition statistics per fact.
        std::vector<std::uint32_t> del_pre_cnt(nf_sz, 0);
        std::vector<std::uint32_t> add_new_cnt(nf_sz, 0);
        std::vector<std::uint32_t> prevail_cnt(nf_sz, 0);
        std::vector<std::uint8_t> del_no_pre(nf_sz, 0);

        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) {
                guard_.check_periodic();
                if (timed_out()) return;
            }
            const GroundOperator& op = task_.operators[oi];
            for (int f : op.pos_pre) {
                if (f >= 0 && f < nf && !vec_contains(op.del_effects, f) &&
                    !vec_contains(op.add_effects, f)) {
                    ++prevail_cnt[static_cast<std::size_t>(f)];
                }
            }
            for (int f : op.del_effects) {
                if (f < 0 || f >= nf) continue;
                if (vec_contains(op.add_effects, f)) continue;
                if (vec_contains(op.pos_pre, f)) {
                    ++del_pre_cnt[static_cast<std::size_t>(f)];
                } else {
                    del_no_pre[static_cast<std::size_t>(f)] = 1;
                }
            }
            for (int f : op.add_effects) {
                if (f >= 0 && f < nf && !vec_contains(op.pos_pre, f)) {
                    ++add_new_cnt[static_cast<std::size_t>(f)];
                }
            }
        }

        auto can_be_non_idle = [&](int f) noexcept -> bool {
            if (f < 0 || f >= nf) return false;
            const std::size_t uf = static_cast<std::size_t>(f);
            return !is_init[uf] && !in_ce_or_extra[uf] && !del_no_pre[uf] &&
                   prevail_cnt[uf] == 0U && del_pre_cnt[uf] > 0U && add_new_cnt[uf] > 0U;
        };

        // Any op lacking a candidate non-idle phase in (pos_pre ∩ (del_effects \ add_effects))
        // must have f_idle in pos_pre! Use the first such op (if any) to narrow f_idle seeds.
        int narrow_op = -1;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 8191ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            bool has_phase_del = false;
            for (int f : op.del_effects) {
                if (can_be_non_idle(f) && vec_contains(op.pos_pre, f) &&
                    !vec_contains(op.add_effects, f)) {
                    has_phase_del = true;
                    break;
                }
            }
            if (!has_phase_del) {
                narrow_op = static_cast<int>(oi);
                break;
            }
        }

        std::vector<int> idle_seeds;
        auto eligible_idle = [&](int f) noexcept -> bool {
            if (f < 0 || f >= nf) return false;
            const std::size_t uf = static_cast<std::size_t>(f);
            return is_init[uf] && !in_ce_or_extra[uf] && !del_no_pre[uf] &&
                   del_pre_cnt[uf] > 0U && add_new_cnt[uf] > 0U;
        };
        if (narrow_op >= 0) {
            for (int f : task_.operators[static_cast<std::size_t>(narrow_op)].pos_pre) {
                if (eligible_idle(f)) idle_seeds.push_back(f);
            }
        } else {
            for (int f : init_fluent_fact_ids_) {
                if (eligible_idle(f)) idle_seeds.push_back(f);
            }
        }
        if (idle_seeds.empty()) return;
        std::sort(idle_seeds.begin(), idle_seeds.end(), [&](int a, int b) noexcept {
            const std::uint64_t da =
                static_cast<std::uint64_t>(prevail_cnt[static_cast<std::size_t>(a)]) +
                static_cast<std::uint64_t>(del_pre_cnt[static_cast<std::size_t>(a)]);
            const std::uint64_t db =
                static_cast<std::uint64_t>(prevail_cnt[static_cast<std::size_t>(b)]) +
                static_cast<std::uint64_t>(del_pre_cnt[static_cast<std::size_t>(b)]);
            if (da != db) return da > db;
            return a < b;
        });
        if (idle_seeds.size() > 24ULL) idle_seeds.resize(24ULL);

        // Build del_op CSR only for facts that can appear in V_lock (idle seeds or non-idle cands).
        std::vector<std::uint8_t> track_del(nf_sz, 0);
        for (int f : idle_seeds) track_del[static_cast<std::size_t>(f)] = 1;
        for (int f = 0; f < nf; ++f) {
            if (can_be_non_idle(f)) track_del[static_cast<std::size_t>(f)] = 1;
        }
        std::vector<std::uint32_t> del_off(nf_sz + 1ULL, 0);
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            for (int f : op.del_effects) {
                if (f >= 0 && f < nf && track_del[static_cast<std::size_t>(f)] &&
                    !vec_contains(op.add_effects, f) && vec_contains(op.pos_pre, f)) {
                    ++del_off[static_cast<std::size_t>(f) + 1ULL];
                }
            }
        }
        for (std::size_t f = 0; f < nf_sz; ++f) del_off[f + 1ULL] += del_off[f];
        std::vector<int> del_dat(del_off.back(), 0);
        {
            std::vector<std::uint32_t> cur = del_off;
            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
                const GroundOperator& op = task_.operators[oi];
                for (int f : op.del_effects) {
                    if (f >= 0 && f < nf && track_del[static_cast<std::size_t>(f)] &&
                        !vec_contains(op.add_effects, f) && vec_contains(op.pos_pre, f)) {
                        del_dat[cur[static_cast<std::size_t>(f)]++] = static_cast<int>(oi);
                    }
                }
            }
        }

        // Grow and strictly verify a candidate exact 1-of-k (2 <= k <= 64) DAG lock V_lock.
        constexpr std::size_t kMaxLockSize = 64ULL;
        std::vector<int> in_v_st(nf_sz, 0);
        std::vector<int> forb_st(nf_sz, 0);
        std::vector<int> score_st(nf_sz, 0);
        std::vector<int> cover_cnt(nf_sz, 0);
        int grow_stamp = 0;
        int score_stamp = 0;

        std::vector<int> v_lock;
        std::vector<int> lock_idx(nf_sz, -1);
        std::vector<std::int8_t> op_lpre;
        std::vector<std::int8_t> op_lpost;
        std::vector<int> topo_order;
        std::vector<std::uint8_t> reach_from_idle;

        auto verify_lock_dag = [&](const std::vector<int>& cand_lock) -> bool {
            const int k = static_cast<int>(cand_lock.size());
            if (k < 2 || k > static_cast<int>(kMaxLockSize)) return false;
            const int f_idle = cand_lock[0];
            if (!is_init[static_cast<std::size_t>(f_idle)] ||
                in_ce_or_extra[static_cast<std::size_t>(f_idle)]) {
                return false;
            }
            for (int i = 1; i < k; ++i) {
                const int f = cand_lock[static_cast<std::size_t>(i)];
                if (is_init[static_cast<std::size_t>(f)] ||
                    in_ce_or_extra[static_cast<std::size_t>(f)]) {
                    return false;
                }
            }
            for (int i = 0; i < k; ++i) lock_idx[static_cast<std::size_t>(cand_lock[static_cast<std::size_t>(i)])] = i;

            op_lpre.assign(num_ops, -1);
            op_lpost.assign(num_ops, -1);
            std::array<std::uint64_t, 64> adj_mask{};
            std::array<std::uint64_t, 64> rev_mask{};
            bool ok = true;

            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                if ((oi & 8191ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (timed_out()) {
                        ok = false;
                        break;
                    }
                }
                const GroundOperator& op = task_.operators[oi];
                int pre_l = -1;
                int pre_cnt = 0;
                for (int f : op.pos_pre) {
                    if (f >= 0 && f < nf) {
                        const int li = lock_idx[static_cast<std::size_t>(f)];
                        if (li >= 0) {
                            pre_l = li;
                            ++pre_cnt;
                        }
                    }
                }
                if (pre_cnt != 1) {
                    ok = false;
                    break;
                }
                int add_l = -1;
                int add_cnt = 0;
                for (int f : op.add_effects) {
                    if (f >= 0 && f < nf) {
                        const int li = lock_idx[static_cast<std::size_t>(f)];
                        if (li >= 0) {
                            add_l = li;
                            ++add_cnt;
                        }
                    }
                }
                int del_l = -1;
                int del_cnt = 0;
                for (int f : op.del_effects) {
                    if (f >= 0 && f < nf) {
                        const int li = lock_idx[static_cast<std::size_t>(f)];
                        if (li >= 0) {
                            del_l = li;
                            ++del_cnt;
                        }
                    }
                }
                if (add_cnt == 0 && del_cnt == 0) {
                    if (pre_l != 0) {
                        ok = false;
                        break;
                    }
                    op_lpre[oi] = 0;
                    op_lpost[oi] = 0;
                } else if (add_cnt == 1 && del_cnt == 1 && del_l == pre_l && add_l != pre_l) {
                    op_lpre[oi] = static_cast<std::int8_t>(pre_l);
                    op_lpost[oi] = static_cast<std::int8_t>(add_l);
                    adj_mask[static_cast<std::size_t>(pre_l)] |= (1ULL << static_cast<unsigned>(add_l));
                    rev_mask[static_cast<std::size_t>(add_l)] |= (1ULL << static_cast<unsigned>(pre_l));
                } else {
                    ok = false;
                    break;
                }
            }

            if (ok) {
                // Kahn topological sort on non-idle phases {1..k-1} (must be a strict DAG).
                std::array<int, 64> indeg{};
                for (int u = 1; u < k; ++u) {
                    std::uint64_t m = adj_mask[static_cast<std::size_t>(u)] & ~1ULL;
                    while (m != 0ULL) {
                        const int v = std::countr_zero(m);
                        m &= (m - 1ULL);
                        ++indeg[static_cast<std::size_t>(v)];
                    }
                }
                topo_order.clear();
                for (int u = 1; u < k; ++u) {
                    if (indeg[static_cast<std::size_t>(u)] == 0) topo_order.push_back(u);
                }
                for (std::size_t qi = 0; qi < topo_order.size(); ++qi) {
                    const int u = topo_order[qi];
                    std::uint64_t m = adj_mask[static_cast<std::size_t>(u)] & ~1ULL;
                    while (m != 0ULL) {
                        const int v = std::countr_zero(m);
                        m &= (m - 1ULL);
                        if (--indeg[static_cast<std::size_t>(v)] == 0) {
                            topo_order.push_back(v);
                        }
                    }
                }
                if (static_cast<int>(topo_order.size()) != k - 1) {
                    ok = false;
                }
            }

            if (ok) {
                // Verify every non-idle phase reaches f_idle (0) in <= 24 steps.
                std::array<int, 64> dist_to_idle{};
                dist_to_idle.fill(-1);
                dist_to_idle[0] = 0;
                std::vector<int> q;
                q.reserve(static_cast<std::size_t>(k));
                q.push_back(0);
                for (std::size_t qi = 0; qi < q.size(); ++qi) {
                    const int v = q[qi];
                    const int dv = dist_to_idle[static_cast<std::size_t>(v)];
                    std::uint64_t m = rev_mask[static_cast<std::size_t>(v)];
                    while (m != 0ULL) {
                        const int u = std::countr_zero(m);
                        m &= (m - 1ULL);
                        if (dist_to_idle[static_cast<std::size_t>(u)] < 0) {
                            dist_to_idle[static_cast<std::size_t>(u)] = dv + 1;
                            q.push_back(u);
                        }
                    }
                }
                for (int u = 1; u < k; ++u) {
                    if (dist_to_idle[static_cast<std::size_t>(u)] < 1 ||
                        dist_to_idle[static_cast<std::size_t>(u)] > 24) {
                        ok = false;
                        break;
                    }
                }
            }

            if (ok) {
                reach_from_idle.assign(static_cast<std::size_t>(k), 0);
                reach_from_idle[0] = 1;
                std::vector<int> fq = {0};
                for (std::size_t qi = 0; qi < fq.size(); ++qi) {
                    std::uint64_t m = adj_mask[static_cast<std::size_t>(fq[qi])];
                    while (m != 0ULL) {
                        const int v = std::countr_zero(m);
                        m &= (m - 1ULL);
                        if (!reach_from_idle[static_cast<std::size_t>(v)]) {
                            reach_from_idle[static_cast<std::size_t>(v)] = 1;
                            fq.push_back(v);
                        }
                    }
                }
            } else {
                for (int f : cand_lock) lock_idx[static_cast<std::size_t>(f)] = -1;
            }
            return ok;
        };

        std::vector<int> forb_trail;
        forb_trail.reserve(std::min<std::size_t>(nf_sz, 4096ULL));

        for (int f_idle : idle_seeds) {
            if (timed_out()) return;
            ++grow_stamp;
            const int gst = grow_stamp;
            std::vector<int> C;
            C.reserve(kMaxLockSize);
            C.push_back(f_idle);
            in_v_st[static_cast<std::size_t>(f_idle)] = gst;
            forb_trail.clear();

            auto mark_forb = [&](int p) {
                if (p >= 0 && p < nf && forb_st[static_cast<std::size_t>(p)] != gst) {
                    forb_st[static_cast<std::size_t>(p)] = gst;
                    forb_trail.push_back(p);
                }
            };

            auto rollback_to = [&](std::size_t target_c, std::size_t target_forb) {
                for (std::size_t i = target_c; i < C.size(); ++i) {
                    in_v_st[static_cast<std::size_t>(C[i])] = 0;
                }
                C.resize(target_c);
                for (std::size_t i = target_forb; i < forb_trail.size(); ++i) {
                    forb_st[static_cast<std::size_t>(forb_trail[i])] = 0;
                }
                forb_trail.resize(target_forb);
            };

            auto add_phase = [&](int v) -> bool {
                if (in_v_st[static_cast<std::size_t>(v)] == gst) return true;
                if (C.size() >= kMaxLockSize) return false;
                in_v_st[static_cast<std::size_t>(v)] = gst;
                C.push_back(v);
                const std::uint32_t db = del_off[static_cast<std::size_t>(v)];
                const std::uint32_t de = del_off[static_cast<std::size_t>(v) + 1ULL];
                for (std::uint32_t di = db; di < de; ++di) {
                    if ((di & 4095U) == 0U) {
                        guard_.check_periodic();
                        if (timed_out()) return false;
                    }
                    const GroundOperator& dop =
                        task_.operators[static_cast<std::size_t>(del_dat[di])];
                    for (int p : dop.pos_pre) {
                        if (p >= 0 && p < nf && p != v) {
                            if (in_v_st[static_cast<std::size_t>(p)] == gst) {
                                return false;
                            }
                            mark_forb(p);
                        }
                    }
                }
                return true;
            };

            // Also forbid facts co-occurring in pos_pre of ops leaving f_idle.
            {
                const std::uint32_t db = del_off[static_cast<std::size_t>(f_idle)];
                const std::uint32_t de = del_off[static_cast<std::size_t>(f_idle) + 1ULL];
                for (std::uint32_t di = db; di < de; ++di) {
                    if ((di & 4095U) == 0U) {
                        guard_.check_periodic();
                        if (timed_out()) return;
                    }
                    const GroundOperator& dop =
                        task_.operators[static_cast<std::size_t>(del_dat[di])];
                    for (int p : dop.pos_pre) {
                        if (p >= 0 && p < nf && p != f_idle) {
                            mark_forb(p);
                        }
                    }
                }
            }

            constexpr int kMaxDfsLeaves = 16;
            constexpr std::size_t kMaxTieBranch = 4ULL;
            int leaf_attempts = 0;

            auto cand_less = [&](int a, int b) noexcept -> bool {
                const int aa = pred_arity_[static_cast<std::size_t>(
                    fact_id_to_atom_[static_cast<std::size_t>(a)].first)];
                const int ab = pred_arity_[static_cast<std::size_t>(
                    fact_id_to_atom_[static_cast<std::size_t>(b)].first)];
                if (aa != ab) return aa < ab;
                const std::uint32_t da = del_pre_cnt[static_cast<std::size_t>(a)];
                const std::uint32_t db = del_pre_cnt[static_cast<std::size_t>(b)];
                if (da != db) return da < db;
                return a < b;
            };

            auto dfs_grow = [&](auto&& self, std::size_t qi, std::vector<int> ambig_ops) -> bool {
                guard_.check_periodic();
                if (timed_out() || leaf_attempts >= kMaxDfsLeaves) return false;

                const std::size_t saved_c_sz = C.size();
                const std::size_t saved_forb_sz = forb_trail.size();
                bool ok = true;

                while (ok) {
                    while (qi < C.size() && ok) {
                        if (C.size() > kMaxLockSize || timed_out()) {
                            ok = false;
                            break;
                        }
                        const int u = C[qi++];
                        const std::uint32_t db = del_off[static_cast<std::size_t>(u)];
                        const std::uint32_t de = del_off[static_cast<std::size_t>(u) + 1ULL];
                        for (std::uint32_t di = db; di < de; ++di) {
                            if ((di & 4095U) == 0U) {
                                guard_.check_periodic();
                                if (timed_out()) {
                                    ok = false;
                                    break;
                                }
                            }
                            const int oi = del_dat[di];
                            const GroundOperator& op =
                                task_.operators[static_cast<std::size_t>(oi)];
                            int c_adds = 0;
                            int cand_cnt = 0;
                            int single_cand = -1;
                            for (int a : op.add_effects) {
                                if (a < 0 || a >= nf) continue;
                                if (in_v_st[static_cast<std::size_t>(a)] == gst) {
                                    ++c_adds;
                                } else if (can_be_non_idle(a) &&
                                           forb_st[static_cast<std::size_t>(a)] != gst &&
                                           !vec_contains(op.pos_pre, a)) {
                                    ++cand_cnt;
                                    single_cand = a;
                                }
                            }
                            if (c_adds >= 2) {
                                ok = false;
                                break;
                            }
                            if (c_adds == 1) continue;
                            if (cand_cnt == 0) {
                                ok = false;
                                break;
                            }
                            if (cand_cnt == 1) {
                                if (!add_phase(single_cand)) {
                                    ok = false;
                                    break;
                                }
                                for (int a : op.add_effects) {
                                    if (a >= 0 && a < nf && a != single_cand) {
                                        mark_forb(a);
                                    }
                                }
                            } else {
                                ambig_ops.push_back(oi);
                            }
                        }
                    }
                    if (!ok || ambig_ops.empty()) break;

                    std::vector<int> still_ambig;
                    still_ambig.reserve(ambig_ops.size());
                    bool forced = false;
                    for (std::size_t ai = 0; ai < ambig_ops.size(); ++ai) {
                        if ((ai & 4095ULL) == 0ULL) {
                            guard_.check_periodic();
                            if (timed_out()) {
                                ok = false;
                                break;
                            }
                        }
                        const int oi = ambig_ops[ai];
                        const GroundOperator& op = task_.operators[static_cast<std::size_t>(oi)];
                        int c_adds = 0;
                        int cand_cnt = 0;
                        int single_cand = -1;
                        for (int a : op.add_effects) {
                            if (a < 0 || a >= nf) continue;
                            if (in_v_st[static_cast<std::size_t>(a)] == gst) {
                                ++c_adds;
                            } else if (can_be_non_idle(a) &&
                                       forb_st[static_cast<std::size_t>(a)] != gst &&
                                       !vec_contains(op.pos_pre, a)) {
                                ++cand_cnt;
                                single_cand = a;
                            }
                        }
                        if (c_adds >= 2) {
                            ok = false;
                            break;
                        }
                        if (c_adds == 1) continue;
                        if (cand_cnt == 0) {
                            ok = false;
                            break;
                        }
                        if (cand_cnt == 1) {
                            if (!add_phase(single_cand)) {
                                ok = false;
                                break;
                            }
                            for (int a : op.add_effects) {
                                if (a >= 0 && a < nf && a != single_cand) {
                                    mark_forb(a);
                                }
                            }
                            forced = true;
                        } else {
                            still_ambig.push_back(oi);
                        }
                    }
                    ambig_ops.swap(still_ambig);
                    if (!ok) break;
                    if (forced || ambig_ops.empty()) continue;

                    ++score_stamp;
                    const int sst = score_stamp;
                    std::vector<int> scored;
                    for (std::size_t ai = 0; ai < ambig_ops.size(); ++ai) {
                        if ((ai & 4095ULL) == 0ULL) {
                            guard_.check_periodic();
                            if (timed_out()) {
                                ok = false;
                                break;
                            }
                        }
                        const GroundOperator& op =
                            task_.operators[static_cast<std::size_t>(ambig_ops[ai])];
                        for (int a : op.add_effects) {
                            if (a < 0 || a >= nf) continue;
                            if (in_v_st[static_cast<std::size_t>(a)] == gst ||
                                forb_st[static_cast<std::size_t>(a)] == gst ||
                                !can_be_non_idle(a) || vec_contains(op.pos_pre, a)) {
                                continue;
                            }
                            if (score_st[static_cast<std::size_t>(a)] != sst) {
                                score_st[static_cast<std::size_t>(a)] = sst;
                                cover_cnt[static_cast<std::size_t>(a)] = 1;
                                scored.push_back(a);
                            } else {
                                ++cover_cnt[static_cast<std::size_t>(a)];
                            }
                        }
                    }
                    if (!ok || scored.empty()) {
                        ok = false;
                        break;
                    }
                    int best_cov = -1;
                    for (int v : scored) {
                        const int cov = cover_cnt[static_cast<std::size_t>(v)];
                        if (cov > best_cov) best_cov = cov;
                    }
                    std::vector<int> tied;
                    for (int v : scored) {
                        if (cover_cnt[static_cast<std::size_t>(v)] == best_cov) {
                            tied.push_back(v);
                        }
                    }
                    std::sort(tied.begin(), tied.end(), cand_less);
                    if (tied.size() > kMaxTieBranch) {
                        tied.resize(kMaxTieBranch);
                    }

                    const std::size_t br_c_sz = C.size();
                    const std::size_t br_forb_sz = forb_trail.size();
                    for (int cand_v : tied) {
                        if (timed_out() || leaf_attempts >= kMaxDfsLeaves) break;
                        bool branch_ok = add_phase(cand_v);
                        if (branch_ok) {
                            for (int oi : ambig_ops) {
                                const GroundOperator& op =
                                    task_.operators[static_cast<std::size_t>(oi)];
                                if (vec_contains(op.add_effects, cand_v)) {
                                    for (int a : op.add_effects) {
                                        if (a >= 0 && a < nf && a != cand_v) {
                                            mark_forb(a);
                                        }
                                    }
                                }
                            }
                            if (self(self, qi, ambig_ops)) {
                                return true;
                            }
                        } else {
                            ++leaf_attempts;
                        }
                        rollback_to(br_c_sz, br_forb_sz);
                    }
                    rollback_to(saved_c_sz, saved_forb_sz);
                    return false;
                }

                ++leaf_attempts;
                if (ok && C.size() >= 2ULL && C.size() <= kMaxLockSize && verify_lock_dag(C)) {
                    v_lock = C;
                    return true;
                }
                rollback_to(saved_c_sz, saved_forb_sz);
                return false;
            };

            if (dfs_grow(dfs_grow, 0ULL, {})) {
                break;
            }
        }

        if (v_lock.empty()) return;
        const int k = static_cast<int>(v_lock.size());
        const int f_idle = v_lock[0];

        // Identify transient buffer facts B_tx.
        std::vector<std::uint8_t> is_buf(nf_sz, 0);
        for (int f = 0; f < nf; ++f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (lock_idx[uf] >= 0 || is_init[uf] || in_ce_or_extra[uf]) continue;
            is_buf[uf] = 1;
        }
        for (int f : task_.goal_pos) if (f >= 0 && f < nf) is_buf[static_cast<std::size_t>(f)] = 0;
        for (int f : task_.goal_neg) if (f >= 0 && f < nf) is_buf[static_cast<std::size_t>(f)] = 0;

        std::vector<std::uint8_t> added_in_tx(nf_sz, 0);
        std::vector<std::vector<int>> in_ops(static_cast<std::size_t>(k));
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const int lp = op_lpre[oi];
            const int lq = op_lpost[oi];
            const GroundOperator& op = task_.operators[oi];
            if (lp == 0 && lq == 0) {
                for (int f : op.pos_pre) if (f >= 0 && f < nf) is_buf[static_cast<std::size_t>(f)] = 0;
                for (int f : op.add_effects) if (f >= 0 && f < nf) is_buf[static_cast<std::size_t>(f)] = 0;
            } else if (lq == 0) {
                for (int f : op.add_effects) if (f >= 0 && f < nf) is_buf[static_cast<std::size_t>(f)] = 0;
            } else {
                in_ops[static_cast<std::size_t>(lq)].push_back(static_cast<int>(oi));
                for (int f : op.add_effects) {
                    if (f >= 0 && f < nf && is_buf[static_cast<std::size_t>(f)]) {
                        added_in_tx[static_cast<std::size_t>(f)] = 1;
                    }
                }
            }
        }

        // Partition candidate B_tx facts into disjoint groups G_0..G_{M-1} by predicate ID.
        std::vector<int> pred_to_grp(pred_arity_.size(), -1);
        std::vector<int> buf_grp(nf_sz, -1);
        std::vector<int> group_size;
        for (int f = 0; f < nf; ++f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (is_buf[uf] && added_in_tx[uf]) {
                const int pid = fact_id_to_atom_[uf].first;
                int g = pred_to_grp[static_cast<std::size_t>(pid)];
                if (g < 0) {
                    g = static_cast<int>(group_size.size());
                    pred_to_grp[static_cast<std::size_t>(pid)] = g;
                    group_size.push_back(0);
                }
                buf_grp[uf] = g;
                ++group_size[static_cast<std::size_t>(g)];
            } else {
                is_buf[uf] = 0;
            }
        }

        const int M = static_cast<int>(group_size.size());
        const std::size_t M_sz = static_cast<std::size_t>(M);
        std::vector<int> max_true;
        std::vector<std::vector<int>> active_groups(static_cast<std::size_t>(k));
        std::vector<std::uint8_t> group_leaked(M_sz, 0);

        std::vector<std::uint64_t> grp_stamp(M_sz, 0ULL);
        std::vector<int> d_pre(M_sz, 0);
        std::vector<int> d_any(M_sz, 0);
        std::vector<int> a_new(M_sz, 0);
        std::vector<int> touched_add_groups;
        std::uint64_t op_stamp = 0ULL;

        if (M > 0) {
            const std::size_t mat_sz = static_cast<std::size_t>(k) * M_sz;
            if (mat_sz > (4ULL << 20)) return; // <= 16 MiB cap
            max_true.assign(mat_sz, 0);

            auto mt_at = [&](int phase, int g) noexcept -> int& {
                return max_true[static_cast<std::size_t>(phase) * M_sz +
                                static_cast<std::size_t>(g)];
            };

            // Propagate exact upper bound max_true[p][g] on |s_p ∩ G_g| over ALL reachable phases p
            // in DAG topo_order starting from max_true[0][g] = 0.
            std::size_t dag_steps = 0;
            for (int p : topo_order) {
                if (!reach_from_idle[static_cast<std::size_t>(p)]) continue;
                for (int oi : in_ops[static_cast<std::size_t>(p)]) {
                    if ((++dag_steps & 4095ULL) == 0ULL) {
                        guard_.check_periodic();
                        if (timed_out()) return;
                    }
                    const int u = op_lpre[static_cast<std::size_t>(oi)];
                    if (!reach_from_idle[static_cast<std::size_t>(u)]) continue;
                    const GroundOperator& op = task_.operators[static_cast<std::size_t>(oi)];

                    for (const CondEffect& ce : op.cond_effects) {
                        for (int f : ce.adds) {
                            if (f >= 0 && f < nf) {
                                const int g = buf_grp[static_cast<std::size_t>(f)];
                                if (g >= 0) group_leaked[static_cast<std::size_t>(g)] = 1;
                            }
                        }
                    }

                    ++op_stamp;
                    touched_add_groups.clear();
                    for (int f : op.del_effects) {
                        if (f < 0 || f >= nf) continue;
                        const int g = buf_grp[static_cast<std::size_t>(f)];
                        if (g < 0 || vec_contains(op.add_effects, f)) continue;
                        const std::size_t ug = static_cast<std::size_t>(g);
                        if (grp_stamp[ug] != op_stamp) {
                            grp_stamp[ug] = op_stamp;
                            d_pre[ug] = 0;
                            d_any[ug] = 0;
                            a_new[ug] = 0;
                        }
                        ++d_any[ug];
                        if (vec_contains(op.pos_pre, f)) ++d_pre[ug];
                    }
                    for (int f : op.add_effects) {
                        if (f < 0 || f >= nf) continue;
                        const int g = buf_grp[static_cast<std::size_t>(f)];
                        if (g < 0 || vec_contains(op.pos_pre, f)) continue;
                        const std::size_t ug = static_cast<std::size_t>(g);
                        if (grp_stamp[ug] != op_stamp) {
                            grp_stamp[ug] = op_stamp;
                            d_pre[ug] = 0;
                            d_any[ug] = 0;
                            a_new[ug] = 0;
                        }
                        if (a_new[ug] == 0) touched_add_groups.push_back(g);
                        ++a_new[ug];
                    }

                    for (int g : active_groups[static_cast<std::size_t>(u)]) {
                        const std::size_t ug = static_cast<std::size_t>(g);
                        const int dp = (grp_stamp[ug] == op_stamp) ? d_pre[ug] : 0;
                        const int da = (grp_stamp[ug] == op_stamp) ? d_any[ug] : 0;
                        const int an = (grp_stamp[ug] == op_stamp) ? a_new[ug] : 0;
                        const int rem = (da == group_size[ug])
                                            ? 0
                                            : std::max(0, mt_at(u, g) - dp);
                        const int val = std::min(group_size[ug], rem + an);
                        int& dst = mt_at(p, g);
                        if (val > dst) {
                            if (dst == 0) active_groups[static_cast<std::size_t>(p)].push_back(g);
                            dst = val;
                        }
                    }
                    for (int g : touched_add_groups) {
                        if (mt_at(u, g) > 0) continue;
                        const std::size_t ug = static_cast<std::size_t>(g);
                        const int val = std::min(group_size[ug], a_new[ug]);
                        int& dst = mt_at(p, g);
                        if (val > dst) {
                            if (dst == 0) active_groups[static_cast<std::size_t>(p)].push_back(g);
                            dst = val;
                        }
                    }
                }
            }

            // Across ALL reachable commits op : u -> 0 (including world-effect and CE commits),
            // mark group_leaked[g] = 1 if any commit can leave a fact in G_g true at f_idle.
            for (std::size_t oi = 0; oi < num_ops; ++oi) {
                if ((oi & 4095ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (timed_out()) return;
                }
                const int u = op_lpre[oi];
                const int v = op_lpost[oi];
                if (v != 0 || !reach_from_idle[static_cast<std::size_t>(u)]) continue;
                const GroundOperator& op = task_.operators[oi];

                for (const CondEffect& ce : op.cond_effects) {
                    for (int f : ce.adds) {
                        if (f >= 0 && f < nf) {
                            const int g = buf_grp[static_cast<std::size_t>(f)];
                            if (g >= 0) group_leaked[static_cast<std::size_t>(g)] = 1;
                        }
                    }
                }
                if (u <= 0) continue;
                if (active_groups[static_cast<std::size_t>(u)].empty()) continue;

                ++op_stamp;
                for (int f : op.del_effects) {
                    if (f < 0 || f >= nf) continue;
                    const int g = buf_grp[static_cast<std::size_t>(f)];
                    if (g < 0 || vec_contains(op.add_effects, f)) continue;
                    const std::size_t ug = static_cast<std::size_t>(g);
                    if (grp_stamp[ug] != op_stamp) {
                        grp_stamp[ug] = op_stamp;
                        d_pre[ug] = 0;
                        d_any[ug] = 0;
                    }
                    ++d_any[ug];
                    if (vec_contains(op.pos_pre, f)) ++d_pre[ug];
                }
                for (int g : active_groups[static_cast<std::size_t>(u)]) {
                    const std::size_t ug = static_cast<std::size_t>(g);
                    if (group_leaked[ug]) continue;
                    const int dp = (grp_stamp[ug] == op_stamp) ? d_pre[ug] : 0;
                    const int da = (grp_stamp[ug] == op_stamp) ? d_any[ug] : 0;
                    const int rem = (da == group_size[ug])
                                        ? 0
                                        : std::max(0, mt_at(u, g) - dp);
                    if (rem > 0) {
                        group_leaked[ug] = 1;
                    }
                }
            }

            // Disqualify leaked groups from B_tx: every remaining clean group g satisfies
            // s ∩ G_g == empty in every reachable f_idle state.
            for (int f = 0; f < nf; ++f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                const int g = buf_grp[uf];
                if (g >= 0 && group_leaked[static_cast<std::size_t>(g)]) {
                    is_buf[uf] = 0;
                }
            }
        }

        // Recompute pure-intermediate phases T_pure using clean B_tx.
        std::vector<std::uint8_t> is_pure(static_cast<std::size_t>(k), 0);
        is_pure[0] = 1;
        std::size_t pure_steps = 0;
        for (int p : topo_order) {
            if (!reach_from_idle[static_cast<std::size_t>(p)]) continue;
            bool pure_p = true;
            for (int oi : in_ops[static_cast<std::size_t>(p)]) {
                if ((++pure_steps & 4095ULL) == 0ULL) {
                    guard_.check_periodic();
                    if (timed_out()) return;
                }
                const int u = op_lpre[static_cast<std::size_t>(oi)];
                if (!reach_from_idle[static_cast<std::size_t>(u)]) continue;
                const GroundOperator& op = task_.operators[static_cast<std::size_t>(oi)];
                if (!is_pure[static_cast<std::size_t>(u)] || op.cost < 0.0 ||
                    !op.cond_effects.empty()) {
                    pure_p = false;
                    break;
                }
                for (int f : op.add_effects) {
                    if (f < 0 || f >= nf ||
                        (lock_idx[static_cast<std::size_t>(f)] < 0 &&
                         !is_buf[static_cast<std::size_t>(f)])) {
                        pure_p = false;
                        break;
                    }
                }
                if (!pure_p) break;
                for (int f : op.del_effects) {
                    if (f < 0 || f >= nf ||
                        (lock_idx[static_cast<std::size_t>(f)] < 0 &&
                         !is_buf[static_cast<std::size_t>(f)])) {
                        pure_p = false;
                        break;
                    }
                }
                if (!pure_p) break;
            }
            if (pure_p) {
                is_pure[static_cast<std::size_t>(p)] = 1;
            }
        }

        // Prune zero-world-effect commit operators p -> f_idle guaranteed to restore concrete state.
        std::vector<std::uint8_t> op_pruned(num_ops, 0);
        std::size_t pruned_cnt = 0;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) {
                guard_.check_periodic();
                if (timed_out()) return;
            }
            const int p = op_lpre[oi];
            if (p <= 0 || op_lpost[oi] != 0) continue;
            if (!is_pure[static_cast<std::size_t>(p)]) continue;
            const GroundOperator& op = task_.operators[oi];
            if (op.cost < 0.0 || !op.cond_effects.empty()) continue;
            if (op.extra_cond >= 0 && op.extra_cond != NODE_TRUE) continue;
            if (op.add_effects.size() != 1ULL || op.add_effects[0] != f_idle) continue;

            bool dels_ok = true;
            ++op_stamp;
            for (int f : op.del_effects) {
                if (f < 0 || f >= nf ||
                    (lock_idx[static_cast<std::size_t>(f)] < 0 &&
                     !is_buf[static_cast<std::size_t>(f)])) {
                    dels_ok = false;
                    break;
                }
                if (M > 0) {
                    const int g = buf_grp[static_cast<std::size_t>(f)];
                    if (g >= 0) {
                        const std::size_t ug = static_cast<std::size_t>(g);
                        if (grp_stamp[ug] != op_stamp) {
                            grp_stamp[ug] = op_stamp;
                            d_pre[ug] = 0;
                            d_any[ug] = 0;
                        }
                        ++d_any[ug];
                        if (vec_contains(op.pos_pre, f)) ++d_pre[ug];
                    }
                }
            }
            if (!dels_ok) continue;

            bool clears_all = true;
            if (M > 0) {
                for (int g : active_groups[static_cast<std::size_t>(p)]) {
                    const std::size_t ug = static_cast<std::size_t>(g);
                    const int mt = max_true[static_cast<std::size_t>(p) * M_sz + ug];
                    if (mt <= 0) continue;
                    if (group_leaked[ug]) {
                        clears_all = false;
                        break;
                    }
                    const int dp = (grp_stamp[ug] == op_stamp) ? d_pre[ug] : 0;
                    const int da = (grp_stamp[ug] == op_stamp) ? d_any[ug] : 0;
                    if (da != group_size[ug] && dp < mt) {
                        clears_all = false;
                        break;
                    }
                }
            }
            if (clears_all) {
                op_pruned[oi] = 1;
                ++pruned_cnt;
            }
        }

        if (pruned_cnt == 0ULL) return;
        std::size_t wr = 0;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if (op_pruned[oi]) continue;
            if (wr != oi) task_.operators[wr] = std::move(task_.operators[oi]);
            ++wr;
        }
        task_.operators.resize(wr);
        compact_op_name_pool_if_large(num_ops);
    }

    // Sound linear-time dual-polarity backward relevance closure over all facts,
    // operators, conditional effects, CondNode trees, and stratified axioms.
    void prune_irrelevant_operators_and_facts() {
        const int nf = task_.num_facts;
        const std::size_t num_ops = task_.operators.size();
        if (nf <= 0 || num_ops == 0) return;

        // Pre-count CEs and enforce memory cap before allocating flat CSR tables.
        std::vector<std::uint32_t> op_ce_off(num_ops + 1, 0);
        std::size_t total_ces = 0;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            op_ce_off[oi] = static_cast<std::uint32_t>(total_ces);
            total_ces += task_.operators[oi].cond_effects.size();
            if (total_ces > 2000000ULL) {
                return;
            }
        }
        op_ce_off[num_ops] = static_cast<std::uint32_t>(total_ces);

        const std::size_t nf_sz = static_cast<std::size_t>(nf);

        // Pass 1: count CSR degrees for unconditional adds/dels and CE adds/dels.
        std::vector<std::size_t> add_op_off(nf_sz + 1, 0);
        std::vector<std::size_t> del_op_off(nf_sz + 1, 0);
        std::vector<std::size_t> ce_add_off;
        std::vector<std::size_t> ce_del_off;
        if (total_ces > 0) {
            ce_add_off.assign(nf_sz + 1, 0);
            ce_del_off.assign(nf_sz + 1, 0);
        }

        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            for (int f : op.add_effects) {
                if (f >= 0 && f < nf) ++add_op_off[static_cast<std::size_t>(f) + 1];
            }
            for (int f : op.del_effects) {
                if (f >= 0 && f < nf) ++del_op_off[static_cast<std::size_t>(f) + 1];
            }
            if (total_ces > 0) {
                for (const CondEffect& ce : op.cond_effects) {
                    for (int f : ce.adds) {
                        if (f >= 0 && f < nf) ++ce_add_off[static_cast<std::size_t>(f) + 1];
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < nf) ++ce_del_off[static_cast<std::size_t>(f) + 1];
                    }
                }
            }
        }

        for (std::size_t f = 0; f < nf_sz; ++f) {
            add_op_off[f + 1] += add_op_off[f];
            del_op_off[f + 1] += del_op_off[f];
        }
        std::vector<int> add_op_data(add_op_off.back(), 0);
        std::vector<int> del_op_data(del_op_off.back(), 0);
        std::vector<std::size_t> add_op_cur = add_op_off;
        std::vector<std::size_t> del_op_cur = del_op_off;

        std::vector<int> ce_op;
        std::vector<int> ce_add_data;
        std::vector<int> ce_del_data;
        std::vector<std::size_t> ce_add_cur;
        std::vector<std::size_t> ce_del_cur;
        if (total_ces > 0) {
            for (std::size_t f = 0; f < nf_sz; ++f) {
                ce_add_off[f + 1] += ce_add_off[f];
                ce_del_off[f + 1] += ce_del_off[f];
            }
            ce_op.resize(total_ces, 0);
            ce_add_data.resize(ce_add_off.back(), 0);
            ce_del_data.resize(ce_del_off.back(), 0);
            ce_add_cur = ce_add_off;
            ce_del_cur = ce_del_off;
        }

        // Pass 2: populate CSR arrays.
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const int op_idx = static_cast<int>(oi);
            const GroundOperator& op = task_.operators[oi];
            for (int f : op.add_effects) {
                if (f >= 0 && f < nf) {
                    add_op_data[add_op_cur[static_cast<std::size_t>(f)]++] = op_idx;
                }
            }
            for (int f : op.del_effects) {
                if (f >= 0 && f < nf) {
                    del_op_data[del_op_cur[static_cast<std::size_t>(f)]++] = op_idx;
                }
            }
            if (total_ces > 0 && !op.cond_effects.empty()) {
                const std::uint32_t base_ce = op_ce_off[oi];
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const int flat_ce = static_cast<int>(base_ce + ci);
                    ce_op[static_cast<std::size_t>(flat_ce)] = op_idx;
                    const CondEffect& ce = op.cond_effects[ci];
                    for (int f : ce.adds) {
                        if (f >= 0 && f < nf) {
                            ce_add_data[ce_add_cur[static_cast<std::size_t>(f)]++] = flat_ce;
                        }
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < nf) {
                            ce_del_data[ce_del_cur[static_cast<std::size_t>(f)]++] = flat_ce;
                        }
                    }
                }
            }
        }
        decltype(add_op_cur)().swap(add_op_cur);
        decltype(del_op_cur)().swap(del_op_cur);
        decltype(ce_add_cur)().swap(ce_add_cur);
        decltype(ce_del_cur)().swap(ce_del_cur);

        // Index derived rules by head fact ID using flat CSR if axioms exist.
        bool has_axioms = false;
        for (const auto& stratum : task_.strata_axioms) {
            if (!stratum.empty()) {
                has_axioms = true;
                break;
            }
        }
        std::vector<std::size_t> ax_head_off;
        std::vector<std::pair<int, int>> ax_head_data;
        if (has_axioms) {
            ax_head_off.assign(nf_sz + 1, 0);
            for (std::size_t s = 0; s < task_.strata_axioms.size(); ++s) {
                for (const Axiom& ax : task_.strata_axioms[s]) {
                    const int hf = ax.head_fact_id;
                    if (hf >= 0 && hf < nf) ++ax_head_off[static_cast<std::size_t>(hf) + 1];
                }
            }
            for (std::size_t f = 0; f < nf_sz; ++f) {
                ax_head_off[f + 1] += ax_head_off[f];
            }
            ax_head_data.resize(ax_head_off.back());
            std::vector<std::size_t> ax_cur = ax_head_off;
            for (std::size_t s = 0; s < task_.strata_axioms.size(); ++s) {
                for (std::size_t i = 0; i < task_.strata_axioms[s].size(); ++i) {
                    const int hf = task_.strata_axioms[s][i].head_fact_id;
                    if (hf >= 0 && hf < nf) {
                        ax_head_data[ax_cur[static_cast<std::size_t>(hf)]++] =
                            {static_cast<int>(s), static_cast<int>(i)};
                    }
                }
            }
        }

        std::vector<std::uint8_t> rel_pos(nf_sz, 0);
        std::vector<std::uint8_t> rel_neg(nf_sz, 0);
        std::vector<int> q_pos;
        std::vector<int> q_neg;
        q_pos.reserve(std::min<std::size_t>(nf_sz, 1024ULL));
        q_neg.reserve(std::min<std::size_t>(nf_sz, 1024ULL));

        auto mark_pos = [&](int f) {
            if (f >= 0 && f < nf && !rel_pos[static_cast<std::size_t>(f)]) {
                rel_pos[static_cast<std::size_t>(f)] = 1;
                q_pos.push_back(f);
            }
        };
        auto mark_neg = [&](int f) {
            if (f >= 0 && f < nf && !rel_neg[static_cast<std::size_t>(f)]) {
                rel_neg[static_cast<std::size_t>(f)] = 1;
                q_neg.push_back(f);
            }
        };

        const std::size_t num_nodes = task_.cond_nodes.size();
        std::vector<std::uint8_t> visited_node_pol(num_nodes, 0);
        std::vector<std::pair<int, bool>> node_stack;
        auto mark_cond_node = [&](int root_node, bool want_true) {
            if (root_node < 0 || static_cast<std::size_t>(root_node) >= num_nodes) return;
            const std::uint8_t init_bit = want_true ? 1U : 2U;
            if (visited_node_pol[static_cast<std::size_t>(root_node)] & init_bit) return;
            visited_node_pol[static_cast<std::size_t>(root_node)] |= init_bit;
            node_stack.emplace_back(root_node, want_true);

            while (!node_stack.empty()) {
                const auto [nid, wt] = node_stack.back();
                node_stack.pop_back();
                const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(nid)];
                switch (cn.kind) {
                    case CondNode::Kind::True:
                    case CondNode::Kind::False:
                        break;
                    case CondNode::Kind::Atom:
                        if (wt) mark_pos(cn.fact_id);
                        else mark_neg(cn.fact_id);
                        break;
                    case CondNode::Kind::Not: {
                        const bool nwt = !wt;
                        const std::uint8_t nbit = nwt ? 1U : 2U;
                        for (int ch : cn.children) {
                            if (ch >= 0 && static_cast<std::size_t>(ch) < num_nodes &&
                                !(visited_node_pol[static_cast<std::size_t>(ch)] & nbit)) {
                                visited_node_pol[static_cast<std::size_t>(ch)] |= nbit;
                                node_stack.emplace_back(ch, nwt);
                            }
                        }
                        break;
                    }
                    case CondNode::Kind::And:
                    case CondNode::Kind::Or: {
                        const std::uint8_t cbit = wt ? 1U : 2U;
                        for (int ch : cn.children) {
                            if (ch >= 0 && static_cast<std::size_t>(ch) < num_nodes &&
                                !(visited_node_pol[static_cast<std::size_t>(ch)] & cbit)) {
                                visited_node_pol[static_cast<std::size_t>(ch)] |= cbit;
                                node_stack.emplace_back(ch, wt);
                            }
                        }
                        break;
                    }
                }
            }
        };

        // Seed from goal.
        for (int f : task_.goal_pos) mark_pos(f);
        for (int f : task_.goal_neg) mark_neg(f);
        if (task_.goal_extra_cond >= 0) {
            mark_cond_node(task_.goal_extra_cond, true);
        }

        std::vector<std::uint8_t> op_rel(num_ops, 0);
        // Bit 1 = helpful/kept, bit 2 = harmful/kept.
        std::vector<std::uint8_t> ce_state(total_ces, 0);

        auto activate_ce_harmful = [&](int flat_ce) {
            const std::size_t ufce = static_cast<std::size_t>(flat_ce);
            if (ce_state[ufce] & 2U) return;
            ce_state[ufce] |= 2U;
            const int op_idx = ce_op[ufce];
            const std::size_t local_ce =
                static_cast<std::size_t>(flat_ce) -
                static_cast<std::size_t>(op_ce_off[static_cast<std::size_t>(op_idx)]);
            const CondEffect& ce =
                task_.operators[static_cast<std::size_t>(op_idx)].cond_effects[local_ce];
            for (int pf : ce.pos_cond) mark_neg(pf);
            for (int nf2 : ce.neg_cond) mark_pos(nf2);
            if (ce.extra_cond >= 0) mark_cond_node(ce.extra_cond, false);
        };

        auto activate_op = [&](int op_idx) {
            const std::size_t uoi = static_cast<std::size_t>(op_idx);
            if (op_rel[uoi]) return;
            op_rel[uoi] = 1;
            const GroundOperator& op = task_.operators[uoi];
            for (int pf : op.pos_pre) mark_pos(pf);
            for (int nf2 : op.neg_pre) mark_neg(nf2);
            if (op.extra_cond >= 0) mark_cond_node(op.extra_cond, true);
            if (total_ces > 0 && !op.cond_effects.empty()) {
                const std::uint32_t base_ce = op_ce_off[uoi];
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const CondEffect& ce = op.cond_effects[ci];
                    bool is_harm = false;
                    for (int df : ce.dels) {
                        if (df >= 0 && df < nf && rel_pos[static_cast<std::size_t>(df)]) {
                            is_harm = true;
                            break;
                        }
                    }
                    if (!is_harm) {
                        for (int af : ce.adds) {
                            if (af >= 0 && af < nf && rel_neg[static_cast<std::size_t>(af)]) {
                                is_harm = true;
                                break;
                            }
                        }
                    }
                    if (is_harm) {
                        activate_ce_harmful(static_cast<int>(base_ce + ci));
                    }
                }
            }
        };

        auto activate_ce_helpful = [&](int flat_ce) {
            const std::size_t ufce = static_cast<std::size_t>(flat_ce);
            const int op_idx = ce_op[ufce];
            activate_op(op_idx);
            if (ce_state[ufce] & 1U) return;
            ce_state[ufce] |= 1U;
            const std::size_t local_ce =
                static_cast<std::size_t>(flat_ce) -
                static_cast<std::size_t>(op_ce_off[static_cast<std::size_t>(op_idx)]);
            const CondEffect& ce =
                task_.operators[static_cast<std::size_t>(op_idx)].cond_effects[local_ce];
            for (int pf : ce.pos_cond) mark_pos(pf);
            for (int nf2 : ce.neg_cond) mark_neg(nf2);
            if (ce.extra_cond >= 0) mark_cond_node(ce.extra_cond, true);
        };

        // Exact sound dual-polarity backward closure loop.
        std::size_t qp = 0;
        std::size_t qn = 0;
        std::size_t step_ticks = 0;
        while (qp < q_pos.size() || qn < q_neg.size()) {
            if ((++step_ticks & 4095ULL) == 0ULL) guard_.check_periodic();
            if (qp < q_pos.size()) {
                const int f = q_pos[qp++];
                const std::size_t uf = static_cast<std::size_t>(f);
                for (std::size_t i = add_op_off[uf]; i < add_op_off[uf + 1]; ++i) {
                    activate_op(add_op_data[i]);
                }
                if (total_ces > 0) {
                    for (std::size_t i = ce_add_off[uf]; i < ce_add_off[uf + 1]; ++i) {
                        activate_ce_helpful(ce_add_data[i]);
                    }
                    for (std::size_t i = ce_del_off[uf]; i < ce_del_off[uf + 1]; ++i) {
                        const int flat_ce = ce_del_data[i];
                        if (op_rel[static_cast<std::size_t>(ce_op[static_cast<std::size_t>(flat_ce)])]) {
                            activate_ce_harmful(flat_ce);
                        }
                    }
                }
                if (has_axioms) {
                    for (std::size_t i = ax_head_off[uf]; i < ax_head_off[uf + 1]; ++i) {
                        const auto [s, idx] = ax_head_data[i];
                        const Axiom& ax =
                            task_.strata_axioms[static_cast<std::size_t>(s)]
                                               [static_cast<std::size_t>(idx)];
                        for (int pf : ax.pos_cond) mark_pos(pf);
                        for (int nf2 : ax.neg_cond) mark_neg(nf2);
                        if (ax.extra_cond >= 0) mark_cond_node(ax.extra_cond, true);
                    }
                }
            } else {
                const int f = q_neg[qn++];
                const std::size_t uf = static_cast<std::size_t>(f);
                for (std::size_t i = del_op_off[uf]; i < del_op_off[uf + 1]; ++i) {
                    activate_op(del_op_data[i]);
                }
                if (total_ces > 0) {
                    for (std::size_t i = ce_del_off[uf]; i < ce_del_off[uf + 1]; ++i) {
                        activate_ce_helpful(ce_del_data[i]);
                    }
                    for (std::size_t i = ce_add_off[uf]; i < ce_add_off[uf + 1]; ++i) {
                        const int flat_ce = ce_add_data[i];
                        if (op_rel[static_cast<std::size_t>(ce_op[static_cast<std::size_t>(flat_ce)])]) {
                            activate_ce_harmful(flat_ce);
                        }
                    }
                }
                if (has_axioms) {
                    for (std::size_t i = ax_head_off[uf]; i < ax_head_off[uf + 1]; ++i) {
                        const auto [s, idx] = ax_head_data[i];
                        const Axiom& ax =
                            task_.strata_axioms[static_cast<std::size_t>(s)]
                                               [static_cast<std::size_t>(idx)];
                        for (int pf : ax.pos_cond) mark_neg(pf);
                        for (int nf2 : ax.neg_cond) mark_pos(nf2);
                        if (ax.extra_cond >= 0) mark_cond_node(ax.extra_cond, false);
                    }
                }
            }
        }

        auto is_rel_fact = [&](int f) noexcept -> bool {
            return f >= 0 && f < nf &&
                   (rel_pos[static_cast<std::size_t>(f)] || rel_neg[static_cast<std::size_t>(f)]);
        };

        // Commit backward pruning only when it yields meaningful structural reduction:
        // - v23_bwd_gate: on CE/axiom tasks, require >= 15% op reduction or >= 30% CE reduction
        //   (avoids tiny fact-only trims while preserving large CE/op prunings).
        // - Legacy v22: with conditional effects or axioms, >= 5% reduction in ops, CEs, or facts.
        // - Pure unconditional tasks: >= 50% operator elimination (prunes large dead
        //   horizon/branch subtrees without disturbing closed SAS+ novelty symmetry).
        std::size_t num_rel_ops = 0;
        std::size_t num_rel_ces = 0;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if (!op_rel[oi]) continue;
            ++num_rel_ops;
            const std::uint32_t base_ce = op_ce_off[oi];
            const std::size_t nce = task_.operators[oi].cond_effects.size();
            for (std::size_t ci = 0; ci < nce; ++ci) {
                if (ce_state[static_cast<std::size_t>(base_ce + ci)]) ++num_rel_ces;
            }
        }
        std::size_t num_rel_facts = nf_sz;
        if (v26_ground_split_) {
            num_rel_facts = 0;
            for (int fid = 0; fid < nf; ++fid) {
                if (is_rel_fact(fid)) ++num_rel_facts;
            }
            if (num_rel_ops == num_ops && num_rel_ces == total_ces && num_rel_facts == nf_sz) {
                return;
            }
        } else {
            if (num_rel_ops == num_ops && num_rel_ces == total_ces) {
                return;
            }
        }
        const bool massive_fact_bloat =
            v26_ground_split_ && (nf_sz >= 4096ULL) && (num_rel_facts * 2ULL <= nf_sz);
        const bool large_abs_op_red_v30 =
            v30_ground_ && (total_ces == 0ULL) && !has_axioms &&
            (num_ops >= 131072ULL) &&
            (num_ops - num_rel_ops >= 65536ULL) &&
            (num_rel_ops * 20ULL <= num_ops * 17ULL);
        const bool large_abs_op_red =
            (v26_ground_split_ && (num_ops >= 32768ULL) &&
             (num_ops - num_rel_ops >= 16384ULL) &&
             (num_rel_ops * 4ULL <= num_ops * 3ULL)) ||
            large_abs_op_red_v30;
        if (total_ces > 0 || has_axioms) {
            if (v23_bwd_gate_) {
                const bool sig_ops = (num_rel_ops * 20ULL <= num_ops * 19ULL);
                const bool sig_ces = (total_ces > 0 && num_rel_ces * 10ULL <= total_ces * 7ULL);
                if (!sig_ops && !sig_ces && !massive_fact_bloat && !large_abs_op_red) {
                    return;
                }
            } else {
                if (!v26_ground_split_) {
                    num_rel_facts = 0;
                    for (int fid = 0; fid < nf; ++fid) {
                        if (is_rel_fact(fid)) ++num_rel_facts;
                    }
                }
                const bool sig_ops = (num_rel_ops * 20ULL <= num_ops * 19ULL);
                const bool sig_ces = (total_ces > 0 && num_rel_ces * 20ULL <= total_ces * 19ULL);
                const bool sig_facts = (num_rel_facts * 20ULL <= nf_sz * 19ULL);
                if (!sig_ops && !sig_ces && !sig_facts) {
                    return;
                }
            }
        } else {
            const bool sig_ops = (num_rel_ops * 2ULL <= num_ops);
            if (!sig_ops && !massive_fact_bloat && !large_abs_op_red) {
                return;
            }
        }

        std::vector<std::uint8_t> keep_fact(nf_sz, 0);
        for (int fid = 0; fid < nf; ++fid) {
            if (is_rel_fact(fid)) keep_fact[static_cast<std::size_t>(fid)] = 1;
        }

        // Protect closed mutex-group transitions when committing under v23_bwd_gate_:
        // conservatively retain irrelevant facts that share a verified at-most-1 lifted-invariant
        // group with a kept fact deleted/added by the same kept operator or kept CE, so exact-1
        // SAS+ invariants are never shattered into open NONE-OF-THOSE groups.
        if (v23_bwd_gate_) {
            if (!lifted_invariants_ready_) {
                task_.lifted_invariants = synthesize_lifted_invariants(domain_, problem_, guard_, 0.15);
                lifted_invariants_ready_ = true;
            }
            if (!task_.lifted_invariants.empty()) {
                struct InvPartMatch {
                    int inv_idx = -1;
                    int part_idx = -1;
                    std::vector<int> expected_consts;
                };
                std::vector<std::vector<InvPartMatch>> pred_to_parts(id_to_pred_.size());
                bool any_part = false;
                for (std::size_t inv_idx = 0; inv_idx < task_.lifted_invariants.size(); ++inv_idx) {
                    const auto& inv = task_.lifted_invariants[inv_idx];
                    if (inv.arity < 0 || inv.parts.empty()) continue;
                    for (std::size_t p_idx = 0; p_idx < inv.parts.size(); ++p_idx) {
                        const auto& part = inv.parts[p_idx];
                        auto pit = pred_to_id_.find(part.predicate);
                        if (pit == pred_to_id_.end()) continue;
                        const int pid = pit->second;
                        if (is_derived_[static_cast<std::size_t>(pid)] ||
                            static_cast<int>(part.args.size()) != pred_arity_[static_cast<std::size_t>(pid)]) {
                            continue;
                        }
                        InvPartMatch pm;
                        pm.inv_idx = static_cast<int>(inv_idx);
                        pm.part_idx = static_cast<int>(p_idx);
                        pm.expected_consts.assign(part.args.size(), -1);
                        bool const_ok = true;
                        for (std::size_t ai = 0; ai < part.args.size(); ++ai) {
                            if (part.args[ai].kind == LiftedInvariantArg::Kind::Const) {
                                auto oit = obj_to_id_.find(part.args[ai].const_name);
                                if (oit == obj_to_id_.end()) {
                                    const_ok = false;
                                    break;
                                }
                                pm.expected_consts[ai] = oit->second;
                            }
                        }
                        if (!const_ok) continue;
                        pred_to_parts[static_cast<std::size_t>(pid)].push_back(std::move(pm));
                        any_part = true;
                    }
                }

                if (any_part) {
                    std::vector<int> key_buf;
                    std::vector<std::vector<int>> matched_keys;
                    auto match_fact_keys = [&](int fid) {
                        matched_keys.clear();
                        if (fid < 0 || fid >= nf) return;
                        const auto& [pid, args] = fact_id_to_atom_[static_cast<std::size_t>(fid)];
                        if (pid < 0 || static_cast<std::size_t>(pid) >= pred_to_parts.size() ||
                            is_derived_[static_cast<std::size_t>(pid)]) {
                            return;
                        }
                        for (const auto& pm : pred_to_parts[static_cast<std::size_t>(pid)]) {
                            const auto& inv =
                                task_.lifted_invariants[static_cast<std::size_t>(pm.inv_idx)];
                            const auto& part = inv.parts[static_cast<std::size_t>(pm.part_idx)];
                            if (args.size() != part.args.size()) continue;
                            key_buf.assign(static_cast<std::size_t>(inv.arity) + 1, -1);
                            key_buf[0] = pm.inv_idx;
                            bool ok = true;
                            for (std::size_t i = 0; i < part.args.size(); ++i) {
                                const int oid = args[i];
                                const auto& la = part.args[i];
                                if (la.kind == LiftedInvariantArg::Kind::Counted) {
                                    continue;
                                } else if (la.kind == LiftedInvariantArg::Kind::Const) {
                                    if (oid != pm.expected_consts[i]) {
                                        ok = false;
                                        break;
                                    }
                                } else {
                                    const int pidx = la.param_idx;
                                    if (pidx < 0 || pidx >= inv.arity) {
                                        ok = false;
                                        break;
                                    }
                                    int& slot = key_buf[static_cast<std::size_t>(pidx) + 1];
                                    if (slot < 0) slot = oid;
                                    else if (slot != oid) {
                                        ok = false;
                                        break;
                                    }
                                }
                            }
                            if (ok) matched_keys.push_back(key_buf);
                        }
                        if (matched_keys.size() > 1) {
                            std::sort(matched_keys.begin(), matched_keys.end());
                            matched_keys.erase(std::unique(matched_keys.begin(), matched_keys.end()),
                                               matched_keys.end());
                        }
                    };

                    // Verify initial-state count <= 1 on each grounded invariant instance
                    std::unordered_map<std::vector<int>, int, VectorIntHash> init_cnt;
                    std::unordered_set<std::vector<int>, VectorIntHash> bad_keys;
                    for (std::size_t ii = 0; ii < init_fluent_fact_ids_.size(); ++ii) {
                        if ((ii & 4095ULL) == 0ULL) guard_.check_periodic();
                        match_fact_keys(init_fluent_fact_ids_[ii]);
                        for (const auto& k : matched_keys) {
                            if (++init_cnt[k] == 2) bad_keys.insert(k);
                        }
                    }
                    decltype(init_cnt)().swap(init_cnt);

                    std::unordered_map<std::vector<int>, int, VectorIntHash> key_to_gid;
                    int next_gid = 0;
                    std::vector<std::uint8_t> fact_cached(nf_sz, 0);
                    std::vector<std::vector<int>> fact_gids(nf_sz);

                    auto get_gids = [&](int fid) -> const std::vector<int>& {
                        static const std::vector<int> kEmpty;
                        if (fid < 0 || fid >= nf) return kEmpty;
                        const std::size_t uf = static_cast<std::size_t>(fid);
                        if (fact_cached[uf]) return fact_gids[uf];
                        fact_cached[uf] = 1;
                        match_fact_keys(fid);
                        auto& out = fact_gids[uf];
                        for (const auto& k : matched_keys) {
                            if (bad_keys.find(k) != bad_keys.end()) continue;
                            auto [it, inserted] = key_to_gid.emplace(k, next_gid);
                            if (inserted) ++next_gid;
                            out.push_back(it->second);
                        }
                        if (out.size() > 1) {
                            std::sort(out.begin(), out.end());
                            out.erase(std::unique(out.begin(), out.end()), out.end());
                        }
                        return out;
                    };

                    auto intersects_sorted = [](const std::vector<int>& a,
                                                const std::vector<int>& b) noexcept -> bool {
                        std::size_t i = 0;
                        std::size_t j = 0;
                        while (i < a.size() && j < b.size()) {
                            if (a[i] == b[j]) return true;
                            if (a[i] < b[j]) ++i;
                            else ++j;
                        }
                        return false;
                    };

                    auto has_fact = [](const std::vector<int>& v, int f) noexcept -> bool {
                        return std::find(v.begin(), v.end(), f) != v.end();
                    };

                    std::vector<int> ref_gids;
                    auto protect_pair = [&](const std::vector<int>& src_kept,
                                            const std::vector<int>& src_cancel,
                                            const std::vector<int>* extra_src_kept,
                                            const std::vector<int>* extra_src_cancel,
                                            const std::vector<int>& dst_candidates,
                                            bool& changed) {
                        bool any_unkept_dst = false;
                        for (int f2 : dst_candidates) {
                            if (f2 >= 0 && f2 < nf && !keep_fact[static_cast<std::size_t>(f2)]) {
                                any_unkept_dst = true;
                                break;
                            }
                        }
                        if (!any_unkept_dst) return;

                        ref_gids.clear();
                        auto collect_from = [&](const std::vector<int>& vec,
                                                const std::vector<int>& cancel1,
                                                const std::vector<int>* cancel2) {
                            for (int f : vec) {
                                if (f < 0 || f >= nf || !keep_fact[static_cast<std::size_t>(f)]) continue;
                                if (has_fact(cancel1, f)) continue;
                                if (cancel2 != nullptr && has_fact(*cancel2, f)) continue;
                                const auto& gids = get_gids(f);
                                ref_gids.insert(ref_gids.end(), gids.begin(), gids.end());
                            }
                        };
                        collect_from(src_kept, src_cancel, extra_src_cancel);
                        if (extra_src_kept != nullptr) {
                            collect_from(*extra_src_kept, src_cancel, extra_src_cancel);
                        }
                        if (ref_gids.empty()) return;
                        if (ref_gids.size() > 1) {
                            std::sort(ref_gids.begin(), ref_gids.end());
                            ref_gids.erase(std::unique(ref_gids.begin(), ref_gids.end()),
                                           ref_gids.end());
                        }
                        for (int f2 : dst_candidates) {
                            if (f2 < 0 || f2 >= nf || keep_fact[static_cast<std::size_t>(f2)]) continue;
                            if (intersects_sorted(get_gids(f2), ref_gids)) {
                                keep_fact[static_cast<std::size_t>(f2)] = 1;
                                changed = true;
                            }
                        }
                    };

                    for (int pass = 0; pass < 4; ++pass) {
                        bool changed = false;
                        for (std::size_t oi = 0; oi < num_ops; ++oi) {
                            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
                            if (!op_rel[oi]) continue;
                            const GroundOperator& op = task_.operators[oi];
                            protect_pair(op.del_effects, op.add_effects, nullptr, nullptr,
                                         op.add_effects, changed);
                            protect_pair(op.add_effects, op.del_effects, nullptr, nullptr,
                                         op.del_effects, changed);
                            if (!op.cond_effects.empty()) {
                                const std::uint32_t base_ce = op_ce_off[oi];
                                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                                    if (!ce_state[static_cast<std::size_t>(base_ce + ci)]) continue;
                                    const CondEffect& ce = op.cond_effects[ci];
                                    protect_pair(ce.dels, ce.adds, &op.del_effects, &op.add_effects,
                                                 ce.adds, changed);
                                    protect_pair(ce.adds, ce.dels, &op.add_effects, &op.del_effects,
                                                 ce.dels, changed);
                                }
                            }
                        }
                        if (!changed) break;
                    }
                }
            }
        }

        auto filter_fact_vec = [&](std::vector<int>& vec) {
            std::size_t wr = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int f = vec[i];
                if (f >= 0 && f < nf && keep_fact[static_cast<std::size_t>(f)]) {
                    vec[wr++] = f;
                }
            }
            vec.resize(wr);
        };

        // Compact operators, conditional effects, and irrelevant add/del facts.
        std::size_t kept_ops = 0;
        for (std::size_t oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            if (!op_rel[oi]) continue;
            GroundOperator& op = task_.operators[oi];
            filter_fact_vec(op.add_effects);
            filter_fact_vec(op.del_effects);
            if (!op.cond_effects.empty()) {
                const std::uint32_t base_ce = op_ce_off[oi];
                std::size_t ce_wr = 0;
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    if (!ce_state[static_cast<std::size_t>(base_ce + ci)]) continue;
                    CondEffect& ce = op.cond_effects[ci];
                    filter_fact_vec(ce.adds);
                    filter_fact_vec(ce.dels);
                    if (ce.adds.empty() && ce.dels.empty()) continue;
                    if (ce_wr != ci) {
                        op.cond_effects[ce_wr] = std::move(ce);
                    }
                    ++ce_wr;
                }
                op.cond_effects.resize(ce_wr);
            }
            if (kept_ops != oi) {
                task_.operators[kept_ops] = std::move(op);
            }
            ++kept_ops;
        }
        task_.operators.resize(kept_ops);

        // Compact op_name_pool if significant operator pruning occurred on large tasks.
        if (kept_ops < num_ops && task_.op_name_pool.size() > (1ULL << 20)) {
            std::size_t new_bytes = 0;
            for (const auto& op : task_.operators) new_bytes += op.name_len;
            std::vector<char> new_pool;
            new_pool.reserve(new_bytes);
            for (auto& op : task_.operators) {
                const std::uint32_t old_off = op.name_offset;
                op.name_offset = static_cast<std::uint32_t>(new_pool.size());
                if (op.name_len > 0) {
                    new_pool.insert(new_pool.end(),
                                    task_.op_name_pool.begin() + static_cast<std::ptrdiff_t>(old_off),
                                    task_.op_name_pool.begin() + static_cast<std::ptrdiff_t>(old_off + op.name_len));
                }
            }
            task_.op_name_pool.swap(new_pool);
        }

        // Filter initial fluent facts and mark irrelevant facts unreachable so
        // remap_base_and_derived_facts() compacts them cleanly.
        filter_fact_vec(init_fluent_fact_ids_);
        for (int fid = 0; fid < nf; ++fid) {
            if (!keep_fact[static_cast<std::size_t>(fid)]) {
                fact_is_reachable_[static_cast<std::size_t>(fid)] = false;
            }
        }
    }

    // v24_axioms: Sound ground axiom canonicalization, deduplication, and subset-subsumption
    // elimination per head. Semantically identical under least-fixpoint semantics and breaks
    // spurious ground axiom cycles (e.g., when a base rule subsumes a cyclic recursive rule).
    void simplify_ground_axioms() {
        if (task_.strata_axioms.empty()) return;
        const int nf = task_.num_facts;
        if (nf <= 0) return;

        auto has_sorted_intersection = [](const std::vector<int>& a,
                                          const std::vector<int>& b) noexcept -> bool {
            std::size_t i = 0;
            std::size_t j = 0;
            while (i < a.size() && j < b.size()) {
                if (a[i] == b[j]) return true;
                if (a[i] < b[j]) ++i;
                else ++j;
            }
            return false;
        };

        std::vector<std::uint8_t> keep_rule;
        std::vector<std::size_t> group_kept;
        std::vector<std::size_t> order;

        for (auto& stratum : task_.strata_axioms) {
            if (stratum.empty()) continue;

            // 1. Canonicalize pos_cond/neg_cond and discard impossible/self-supporting rules.
            std::size_t valid_wr = 0;
            for (std::size_t i = 0; i < stratum.size(); ++i) {
                if ((i & 4095ULL) == 0ULL) guard_.check_periodic();
                Axiom& ax = stratum[i];
                if (ax.head_fact_id < 0 || ax.head_fact_id >= nf) continue;
                if (ax.extra_cond == NODE_FALSE) continue;
                if (ax.extra_cond == NODE_TRUE) ax.extra_cond = -1;
                if (ax.pos_cond.size() > 1) {
                    std::sort(ax.pos_cond.begin(), ax.pos_cond.end());
                    ax.pos_cond.erase(std::unique(ax.pos_cond.begin(), ax.pos_cond.end()),
                                      ax.pos_cond.end());
                }
                if (ax.neg_cond.size() > 1) {
                    std::sort(ax.neg_cond.begin(), ax.neg_cond.end());
                    ax.neg_cond.erase(std::unique(ax.neg_cond.begin(), ax.neg_cond.end()),
                                      ax.neg_cond.end());
                }
                if (std::binary_search(ax.pos_cond.begin(), ax.pos_cond.end(), ax.head_fact_id)) {
                    continue;
                }
                if (!ax.pos_cond.empty() && !ax.neg_cond.empty() &&
                    has_sorted_intersection(ax.pos_cond, ax.neg_cond)) {
                    continue;
                }
                if (valid_wr != i) stratum[valid_wr] = std::move(ax);
                ++valid_wr;
            }
            stratum.resize(valid_wr);
            if (stratum.size() <= 1) continue;

            // 2. Group by head_fact_id via index permutation (preserving original rule order
            //    for surviving axioms), ordered by ascending body size then extra_cond (-1 first).
            order.resize(stratum.size());
            for (std::size_t i = 0; i < stratum.size(); ++i) order[i] = i;
            std::sort(order.begin(), order.end(), [&](std::size_t ia, std::size_t ib) {
                const Axiom& a = stratum[ia];
                const Axiom& b = stratum[ib];
                if (a.head_fact_id != b.head_fact_id) return a.head_fact_id < b.head_fact_id;
                const std::size_t sa = a.pos_cond.size() + a.neg_cond.size();
                const std::size_t sb = b.pos_cond.size() + b.neg_cond.size();
                if (sa != sb) return sa < sb;
                if (a.extra_cond != b.extra_cond) return a.extra_cond < b.extra_cond;
                if (a.pos_cond != b.pos_cond) return a.pos_cond < b.pos_cond;
                if (a.neg_cond != b.neg_cond) return a.neg_cond < b.neg_cond;
                return ia < ib;
            });

            // 3. Exact deduplication + subset-subsumption elimination per head.
            keep_rule.assign(stratum.size(), 0);
            std::size_t beg = 0;
            while (beg < order.size()) {
                const int head = stratum[order[beg]].head_fact_id;
                std::size_t end = beg + 1;
                while (end < order.size() && stratum[order[end]].head_fact_id == head) {
                    ++end;
                }
                const std::size_t gsz = end - beg;
                const std::size_t sub_cap = (gsz <= 500ULL) ? gsz : 64ULL;
                group_kept.clear();

                for (std::size_t idx = beg; idx < end; ++idx) {
                    if ((idx & 4095ULL) == 0ULL) guard_.check_periodic();
                    const std::size_t orig_idx = order[idx];
                    const Axiom& cand = stratum[orig_idx];
                    if (idx > beg) {
                        const Axiom& prev = stratum[order[idx - 1]];
                        if (cand.extra_cond == prev.extra_cond &&
                            cand.pos_cond == prev.pos_cond &&
                            cand.neg_cond == prev.neg_cond) {
                            continue;
                        }
                    }

                    bool subsumed = false;
                    const std::size_t check_lim = std::min(group_kept.size(), sub_cap);
                    for (std::size_t k = 0; k < check_lim; ++k) {
                        const Axiom& r1 = stratum[group_kept[k]];
                        if (r1.extra_cond >= 0 && r1.extra_cond != cand.extra_cond) continue;
                        if (r1.pos_cond.size() > cand.pos_cond.size() ||
                            r1.neg_cond.size() > cand.neg_cond.size()) {
                            continue;
                        }
                        if (std::includes(cand.pos_cond.begin(), cand.pos_cond.end(),
                                          r1.pos_cond.begin(), r1.pos_cond.end()) &&
                            std::includes(cand.neg_cond.begin(), cand.neg_cond.end(),
                                          r1.neg_cond.begin(), r1.neg_cond.end())) {
                            subsumed = true;
                            break;
                        }
                    }
                    if (!subsumed) {
                        keep_rule[orig_idx] = 1;
                        group_kept.push_back(orig_idx);
                    }
                }
                beg = end;
            }

            // 4. Compact surviving axioms in ascending original index order.
            std::size_t out_wr = 0;
            for (std::size_t i = 0; i < stratum.size(); ++i) {
                if (keep_rule[i]) {
                    if (out_wr != i) stratum[out_wr] = std::move(stratum[i]);
                    ++out_wr;
                }
            }
            stratum.resize(out_wr);
        }
    }

    // v24_axioms: Sound auxiliary derived-predicate factoring of:
    //  (A) Large simple-literal Or CondNodes (e.g. from (exists (?b) (affected ?b)))
    //      into deduplicated auxiliary derived facts f_aux (eliminating complex Or CondNodes).
    //  (B) Shared large negative derived precondition sets (e.g. from (forall (?b) (not (affected ?b))))
    //      into the same deduplicated f_aux (replacing k neg_pre derived atoms with not(f_aux)).
    void factor_conditions_into_aux_axioms() {
        const int orig_num_facts = task_.num_facts;
        if (orig_num_facts <= 0) return;

        const bool has_domain_derived = !domain_.derived_predicates.empty();
        const bool has_extra_conds =
            (task_.cond_nodes.size() > 2ULL) && task_.has_extra_conds();
        if (!has_domain_derived && !has_extra_conds) return;
        std::vector<std::uint8_t> has_axiom_head(static_cast<std::size_t>(orig_num_facts), 0);
        bool has_orig_axioms = false;
        for (const auto& stratum : task_.strata_axioms) {
            for (const Axiom& ax : stratum) {
                if (ax.head_fact_id >= 0 && ax.head_fact_id < orig_num_facts) {
                    has_axiom_head[static_cast<std::size_t>(ax.head_fact_id)] = 1;
                    has_orig_axioms = true;
                }
            }
        }

        auto is_orig_derived = [&](int fid) noexcept -> bool {
            if (fid < 0 || fid >= orig_num_facts) return false;
            const int pid = fact_id_to_atom_[static_cast<std::size_t>(fid)].first;
            return pid >= 0 && static_cast<std::size_t>(pid) < is_derived_.size() &&
                   is_derived_[static_cast<std::size_t>(pid)];
        };
        auto is_zero_axiom_derived = [&](int fid) noexcept -> bool {
            return is_orig_derived(fid) && !has_axiom_head[static_cast<std::size_t>(fid)];
        };

        auto has_sorted_intersection = [](const std::vector<int>& a,
                                          const std::vector<int>& b) noexcept -> bool {
            std::size_t i = 0;
            std::size_t j = 0;
            while (i < a.size() && j < b.size()) {
                if (a[i] == b[j]) return true;
                if (a[i] < b[j]) ++i;
                else ++j;
            }
            return false;
        };

        // Strip always-false zero-axiom derived facts from negative condition lists
        // (not(always_false) is identically true in every evaluated state).
        if (has_domain_derived) {
            auto strip_zero_ax_neg = [&](std::vector<int>& neg_vec) {
                std::size_t wr = 0;
                for (std::size_t i = 0; i < neg_vec.size(); ++i) {
                    if (!is_zero_axiom_derived(neg_vec[i])) {
                        neg_vec[wr++] = neg_vec[i];
                    }
                }
                neg_vec.resize(wr);
            };
            strip_zero_ax_neg(task_.goal_neg);
            for (auto& op : task_.operators) {
                strip_zero_ax_neg(op.neg_pre);
                for (auto& ce : op.cond_effects) {
                    strip_zero_ax_neg(ce.neg_cond);
                }
            }
        }

        // Canonical map: sorted unique literal list [(fid << 1) | is_neg] -> aux derived fact_id.
        std::unordered_map<std::vector<int>, int, VectorIntHash> aux_or_map;
        int aux_pred_id = -1;
        int aux_counter = 0;

        auto get_or_create_aux_fact = [&](const std::vector<int>& lits) -> int {
            auto it = aux_or_map.find(lits);
            if (it != aux_or_map.end()) return it->second;

            if (aux_pred_id < 0) {
                aux_pred_id = static_cast<int>(id_to_pred_.size());
                id_to_pred_.push_back("__aux_or");
                pred_arity_.push_back(0);
                is_static_.push_back(false);
                is_derived_.push_back(true);
                pred_stratum_.push_back(static_cast<int>(task_.strata_axioms.size()));
            }

            const int aux_idx = aux_counter++;
            const int fid = task_.num_facts++;
            task_.fact_names.push_back("(__aux_or " + std::to_string(aux_idx) + ")");
            fact_is_reachable_.push_back(true);
            fact_id_to_atom_.emplace_back(aux_pred_id, std::vector<int>{});
            atom_node_cache_.push_back(-1);
            not_atom_node_cache_.push_back(-1);

            const int aux_stratum = pred_stratum_[static_cast<std::size_t>(aux_pred_id)];
            if (static_cast<int>(task_.strata_axioms.size()) <= aux_stratum) {
                task_.strata_axioms.resize(static_cast<std::size_t>(aux_stratum + 1));
                task_.stratum_is_recursive.resize(static_cast<std::size_t>(aux_stratum + 1), false);
            }
            auto& dst_stratum = task_.strata_axioms[static_cast<std::size_t>(aux_stratum)];
            dst_stratum.reserve(dst_stratum.size() + lits.size());
            for (int lit : lits) {
                Axiom ax;
                ax.head_fact_id = fid;
                if ((lit & 1) == 0) ax.pos_cond.push_back(lit >> 1);
                else ax.neg_cond.push_back(lit >> 1);
                ax.extra_cond = -1;
                dst_stratum.push_back(std::move(ax));
            }

            aux_or_map.emplace(lits, fid);
            return fid;
        };

        // Part A: Large simple-literal Or CondNode factoring.
        enum class OrResult { Keep, True, False, SingleLit, AuxFact };
        std::vector<int> or_stack;
        std::vector<int> raw_lits;
        std::vector<int> live_lits;

        auto analyze_or_node = [&](int node_idx, int& out_val) -> OrResult {
            if (node_idx < 2 || static_cast<std::size_t>(node_idx) >= task_.cond_nodes.size()) {
                return OrResult::Keep;
            }
            if (task_.cond_nodes[static_cast<std::size_t>(node_idx)].kind != CondNode::Kind::Or) {
                return OrResult::Keep;
            }
            or_stack.clear();
            raw_lits.clear();
            or_stack.push_back(node_idx);
            while (!or_stack.empty()) {
                const int cur = or_stack.back();
                or_stack.pop_back();
                if (cur < 0 || static_cast<std::size_t>(cur) >= task_.cond_nodes.size()) {
                    return OrResult::Keep;
                }
                const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(cur)];
                if (cn.kind == CondNode::Kind::Or) {
                    for (int ch : cn.children) or_stack.push_back(ch);
                } else if (cn.kind == CondNode::Kind::True) {
                    return OrResult::True;
                } else if (cn.kind == CondNode::Kind::False) {
                    continue;
                } else if (cn.kind == CondNode::Kind::Atom) {
                    raw_lits.push_back(cn.fact_id << 1);
                } else if (cn.kind == CondNode::Kind::Not && cn.children.size() == 1) {
                    const int sub = cn.children[0];
                    if (sub >= 0 && static_cast<std::size_t>(sub) < task_.cond_nodes.size() &&
                        task_.cond_nodes[static_cast<std::size_t>(sub)].kind == CondNode::Kind::Atom) {
                        raw_lits.push_back(
                            (task_.cond_nodes[static_cast<std::size_t>(sub)].fact_id << 1) | 1);
                    } else {
                        return OrResult::Keep;
                    }
                } else {
                    return OrResult::Keep;
                }
            }

            if (raw_lits.empty()) return OrResult::False;
            std::sort(raw_lits.begin(), raw_lits.end());
            raw_lits.erase(std::unique(raw_lits.begin(), raw_lits.end()), raw_lits.end());
            const std::size_t orig_unique = raw_lits.size();
            for (std::size_t i = 1; i < orig_unique; ++i) {
                if ((raw_lits[i - 1] >> 1) == (raw_lits[i] >> 1)) {
                    return OrResult::True; // complementary pair (f || !f)
                }
            }

            live_lits.clear();
            live_lits.reserve(orig_unique);
            for (int lit : raw_lits) {
                const int fid = lit >> 1;
                if (is_zero_axiom_derived(fid)) {
                    if ((lit & 1) != 0) return OrResult::True;
                    continue;
                }
                live_lits.push_back(lit);
            }

            if (live_lits.empty()) return OrResult::False;
            if (live_lits.size() == 1) {
                out_val = live_lits[0];
                return OrResult::SingleLit;
            }
            if (has_domain_derived && orig_unique >= 3ULL) {
                out_val = get_or_create_aux_fact(live_lits);
                return OrResult::AuxFact;
            }
            return OrResult::Keep;
        };

        auto rewrite_extra_cond = [&](int& extra_cond,
                                      std::vector<int>& pos_vec,
                                      std::vector<int>& neg_vec) -> bool {
            if (extra_cond < 0) return true;
            if (extra_cond == NODE_TRUE) {
                extra_cond = -1;
                return true;
            }
            if (extra_cond == NODE_FALSE) return false;
            if (static_cast<std::size_t>(extra_cond) >= task_.cond_nodes.size()) return true;

            bool vec_modified = false;
            const CondNode::Kind root_kind =
                task_.cond_nodes[static_cast<std::size_t>(extra_cond)].kind;

            if (root_kind == CondNode::Kind::Or) {
                int val = -1;
                const OrResult r = analyze_or_node(extra_cond, val);
                switch (r) {
                    case OrResult::Keep:
                        return true;
                    case OrResult::True:
                        extra_cond = -1;
                        return true;
                    case OrResult::False:
                        extra_cond = NODE_FALSE;
                        return false;
                    case OrResult::SingleLit:
                        if ((val & 1) == 0) pos_vec.push_back(val >> 1);
                        else neg_vec.push_back(val >> 1);
                        extra_cond = -1;
                        vec_modified = true;
                        break;
                    case OrResult::AuxFact:
                        pos_vec.push_back(val);
                        extra_cond = -1;
                        vec_modified = true;
                        break;
                }
            } else if (root_kind == CondNode::Kind::And) {
                const std::vector<int> children =
                    task_.cond_nodes[static_cast<std::size_t>(extra_cond)].children;
                std::vector<int> rem;
                rem.reserve(children.size());
                bool changed = false;
                for (int ch : children) {
                    if (ch >= 2 && static_cast<std::size_t>(ch) < task_.cond_nodes.size() &&
                        task_.cond_nodes[static_cast<std::size_t>(ch)].kind == CondNode::Kind::Or) {
                        int val = -1;
                        const OrResult r = analyze_or_node(ch, val);
                        switch (r) {
                            case OrResult::Keep:
                                rem.push_back(ch);
                                break;
                            case OrResult::True:
                                changed = true;
                                break;
                            case OrResult::False:
                                extra_cond = NODE_FALSE;
                                return false;
                            case OrResult::SingleLit:
                                if ((val & 1) == 0) pos_vec.push_back(val >> 1);
                                else neg_vec.push_back(val >> 1);
                                changed = true;
                                vec_modified = true;
                                break;
                            case OrResult::AuxFact:
                                pos_vec.push_back(val);
                                changed = true;
                                vec_modified = true;
                                break;
                        }
                    } else {
                        rem.push_back(ch);
                    }
                }
                if (changed) {
                    if (rem.empty()) {
                        extra_cond = -1;
                    } else if (rem.size() == 1) {
                        extra_cond = rem[0];
                    } else {
                        CondNode nn;
                        nn.kind = CondNode::Kind::And;
                        nn.children = std::move(rem);
                        extra_cond = make_cond_node(std::move(nn));
                    }
                }
            }

            if (vec_modified) {
                if (pos_vec.size() > 1) {
                    std::sort(pos_vec.begin(), pos_vec.end());
                    pos_vec.erase(std::unique(pos_vec.begin(), pos_vec.end()), pos_vec.end());
                }
                if (neg_vec.size() > 1) {
                    std::sort(neg_vec.begin(), neg_vec.end());
                    neg_vec.erase(std::unique(neg_vec.begin(), neg_vec.end()), neg_vec.end());
                }
                if (!pos_vec.empty() && !neg_vec.empty() &&
                    has_sorted_intersection(pos_vec, neg_vec)) {
                    extra_cond = NODE_FALSE;
                    return false;
                }
            }
            return true;
        };

        if (has_extra_conds) {
            if (!rewrite_extra_cond(task_.goal_extra_cond, task_.goal_pos, task_.goal_neg)) {
                task_.goal_extra_cond = NODE_FALSE;
            }

            std::size_t op_wr = 0;
            for (std::size_t oi = 0; oi < task_.operators.size(); ++oi) {
                if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
                GroundOperator& op = task_.operators[oi];
                if (!rewrite_extra_cond(op.extra_cond, op.pos_pre, op.neg_pre)) {
                    continue;
                }
                if (!op.cond_effects.empty()) {
                    std::size_t ce_wr = 0;
                    for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                        CondEffect& ce = op.cond_effects[ci];
                        if (!rewrite_extra_cond(ce.extra_cond, ce.pos_cond, ce.neg_cond)) {
                            continue;
                        }
                        if (ce_wr != ci) op.cond_effects[ce_wr] = std::move(ce);
                        ++ce_wr;
                    }
                    op.cond_effects.resize(ce_wr);
                    if (v24_ground_opt_ && op.add_effects.empty() && op.del_effects.empty() &&
                        op.cond_effects.empty()) {
                        continue;
                    }
                }
                if (op_wr != oi) task_.operators[op_wr] = std::move(op);
                ++op_wr;
            }
            task_.operators.resize(op_wr);
        }

        // Part B: Shared large negative derived precondition subset factoring.
        if (!has_domain_derived || !has_orig_axioms) return;

        // Pass B1: Per-predicate derived neg_pre / neg_cond groups (e.g. (forall (?b) (not (affected ?b)))).
        std::unordered_map<std::vector<int>, std::size_t, VectorIntHash> group_freq;
        std::vector<std::pair<int, int>> pred_fact_buf;
        std::vector<int> key_buf;

        auto collect_pred_groups = [&](const std::vector<int>& neg_vec, auto&& fn) {
            pred_fact_buf.clear();
            for (int f : neg_vec) {
                if (is_orig_derived(f)) {
                    pred_fact_buf.emplace_back(fact_id_to_atom_[static_cast<std::size_t>(f)].first, f);
                }
            }
            if (pred_fact_buf.size() < 2) return;
            std::sort(pred_fact_buf.begin(), pred_fact_buf.end());
            std::size_t beg = 0;
            while (beg < pred_fact_buf.size()) {
                const int pid = pred_fact_buf[beg].first;
                std::size_t end = beg + 1;
                while (end < pred_fact_buf.size() && pred_fact_buf[end].first == pid) ++end;
                if (end - beg >= 2) {
                    key_buf.clear();
                    key_buf.reserve(end - beg);
                    for (std::size_t k = beg; k < end; ++k) {
                        key_buf.push_back(pred_fact_buf[k].second << 1);
                    }
                    fn(key_buf);
                }
                beg = end;
            }
        };

        for (std::size_t oi = 0; oi < task_.operators.size(); ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            collect_pred_groups(op.neg_pre, [&](const std::vector<int>& k) {
                if (k.size() >= 4ULL) ++group_freq[k];
            });
            for (const CondEffect& ce : op.cond_effects) {
                collect_pred_groups(ce.neg_cond, [&](const std::vector<int>& k) {
                    if (k.size() >= 4ULL) ++group_freq[k];
                });
            }
        }

        std::vector<int> remove_facts;
        std::vector<int> add_aux_facts;

        auto apply_b1_to_cond = [&](std::vector<int>& pos_vec,
                                    std::vector<int>& neg_vec,
                                    bool only_reuse_existing) -> bool {
            remove_facts.clear();
            add_aux_facts.clear();
            collect_pred_groups(neg_vec, [&](const std::vector<int>& k) {
                bool eligible = aux_or_map.contains(k);
                if (!eligible && !only_reuse_existing && k.size() >= 4ULL) {
                    auto it = group_freq.find(k);
                    if (it != group_freq.end() && it->second >= 4ULL) {
                        eligible = true;
                    }
                }
                if (eligible) {
                    const int f_aux = get_or_create_aux_fact(k);
                    for (int lit : k) remove_facts.push_back(lit >> 1);
                    add_aux_facts.push_back(f_aux);
                }
            });
            if (add_aux_facts.empty()) return true;
            std::sort(remove_facts.begin(), remove_facts.end());
            std::size_t wr = 0;
            for (int f : neg_vec) {
                if (!std::binary_search(remove_facts.begin(), remove_facts.end(), f)) {
                    neg_vec[wr++] = f;
                }
            }
            neg_vec.resize(wr);
            neg_vec.insert(neg_vec.end(), add_aux_facts.begin(), add_aux_facts.end());
            std::sort(neg_vec.begin(), neg_vec.end());
            neg_vec.erase(std::unique(neg_vec.begin(), neg_vec.end()), neg_vec.end());
            return !has_sorted_intersection(pos_vec, neg_vec);
        };

        auto apply_and_compact = [&](auto&& cond_fn) {
            if (!cond_fn(task_.goal_pos, task_.goal_neg, true)) {
                task_.goal_extra_cond = NODE_FALSE;
            }
            std::size_t wr_op = 0;
            for (std::size_t oi = 0; oi < task_.operators.size(); ++oi) {
                if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
                GroundOperator& op = task_.operators[oi];
                if (!cond_fn(op.pos_pre, op.neg_pre, false)) {
                    continue;
                }
                if (!op.cond_effects.empty()) {
                    std::size_t wr_ce = 0;
                    for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                        CondEffect& ce = op.cond_effects[ci];
                        if (!cond_fn(ce.pos_cond, ce.neg_cond, false)) {
                            continue;
                        }
                        if (wr_ce != ci) op.cond_effects[wr_ce] = std::move(ce);
                        ++wr_ce;
                    }
                    op.cond_effects.resize(wr_ce);
                    if (v24_ground_opt_ && op.add_effects.empty() && op.del_effects.empty() &&
                        op.cond_effects.empty()) {
                        continue;
                    }
                }
                if (wr_op != oi) task_.operators[wr_op] = std::move(op);
                ++wr_op;
            }
            task_.operators.resize(wr_op);
        };

        apply_and_compact(apply_b1_to_cond);

        // Pass B2: Remaining full multi-predicate derived neg_pre / neg_cond sets of size >= 4.
        std::unordered_map<std::vector<int>, std::size_t, VectorIntHash> rem_freq;
        auto extract_rem_derived = [&](const std::vector<int>& neg_vec, std::vector<int>& out_key) {
            out_key.clear();
            for (int f : neg_vec) {
                if (is_orig_derived(f)) out_key.push_back(f << 1);
            }
            if (out_key.size() > 1) {
                std::sort(out_key.begin(), out_key.end());
            }
        };

        for (std::size_t oi = 0; oi < task_.operators.size(); ++oi) {
            if ((oi & 4095ULL) == 0ULL) guard_.check_periodic();
            const GroundOperator& op = task_.operators[oi];
            extract_rem_derived(op.neg_pre, key_buf);
            if (key_buf.size() >= 4ULL) ++rem_freq[key_buf];
            for (const CondEffect& ce : op.cond_effects) {
                extract_rem_derived(ce.neg_cond, key_buf);
                if (key_buf.size() >= 4ULL) ++rem_freq[key_buf];
            }
        }

        auto apply_b2_to_cond = [&](std::vector<int>& pos_vec,
                                    std::vector<int>& neg_vec,
                                    bool only_reuse_existing) -> bool {
            extract_rem_derived(neg_vec, key_buf);
            if (key_buf.size() < 2ULL) return true;
            bool eligible = aux_or_map.contains(key_buf);
            if (!eligible && !only_reuse_existing && key_buf.size() >= 4ULL) {
                auto it = rem_freq.find(key_buf);
                if (it != rem_freq.end() && it->second >= 4ULL) {
                    eligible = true;
                }
            }
            if (!eligible) return true;
            const int f_aux = get_or_create_aux_fact(key_buf);
            std::size_t wr = 0;
            for (int f : neg_vec) {
                if (!is_orig_derived(f)) neg_vec[wr++] = f;
            }
            neg_vec.resize(wr);
            neg_vec.push_back(f_aux);
            std::sort(neg_vec.begin(), neg_vec.end());
            neg_vec.erase(std::unique(neg_vec.begin(), neg_vec.end()), neg_vec.end());
            return !has_sorted_intersection(pos_vec, neg_vec);
        };

        apply_and_compact(apply_b2_to_cond);
    }

    // Exact backward goal- and operator-relevance pruning for stratified axioms.
    // Any derived fact never referenced (directly or transitively) by the goal or any
    // operator precondition/conditional-effect condition cannot affect transitions or goal tests.
    void prune_irrelevant_axioms() {
        if (task_.strata_axioms.empty()) return;
        const int nf = task_.num_facts;
        if (nf <= 0) return;

        std::vector<std::uint8_t> relevant(static_cast<std::size_t>(nf), 0);
        std::vector<int> q;
        q.reserve(256);

        auto mark_fact = [&](int fid) {
            if (fid < 0 || fid >= nf) return;
            const int pid = fact_id_to_atom_[static_cast<std::size_t>(fid)].first;
            if (!is_derived_[static_cast<std::size_t>(pid)]) return;
            if (!relevant[static_cast<std::size_t>(fid)]) {
                relevant[static_cast<std::size_t>(fid)] = 1;
                q.push_back(fid);
            }
        };

        std::vector<std::uint8_t> node_visited(task_.cond_nodes.size(), 0);
        auto mark_cond = [&](auto& self, int node_idx) -> void {
            if (node_idx < 2 || static_cast<std::size_t>(node_idx) >= task_.cond_nodes.size()) return;
            if (node_visited[static_cast<std::size_t>(node_idx)]) return;
            node_visited[static_cast<std::size_t>(node_idx)] = 1;
            const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(node_idx)];
            if (cn.kind == CondNode::Kind::Atom) {
                mark_fact(cn.fact_id);
            } else {
                for (int ch : cn.children) self(self, ch);
            }
        };

        for (int f : task_.goal_pos) mark_fact(f);
        for (int f : task_.goal_neg) mark_fact(f);
        mark_cond(mark_cond, task_.goal_extra_cond);
        for (const auto& op : task_.operators) {
            for (int f : op.pos_pre) mark_fact(f);
            for (int f : op.neg_pre) mark_fact(f);
            mark_cond(mark_cond, op.extra_cond);
            for (const auto& ce : op.cond_effects) {
                for (int f : ce.pos_cond) mark_fact(f);
                for (int f : ce.neg_cond) mark_fact(f);
                mark_cond(mark_cond, ce.extra_cond);
            }
        }

        // Index axioms by head fact ID
        std::vector<std::vector<std::pair<int, int>>> head_to_ax(static_cast<std::size_t>(nf));
        for (std::size_t s = 0; s < task_.strata_axioms.size(); ++s) {
            for (std::size_t i = 0; i < task_.strata_axioms[s].size(); ++i) {
                const int hf = task_.strata_axioms[s][i].head_fact_id;
                if (hf >= 0 && hf < nf) {
                    head_to_ax[static_cast<std::size_t>(hf)].emplace_back(
                        static_cast<int>(s), static_cast<int>(i));
                }
            }
        }

        for (std::size_t qi = 0; qi < q.size(); ++qi) {
            if ((qi & 4095ULL) == 0ULL) guard_.check_periodic();
            const int df = q[qi];
            for (const auto& [s, idx] : head_to_ax[static_cast<std::size_t>(df)]) {
                const auto& ax =
                    task_.strata_axioms[static_cast<std::size_t>(s)][static_cast<std::size_t>(idx)];
                for (int f : ax.pos_cond) mark_fact(f);
                for (int f : ax.neg_cond) mark_fact(f);
                mark_cond(mark_cond, ax.extra_cond);
            }
        }

        for (auto& stratum : task_.strata_axioms) {
            std::size_t wr = 0;
            for (std::size_t i = 0; i < stratum.size(); ++i) {
                const int hf = stratum[i].head_fact_id;
                if (hf >= 0 && hf < nf && relevant[static_cast<std::size_t>(hf)]) {
                    if (wr != i) stratum[wr] = std::move(stratum[i]);
                    ++wr;
                }
            }
            stratum.resize(wr);
        }

        for (int fid = 0; fid < nf; ++fid) {
            const int pid = fact_id_to_atom_[static_cast<std::size_t>(fid)].first;
            if (is_derived_[static_cast<std::size_t>(pid)] &&
                !relevant[static_cast<std::size_t>(fid)]) {
                fact_is_reachable_[static_cast<std::size_t>(fid)] = false;
            }
        }
    }

    // v24_axioms: DAG-minimal predicate-SCC stratification over surviving ground axioms.
    // Computes SCCs over the predicate dependency graph induced by surviving ground axioms,
    // places every inter-SCC dependency at layer(SCC) >= 1 + layer(SCC'), and keeps acyclic SCCs
    // separate from cyclic SCCs at the same DAG depth. Merges independent parallel predicates
    // at the same depth (e.g. upstream+unsafe at L0, affected+fed at L1) while ensuring every
    // acyclic predicate stays non-recursive (stratum_is_recursive == false), strictly preserving
    // Task::evaluate_axioms, FastAxiomEvaluator (full & incremental DRed), Heuristic, and
    // LandmarkGraph stratification invariants.
    void restratify_axioms_min_layer() {
        if (task_.strata_axioms.empty()) return;

        std::size_t total_ax = 0;
        for (const auto& s : task_.strata_axioms) total_ax += s.size();
        if (total_ax == 0) {
            task_.strata_axioms.clear();
            task_.stratum_is_recursive.clear();
            return;
        }

        std::vector<Axiom> all_axioms;
        all_axioms.reserve(total_ax);
        for (auto& s : task_.strata_axioms) {
            for (auto& ax : s) all_axioms.push_back(std::move(ax));
        }

        const int nf = task_.num_facts;
        const std::size_t num_preds = id_to_pred_.size();
        if (nf <= 0 || num_preds == 0) {
            task_.strata_axioms.clear();
            task_.stratum_is_recursive.clear();
            return;
        }

        std::vector<std::uint8_t> fact_has_head(static_cast<std::size_t>(nf), 0);
        std::vector<int> pred_to_v(num_preds, -1);
        std::vector<int> v_to_pred;
        for (const Axiom& ax : all_axioms) {
            const int h = ax.head_fact_id;
            if (h < 0 || h >= nf) continue;
            fact_has_head[static_cast<std::size_t>(h)] = 1;
            const int pid = fact_id_to_atom_[static_cast<std::size_t>(h)].first;
            if (pid >= 0 && static_cast<std::size_t>(pid) < num_preds &&
                pred_to_v[static_cast<std::size_t>(pid)] < 0) {
                pred_to_v[static_cast<std::size_t>(pid)] = static_cast<int>(v_to_pred.size());
                v_to_pred.push_back(pid);
            }
        }
        const std::size_t V = v_to_pred.size();
        if (V == 0) {
            task_.strata_axioms.clear();
            task_.stratum_is_recursive.clear();
            return;
        }

        // Adjacency list over surviving derived head predicates: edge (u -> v, is_neg) encoded
        // as (v << 1) | (is_neg ? 1 : 0). Only references to facts with a surviving axiom head
        // induce dependencies.
        std::vector<std::vector<int>> adj(V);
        std::vector<std::pair<int, std::uint8_t>> cn_stack;
        std::vector<std::uint8_t> cn_pol_seen;
        std::vector<int> cn_dirty;

        auto fact_dep_v = [&](int fid) noexcept -> int {
            if (fid < 0 || fid >= nf || !fact_has_head[static_cast<std::size_t>(fid)]) return -1;
            const int pid = fact_id_to_atom_[static_cast<std::size_t>(fid)].first;
            if (pid < 0 || static_cast<std::size_t>(pid) >= num_preds) return -1;
            return pred_to_v[static_cast<std::size_t>(pid)];
        };
        auto add_edge = [&](int u, int enc) {
            auto& au = adj[static_cast<std::size_t>(u)];
            if (V <= 64ULL) {
                for (int e : au) {
                    if (e == enc) return;
                }
            }
            au.push_back(enc);
        };

        for (std::size_t ai = 0; ai < all_axioms.size(); ++ai) {
            if ((ai & 4095ULL) == 0ULL) guard_.check_periodic();
            const Axiom& ax = all_axioms[ai];
            const int u = fact_dep_v(ax.head_fact_id);
            if (u < 0) continue;
            for (int p : ax.pos_cond) {
                const int v = fact_dep_v(p);
                if (v >= 0) add_edge(u, v << 1);
            }
            for (int q : ax.neg_cond) {
                const int v = fact_dep_v(q);
                if (v >= 0) add_edge(u, (v << 1) | 1);
            }
            if (ax.extra_cond >= 0 &&
                static_cast<std::size_t>(ax.extra_cond) < task_.cond_nodes.size()) {
                if (cn_pol_seen.size() < task_.cond_nodes.size()) {
                    cn_pol_seen.assign(task_.cond_nodes.size(), 0);
                }
                cn_stack.clear();
                cn_dirty.clear();
                cn_stack.emplace_back(ax.extra_cond, static_cast<std::uint8_t>(0));
                cn_pol_seen[static_cast<std::size_t>(ax.extra_cond)] = 1;
                cn_dirty.push_back(ax.extra_cond);
                while (!cn_stack.empty()) {
                    const auto [nid, neg] = cn_stack.back();
                    cn_stack.pop_back();
                    const CondNode& cn = task_.cond_nodes[static_cast<std::size_t>(nid)];
                    if (cn.kind == CondNode::Kind::Atom) {
                        const int v = fact_dep_v(cn.fact_id);
                        if (v >= 0) add_edge(u, (v << 1) | static_cast<int>(neg));
                    } else if (cn.kind == CondNode::Kind::Not) {
                        const std::uint8_t nneg = neg ^ 1U;
                        const std::uint8_t bit = nneg ? 2U : 1U;
                        for (int ch : cn.children) {
                            if (ch >= 0 && static_cast<std::size_t>(ch) < task_.cond_nodes.size() &&
                                !(cn_pol_seen[static_cast<std::size_t>(ch)] & bit)) {
                                if (cn_pol_seen[static_cast<std::size_t>(ch)] == 0) {
                                    cn_dirty.push_back(ch);
                                }
                                cn_pol_seen[static_cast<std::size_t>(ch)] |= bit;
                                cn_stack.emplace_back(ch, nneg);
                            }
                        }
                    } else if (cn.kind == CondNode::Kind::And || cn.kind == CondNode::Kind::Or) {
                        const std::uint8_t bit = neg ? 2U : 1U;
                        for (int ch : cn.children) {
                            if (ch >= 0 && static_cast<std::size_t>(ch) < task_.cond_nodes.size() &&
                                !(cn_pol_seen[static_cast<std::size_t>(ch)] & bit)) {
                                if (cn_pol_seen[static_cast<std::size_t>(ch)] == 0) {
                                    cn_dirty.push_back(ch);
                                }
                                cn_pol_seen[static_cast<std::size_t>(ch)] |= bit;
                                cn_stack.emplace_back(ch, neg);
                            }
                        }
                    }
                }
                for (int d : cn_dirty) cn_pol_seen[static_cast<std::size_t>(d)] = 0;
            }
        }

        for (std::size_t u = 0; u < V; ++u) {
            auto& au = adj[u];
            if (au.size() > 1) {
                std::sort(au.begin(), au.end());
                au.erase(std::unique(au.begin(), au.end()), au.end());
            }
        }

        // Iterative Tarjan's SCC: because edges point u -> v (u depends on v),
        // SCCs are emitted in exact dependency topological order (scc_id[v] < scc_id[u]).
        std::vector<int> t_index(V, -1);
        std::vector<int> t_lowlink(V, 0);
        std::vector<std::uint8_t> t_on_stack(V, 0);
        std::vector<int> tarjan_stack;
        std::vector<std::pair<int, std::size_t>> call_stack;
        std::vector<int> scc_id(V, -1);
        std::vector<std::vector<int>> sccs;
        tarjan_stack.reserve(V);
        int next_idx = 0;

        for (std::size_t start = 0; start < V; ++start) {
            if (t_index[start] != -1) continue;
            t_index[start] = t_lowlink[start] = next_idx++;
            t_on_stack[start] = 1;
            tarjan_stack.push_back(static_cast<int>(start));
            call_stack.emplace_back(static_cast<int>(start), 0ULL);

            while (!call_stack.empty()) {
                const int u = call_stack.back().first;
                const std::size_t uidx = static_cast<std::size_t>(u);
                std::size_t& ei = call_stack.back().second;
                if (ei < adj[uidx].size()) {
                    const int v = adj[uidx][ei++] >> 1;
                    const std::size_t vidx = static_cast<std::size_t>(v);
                    if (t_index[vidx] == -1) {
                        t_index[vidx] = t_lowlink[vidx] = next_idx++;
                        t_on_stack[vidx] = 1;
                        tarjan_stack.push_back(v);
                        call_stack.emplace_back(v, 0ULL);
                    } else if (t_on_stack[vidx]) {
                        t_lowlink[uidx] = std::min(t_lowlink[uidx], t_index[vidx]);
                    }
                } else {
                    call_stack.pop_back();
                    if (!call_stack.empty()) {
                        const std::size_t pidx = static_cast<std::size_t>(call_stack.back().first);
                        t_lowlink[pidx] = std::min(t_lowlink[pidx], t_lowlink[uidx]);
                    }
                    if (t_lowlink[uidx] == t_index[uidx]) {
                        const int cid = static_cast<int>(sccs.size());
                        sccs.emplace_back();
                        while (true) {
                            const int w = tarjan_stack.back();
                            tarjan_stack.pop_back();
                            t_on_stack[static_cast<std::size_t>(w)] = 0;
                            scc_id[static_cast<std::size_t>(w)] = cid;
                            sccs.back().push_back(w);
                            if (w == u) break;
                        }
                    }
                }
            }
        }

        // DAG-minimal layer DP over SCCs in topological order: every inter-SCC edge (c != cv)
        // increments layer by +1 so distinct SCCs never collapse into a spurious recursive layer.
        std::vector<std::uint8_t> scc_is_cyclic(sccs.size(), 0);
        std::vector<int> scc_layer(sccs.size(), 0);
        int max_layer = 0;
        for (std::size_t c = 0; c < sccs.size(); ++c) {
            bool cyclic = (sccs[c].size() > 1);
            int layer = 0;
            for (int u : sccs[c]) {
                for (int enc : adj[static_cast<std::size_t>(u)]) {
                    const int v = enc >> 1;
                    const bool is_neg = (enc & 1) != 0;
                    const int cv = scc_id[static_cast<std::size_t>(v)];
                    if (cv == static_cast<int>(c)) {
                        if (is_neg) {
                            throw UnsupportedFeatureException(
                                "unstratifiable negative dependency cycle in ground axioms");
                        }
                        cyclic = true;
                        continue;
                    }
                    const int req = scc_layer[static_cast<std::size_t>(cv)] + 1;
                    if (req > layer) layer = req;
                }
            }
            scc_is_cyclic[c] = cyclic ? 1 : 0;
            scc_layer[c] = layer;
            if (layer > max_layer) max_layer = layer;
        }

        // Split any DAG layer containing both acyclic and cyclic SCCs into two consecutive
        // strata (acyclic first, cyclic second — valid because distinct SCCs at the same DAG
        // depth have no inter-SCC edges), so acyclic predicates stay non-recursive.
        const std::size_t raw_layers = static_cast<std::size_t>(max_layer + 1);
        std::vector<std::uint8_t> layer_has_acyclic(raw_layers, 0);
        std::vector<std::uint8_t> layer_has_cyclic(raw_layers, 0);
        for (std::size_t c = 0; c < sccs.size(); ++c) {
            const std::size_t L = static_cast<std::size_t>(scc_layer[c]);
            if (scc_is_cyclic[c]) layer_has_cyclic[L] = 1;
            else layer_has_acyclic[L] = 1;
        }
        std::vector<int> layer_acyc_stratum(raw_layers, -1);
        std::vector<int> layer_cyc_stratum(raw_layers, -1);
        std::vector<bool> new_recursive;
        new_recursive.reserve(raw_layers);
        for (std::size_t L = 0; L < raw_layers; ++L) {
            if (layer_has_acyclic[L]) {
                layer_acyc_stratum[L] = static_cast<int>(new_recursive.size());
                new_recursive.push_back(false);
            }
            if (layer_has_cyclic[L]) {
                layer_cyc_stratum[L] = static_cast<int>(new_recursive.size());
                new_recursive.push_back(true);
            }
        }
        std::vector<int> scc_stratum(sccs.size(), 0);
        for (std::size_t c = 0; c < sccs.size(); ++c) {
            const std::size_t L = static_cast<std::size_t>(scc_layer[c]);
            scc_stratum[c] = scc_is_cyclic[c] ? layer_cyc_stratum[L] : layer_acyc_stratum[L];
        }

        std::vector<std::vector<Axiom>> new_strata(new_recursive.size());
        for (Axiom& ax : all_axioms) {
            const int u = fact_dep_v(ax.head_fact_id);
            if (u < 0) continue;
            const int S = scc_stratum[static_cast<std::size_t>(scc_id[static_cast<std::size_t>(u)])];
            new_strata[static_cast<std::size_t>(S)].push_back(std::move(ax));
        }

        task_.strata_axioms = std::move(new_strata);
        task_.stratum_is_recursive = std::move(new_recursive);
    }

    void remap_base_and_derived_facts() {
        const int old_num_facts = task_.num_facts;
        std::vector<bool> fact_used(static_cast<std::size_t>(old_num_facts), false);
        auto mark_used = [&](int fid) {
            if (fid >= 0 && fid < old_num_facts) {
                fact_used[static_cast<std::size_t>(fid)] = true;
            }
        };

        for (int fid = 0; fid < old_num_facts; ++fid) {
            if (fact_is_reachable_[static_cast<std::size_t>(fid)]) {
                fact_used[static_cast<std::size_t>(fid)] = true;
            }
        }
        for (int fid : init_fluent_fact_ids_) mark_used(fid);
        for (int fid : task_.goal_pos) mark_used(fid);
        for (int fid : task_.goal_neg) mark_used(fid);
        for (const CondNode& cn : task_.cond_nodes) {
            if (cn.kind == CondNode::Kind::Atom) mark_used(cn.fact_id);
        }
        for (const GroundOperator& op : task_.operators) {
            for (int fid : op.pos_pre) mark_used(fid);
            for (int fid : op.neg_pre) mark_used(fid);
            for (int fid : op.add_effects) mark_used(fid);
            for (int fid : op.del_effects) mark_used(fid);
            for (const CondEffect& ce : op.cond_effects) {
                for (int fid : ce.pos_cond) mark_used(fid);
                for (int fid : ce.neg_cond) mark_used(fid);
                for (int fid : ce.adds) mark_used(fid);
                for (int fid : ce.dels) mark_used(fid);
            }
        }
        for (const auto& stratum : task_.strata_axioms) {
            for (const Axiom& ax : stratum) {
                mark_used(ax.head_fact_id);
                for (int fid : ax.pos_cond) mark_used(fid);
                for (int fid : ax.neg_cond) mark_used(fid);
            }
        }

        std::vector<int> remap(static_cast<std::size_t>(old_num_facts), -1);

        int next_id = 0;
        for (int fid = 0; fid < old_num_facts; ++fid) {
            if (!fact_used[static_cast<std::size_t>(fid)]) continue;
            int pid = fact_id_to_atom_[static_cast<std::size_t>(fid)].first;
            if (!is_derived_[static_cast<std::size_t>(pid)]) {
                remap[static_cast<std::size_t>(fid)] = next_id++;
            }
        }
        task_.num_base_facts = next_id;

        for (int fid = 0; fid < old_num_facts; ++fid) {
            if (!fact_used[static_cast<std::size_t>(fid)]) continue;
            int pid = fact_id_to_atom_[static_cast<std::size_t>(fid)].first;
            if (is_derived_[static_cast<std::size_t>(pid)]) {
                remap[static_cast<std::size_t>(fid)] = next_id++;
            }
        }
        task_.num_facts = next_id;

        auto remap_vec = [&](std::vector<int>& v) {
            for (int& fid : v) {
                fid = remap[static_cast<std::size_t>(fid)];
            }
            std::sort(v.begin(), v.end());
            v.erase(std::unique(v.begin(), v.end()), v.end());
        };

        std::vector<std::string> new_fact_names(static_cast<std::size_t>(task_.num_facts));
        for (int fid = 0; fid < old_num_facts; ++fid) {
            const int mapped = remap[static_cast<std::size_t>(fid)];
            if (mapped >= 0) {
                new_fact_names[static_cast<std::size_t>(mapped)] =
                    std::move(task_.fact_names[static_cast<std::size_t>(fid)]);
            }
        }
        task_.fact_names = std::move(new_fact_names);

        task_.initial_state = WorkingState(task_.num_facts);
        for (int old_fid : init_fluent_fact_ids_) {
            task_.initial_state.set(remap[static_cast<std::size_t>(old_fid)]);
        }

        for (CondNode& cn : task_.cond_nodes) {
            if (cn.kind == CondNode::Kind::Atom && cn.fact_id >= 0) {
                cn.fact_id = remap[static_cast<std::size_t>(cn.fact_id)];
            }
        }

        for (GroundOperator& op : task_.operators) {
            remap_vec(op.pos_pre);
            remap_vec(op.neg_pre);
            remap_vec(op.add_effects);
            remap_vec(op.del_effects);
            for (CondEffect& ce : op.cond_effects) {
                remap_vec(ce.pos_cond);
                remap_vec(ce.neg_cond);
                remap_vec(ce.adds);
                remap_vec(ce.dels);
            }
        }

        for (auto& stratum : task_.strata_axioms) {
            for (Axiom& ax : stratum) {
                ax.head_fact_id = remap[static_cast<std::size_t>(ax.head_fact_id)];
                remap_vec(ax.pos_cond);
                remap_vec(ax.neg_cond);
            }
        }

        remap_vec(task_.goal_pos);
        remap_vec(task_.goal_neg);
    }

    void compact_cond_nodes() {
        const std::size_t n = task_.cond_nodes.size();
        if (n <= 2) return;

        std::vector<bool> used(n, false);
        used[NODE_TRUE] = true;
        used[NODE_FALSE] = true;

        std::vector<int> stack;
        auto mark_root = [&](int idx) {
            if (idx >= 2 && !used[static_cast<std::size_t>(idx)]) {
                used[static_cast<std::size_t>(idx)] = true;
                stack.push_back(idx);
            }
        };

        mark_root(task_.goal_extra_cond);
        for (const auto& op : task_.operators) {
            mark_root(op.extra_cond);
            for (const auto& ce : op.cond_effects) {
                mark_root(ce.extra_cond);
            }
        }
        for (const auto& stratum : task_.strata_axioms) {
            for (const auto& ax : stratum) {
                mark_root(ax.extra_cond);
            }
        }

        while (!stack.empty()) {
            int cur = stack.back();
            stack.pop_back();
            for (int child : task_.cond_nodes[static_cast<std::size_t>(cur)].children) {
                if (child >= 2 && !used[static_cast<std::size_t>(child)]) {
                    used[static_cast<std::size_t>(child)] = true;
                    stack.push_back(child);
                }
            }
        }

        std::vector<int> node_remap(n, -1);
        std::vector<CondNode> compacted;
        for (std::size_t i = 0; i < n; ++i) {
            if (used[i]) {
                node_remap[i] = static_cast<int>(compacted.size());
                compacted.push_back(std::move(task_.cond_nodes[i]));
            }
        }
        for (CondNode& cn : compacted) {
            for (int& child : cn.children) {
                child = node_remap[static_cast<std::size_t>(child)];
            }
        }
        task_.cond_nodes = std::move(compacted);

        auto remap_root = [&](int& idx) {
            if (idx >= 0) {
                idx = node_remap[static_cast<std::size_t>(idx)];
            }
        };
        remap_root(task_.goal_extra_cond);
        for (auto& op : task_.operators) {
            remap_root(op.extra_cond);
            for (auto& ce : op.cond_effects) {
                remap_root(ce.extra_cond);
            }
        }
        for (auto& stratum : task_.strata_axioms) {
            for (auto& ax : stratum) {
                remap_root(ax.extra_cond);
            }
        }
    }

    // v28_split_ground: Exact all-or-nothing DNF precondition flattening for non-axiom tasks
    // whose operators carry small disjunctive extra_cond trees (including operators with CEs).
    // Replacing an operator with its contradiction- and subsumption-pruned DNF branches preserves
    // the exact state transition system while unlocking h^2, FDR, landmarks, and native RPGs.
    void flatten_small_dnf_preconditions() {
        if (!v28_split_ground_ || task_.has_axioms() || task_.goal_extra_cond >= 0) return;
        // Non-CE disjunctive preconditions are already normalized at search time by
        // normalize_small_or_preconditions (and unit tests verify extra_cond preservation on
        // non-CE tasks). Activate grounder-level DNF flattening specifically when at least one
        // operator carries BOTH a disjunctive extra_cond AND conditional effects.
        bool any_extra_ce_op = false;
        for (const auto& op : task_.operators) {
            if (op.extra_cond >= 0 && !op.cond_effects.empty()) any_extra_ce_op = true;
            for (const auto& ce : op.cond_effects) {
                if (ce.extra_cond >= 0) return;
            }
        }
        if (!any_extra_ce_op) return;

        struct DnfBranch {
            std::vector<int> pos;
            std::vector<int> neg;
        };
        auto normalize_branch = [](DnfBranch& b) -> bool {
            if (b.pos.size() > 1ULL) {
                std::sort(b.pos.begin(), b.pos.end());
                b.pos.erase(std::unique(b.pos.begin(), b.pos.end()), b.pos.end());
            }
            if (b.neg.size() > 1ULL) {
                std::sort(b.neg.begin(), b.neg.end());
                b.neg.erase(std::unique(b.neg.begin(), b.neg.end()), b.neg.end());
            }
            for (int f : b.pos) {
                if (std::binary_search(b.neg.begin(), b.neg.end(), f)) return false;
            }
            return true;
        };
        auto subsumes = [](const DnfBranch& a, const DnfBranch& b) -> bool {
            return a.pos.size() <= b.pos.size() && a.neg.size() <= b.neg.size() &&
                   std::includes(b.pos.begin(), b.pos.end(), a.pos.begin(), a.pos.end()) &&
                   std::includes(b.neg.begin(), b.neg.end(), a.neg.begin(), a.neg.end());
        };
        auto prune_subsumed = [&](std::vector<DnfBranch>& brs) {
            if (brs.size() <= 1ULL) return;
            std::sort(brs.begin(), brs.end(), [](const DnfBranch& a, const DnfBranch& b) {
                const std::size_t sa = a.pos.size() + a.neg.size();
                const std::size_t sb = b.pos.size() + b.neg.size();
                if (sa != sb) return sa < sb;
                if (a.pos != b.pos) return a.pos < b.pos;
                return a.neg < b.neg;
            });
            std::vector<DnfBranch> kept;
            kept.reserve(brs.size());
            for (auto& b : brs) {
                bool covered = false;
                for (const auto& k : kept) {
                    if (subsumes(k, b)) {
                        covered = true;
                        break;
                    }
                }
                if (!covered) kept.push_back(std::move(b));
            }
            brs.swap(kept);
        };

        constexpr int kMaxBranchesPerOp = 64;
        constexpr std::size_t kMaxAddedOps = 8192ULL;

        auto expand_dnf = [&](auto& self, int nid, std::vector<DnfBranch>& out) -> bool {
            out.clear();
            if (nid < 0) {
                out.emplace_back();
                return true;
            }
            const CondNode& n = task_.cond_nodes[static_cast<std::size_t>(nid)];
            switch (n.kind) {
                case CondNode::Kind::True:
                    out.emplace_back();
                    return true;
                case CondNode::Kind::False:
                    return true;
                case CondNode::Kind::Atom:
                    out.push_back(DnfBranch{{n.fact_id}, {}});
                    return true;
                case CondNode::Kind::Not: {
                    if (n.children.size() != 1ULL) return false;
                    const CondNode& ch = task_.cond_nodes[static_cast<std::size_t>(n.children[0])];
                    if (ch.kind != CondNode::Kind::Atom) return false;
                    out.push_back(DnfBranch{{}, {ch.fact_id}});
                    return true;
                }
                case CondNode::Kind::Or: {
                    for (int c : n.children) {
                        std::vector<DnfBranch> sub;
                        if (!self(self, c, sub)) return false;
                        for (auto& b : sub) out.push_back(std::move(b));
                        if (static_cast<int>(out.size()) > kMaxBranchesPerOp * 4) {
                            prune_subsumed(out);
                        }
                        if (static_cast<int>(out.size()) > kMaxBranchesPerOp * 2) return false;
                    }
                    prune_subsumed(out);
                    return static_cast<int>(out.size()) <= kMaxBranchesPerOp;
                }
                case CondNode::Kind::And: {
                    out.emplace_back();
                    for (int c : n.children) {
                        std::vector<DnfBranch> sub;
                        if (!self(self, c, sub)) return false;
                        if (sub.empty()) {
                            out.clear();
                            return true;
                        }
                        std::vector<DnfBranch> nxt;
                        for (const auto& a : out) {
                            for (const auto& b : sub) {
                                DnfBranch m = a;
                                m.pos.insert(m.pos.end(), b.pos.begin(), b.pos.end());
                                m.neg.insert(m.neg.end(), b.neg.begin(), b.neg.end());
                                if (normalize_branch(m)) {
                                    nxt.push_back(std::move(m));
                                    if (static_cast<int>(nxt.size()) > kMaxBranchesPerOp * 8) {
                                        return false;
                                    }
                                }
                            }
                        }
                        prune_subsumed(nxt);
                        if (static_cast<int>(nxt.size()) > kMaxBranchesPerOp) return false;
                        out.swap(nxt);
                        if (out.empty()) return true;
                    }
                    return true;
                }
            }
            return false;
        };

        std::vector<GroundOperator> new_ops;
        new_ops.reserve(task_.operators.size() + 256ULL);
        std::size_t added_ops = 0ULL;
        std::vector<DnfBranch> brs;
        std::vector<DnfBranch> merged;

        for (const auto& op : task_.operators) {
            if (op.extra_cond < 0) {
                new_ops.push_back(op);
                continue;
            }
            guard_.check_periodic();
            if (!expand_dnf(expand_dnf, op.extra_cond, brs)) {
                return; // All-or-nothing: abort without mutating task_.operators
            }
            merged.clear();
            merged.reserve(brs.size());
            for (auto& b : brs) {
                b.pos.insert(b.pos.end(), op.pos_pre.begin(), op.pos_pre.end());
                b.neg.insert(b.neg.end(), op.neg_pre.begin(), op.neg_pre.end());
                if (normalize_branch(b)) {
                    merged.push_back(std::move(b));
                }
            }
            prune_subsumed(merged);
            if (static_cast<int>(merged.size()) > kMaxBranchesPerOp) {
                return;
            }
            if (merged.size() > 1ULL) {
                added_ops += (merged.size() - 1ULL);
                if (added_ops > kMaxAddedOps) return;
            }
            for (auto& b : merged) {
                GroundOperator copy = op;
                copy.extra_cond = -1;
                copy.pos_pre = std::move(b.pos);
                copy.neg_pre = std::move(b.neg);
                new_ops.push_back(std::move(copy));
            }
        }

        task_.operators.swap(new_ops);
    }

    void release_temporary_tables() {
        decltype(has_partial_static_)().swap(has_partial_static_);
        decltype(has_partial_add_bound_)().swap(has_partial_add_bound_);
        decltype(mod_obj_bits_)().swap(mod_obj_bits_);
        decltype(var_add_obj_bits_)().swap(var_add_obj_bits_);
        decltype(partial_init_sets_)().swap(partial_init_sets_);
        decltype(partial_static_tuples_)().swap(partial_static_tuples_);
        decltype(partial_static_arg_index_)().swap(partial_static_arg_index_);
        decltype(fixed_pos_sets_)().swap(fixed_pos_sets_);
        decltype(fixed_pos_tuples_)().swap(fixed_pos_tuples_);
        decltype(fixed_pos_arg_index_)().swap(fixed_pos_arg_index_);
        decltype(fact_map_)().swap(fact_map_);
        seen_ground_ops_.clear_and_free();
        seen_ground_axioms_.clear_and_free();
        seen_projected_ops_.clear_and_free();
        decltype(action_has_pure_witness_)().swap(action_has_pure_witness_);
        decltype(action_non_witness_params_)().swap(action_non_witness_params_);
        decltype(proj_key_buf_)().swap(proj_key_buf_);
        decltype(compiled_actions_)().swap(compiled_actions_);
        decltype(join_best_tidx_)().swap(join_best_tidx_);
        std::string().swap(fact_name_buf_);
        std::string().swap(op_name_buf_);
        std::vector<int>().swap(cost_args_buf_);
        decltype(static_fact_sets_)().swap(static_fact_sets_);
        decltype(static_tuples_)().swap(static_tuples_);
        decltype(static_arg_index_)().swap(static_arg_index_);
        decltype(init_fluents_)().swap(init_fluents_);
        decltype(init_fluent_fact_ids_)().swap(init_fluent_fact_ids_);
        decltype(fact_is_reachable_)().swap(fact_is_reachable_);
        decltype(fact_id_to_atom_)().swap(fact_id_to_atom_);
        decltype(atom_node_cache_)().swap(atom_node_cache_);
        decltype(not_atom_node_cache_)().swap(not_atom_node_cache_);
        decltype(reachable_fluent_tuples_)().swap(reachable_fluent_tuples_);
        decltype(fluent_arg_index_)().swap(fluent_arg_index_);
        decltype(newly_reachable_queue_)().swap(newly_reachable_queue_);
        decltype(action_infos_)().swap(action_infos_);
        decltype(derived_rules_)().swap(derived_rules_);
        decltype(pred_to_action_triggers_)().swap(pred_to_action_triggers_);
        decltype(pred_to_derived_triggers_)().swap(pred_to_derived_triggers_);
        decltype(pending_ce_pool_)().swap(pending_ce_pool_);
        decltype(deferred_ce_pool_)().swap(deferred_ce_pool_);
        decltype(pending_ces_by_fact_)().swap(pending_ces_by_fact_);
        decltype(join_tuple_buf_)().swap(join_tuple_buf_);
        decltype(join_atom_key_.args)().swap(join_atom_key_.args);
        decltype(join_cand_buf_)().swap(join_cand_buf_);
        decltype(join_local_cands_)().swap(join_local_cands_);
        decltype(join_filtered_)().swap(join_filtered_);
        decltype(join_best_cands_)().swap(join_best_cands_);
        decltype(op_key_buf_)().swap(op_key_buf_);
        decltype(ax_key_buf_)().swap(ax_key_buf_);
        decltype(trig_assigned_buf_)().swap(trig_assigned_buf_);
        decltype(cur_fact_args_)().swap(cur_fact_args_);
        decltype(pred_goal_only_)().swap(pred_goal_only_);
        decltype(pred_pure_monotone_)().swap(pred_pure_monotone_);
        decltype(goal_pos_tuples_)().swap(goal_pos_tuples_);
    }
};

// ============================================================================
// Pre-Grounding Treewidth Action-Schema Splitting (v25)
// Strictly domain-independent parameter-graph separator decomposition (|I| <= 1)
// preserving 1-to-1 plan equivalence, exact costs, and pure STRIPS semantics.
// ============================================================================

struct SplitParsedAtom {
    int pred_id = -1;
    std::vector<TopLevelAtom::ArgRef> args;
    std::uint32_t var_mask = 0;
};

struct SplitCostOp {
    std::shared_ptr<const Effect> eff_ptr;
    std::uint32_t var_mask = 0;
};

struct SplitStaticOr {
    std::shared_ptr<const Formula> formula_ptr;
    std::vector<SplitParsedAtom> disjuncts;
    std::uint32_t var_mask = 0;
};

struct SplitParsedAction {
    bool valid = false;
    bool always_false = false;
    std::vector<SplitParsedAtom> static_pos;
    std::vector<SplitParsedAtom> static_neg;
    std::vector<SplitStaticOr> static_ors;
    std::vector<SplitParsedAtom> fluent_pos_pre;
    std::vector<SplitParsedAtom> fluent_neg_pre;
    std::vector<TopLevelEq> eqs;
    std::vector<TopLevelNeq> neqs;
    std::vector<SplitParsedAtom> adds;
    std::vector<SplitParsedAtom> dels;
    std::vector<SplitCostOp> cost_ops;
};

bool collect_num_expr_param_mask(const NumExpr* ne,
                                 const std::unordered_map<std::string, int>& param_to_idx,
                                 const std::unordered_map<std::string, int>& obj_to_id,
                                 std::uint32_t& mask) {
    if (!ne) return true;
    if (ne->kind == NumExpr::Kind::Fluent) {
        for (const auto& t : ne->fluent_args) {
            if (t.is_var) {
                auto it = param_to_idx.find(t.name);
                if (it == param_to_idx.end()) return false;
                mask |= (1U << static_cast<unsigned int>(it->second));
            } else if (!obj_to_id.contains(t.name)) {
                return false;
            }
        }
    }
    for (const auto& c : ne->children) {
        if (!collect_num_expr_param_mask(c.get(), param_to_idx, obj_to_id, mask)) {
            return false;
        }
    }
    return true;
}

bool is_action_ast_simple_splittable(const ActionDecl& act, std::size_t min_arity = 5ULL) {
    if (act.params.size() < min_arity || act.params.size() > 24ULL) return false;
    std::unordered_set<std::string> pnames;
    pnames.reserve(act.params.size() * 2ULL);
    for (const auto& p : act.params) {
        if (!pnames.insert(p.name).second) return false;
    }

    auto check_pre = [](auto& self, const Formula* f, bool neg) -> bool {
        if (!f) return true;
        switch (f->kind) {
            case Formula::Kind::True:
            case Formula::Kind::False:
            case Formula::Kind::Atom:
            case Formula::Kind::Equals:
                return true;
            case Formula::Kind::Not:
                if (f->children.empty()) return true;
                return self(self, f->children[0].get(), !neg);
            case Formula::Kind::And:
                if (neg) return false;
                for (const auto& c : f->children) {
                    if (!self(self, c.get(), false)) return false;
                }
                return true;
            case Formula::Kind::Or:
                if (neg) {
                    for (const auto& c : f->children) {
                        if (!self(self, c.get(), true)) return false;
                    }
                    return true;
                }
                // Allow positive Or only if non-empty and every disjunct is a plain Atom
                // (verified static once static predicates are computed).
                if (f->children.empty() || f->children.size() > 16ULL) return false;
                for (const auto& c : f->children) {
                    if (!c || c->kind != Formula::Kind::Atom) return false;
                }
                return true;
            default:
                return false;
        }
    };
    if (!check_pre(check_pre, act.precondition.get(), false)) return false;

    auto check_eff = [](auto& self, const Effect* e) -> bool {
        if (!e) return true;
        switch (e->kind) {
            case Effect::Kind::Empty:
            case Effect::Kind::Atom:
            case Effect::Kind::NotAtom:
                return true;
            case Effect::Kind::And:
                for (const auto& c : e->children) {
                    if (!self(self, c.get())) return false;
                }
                return true;
            case Effect::Kind::NumericOp:
                return e->num_op == "increase" && e->fluent_name == "total-cost" &&
                       e->fluent_args.empty() && e->num_expr != nullptr;
            default:
                return false;
        }
    };
    return check_eff(check_eff, act.effect.get());
}

std::shared_ptr<const Formula> make_split_atom_formula(const std::string& pred,
                                                       std::vector<Term> args) {
    auto f = std::make_shared<Formula>();
    f->kind = Formula::Kind::Atom;
    f->atom.predicate = pred;
    f->atom.args = std::move(args);
    return f;
}

std::shared_ptr<const Formula> make_split_not_formula(std::shared_ptr<const Formula> child) {
    auto f = std::make_shared<Formula>();
    f->kind = Formula::Kind::Not;
    f->children.push_back(std::move(child));
    return f;
}

std::shared_ptr<const Formula> make_split_eq_formula(Term lhs, Term rhs) {
    auto f = std::make_shared<Formula>();
    f->kind = Formula::Kind::Equals;
    f->eq_lhs = std::move(lhs);
    f->eq_rhs = std::move(rhs);
    return f;
}

std::shared_ptr<const Formula> make_split_and_formula(
    std::vector<std::shared_ptr<const Formula>> children) {
    if (children.empty()) return make_bool_formula(true);
    if (children.size() == 1ULL) return children[0];
    auto f = std::make_shared<Formula>();
    f->kind = Formula::Kind::And;
    f->children = std::move(children);
    return f;
}

std::shared_ptr<const Effect> make_split_atom_effect(const std::string& pred,
                                                     std::vector<Term> args,
                                                     bool is_del) {
    auto e = std::make_shared<Effect>();
    e->kind = is_del ? Effect::Kind::NotAtom : Effect::Kind::Atom;
    e->atom.predicate = pred;
    e->atom.args = std::move(args);
    return e;
}

std::shared_ptr<const Effect> make_split_zero_cost_effect() {
    auto ne = std::make_shared<NumExpr>();
    ne->kind = NumExpr::Kind::Number;
    ne->number_val = 0.0;
    auto e = std::make_shared<Effect>();
    e->kind = Effect::Kind::NumericOp;
    e->num_op = "increase";
    e->fluent_name = "total-cost";
    e->num_expr = std::move(ne);
    return e;
}

std::shared_ptr<const Effect> make_split_and_effect(
    std::vector<std::shared_ptr<const Effect>> children) {
    if (children.empty()) {
        auto e = std::make_shared<Effect>();
        e->kind = Effect::Kind::Empty;
        return e;
    }
    if (children.size() == 1ULL) return children[0];
    auto e = std::make_shared<Effect>();
    e->kind = Effect::Kind::And;
    e->children = std::move(children);
    return e;
}

struct SplitConfig {
    std::size_t min_arity = 5ULL;
    double min_est_threshold = 8192.0;          // 2^13
    double max_ratio = 0.25;                    // >= 4x estimated op reduction
    std::size_t max_lock_per_pred = 128ULL;     // 2^7
    std::size_t max_total_lock_facts = 256ULL;  // 2^8
    bool allow_0var_iface = true;               // v28: disable 0-var cuts below 1M to preserve carrier coupling
    bool allow_2var_iface = false;              // v26: 2-variable separator interfaces
    bool allow_low_0var_est = false;            // v26: allow est>=2048 & ratio<=0.15 for 0-var cuts
    bool use_v28_irreflexive = false;           // v28: irreflexive/asymmetric static binary neq inference
    const std::unordered_set<std::string>* only_actions = nullptr;
};

bool try_split_action_schemas(const DomainAST& domain,
                              const ProblemAST& problem,
                              ResourceGuard& guard,
                              DomainAST& out_domain,
                              ProblemAST& out_problem,
                              SplitActionPlanMap& out_map,
                              const SplitConfig& cfg = SplitConfig{},
                              std::size_t* out_lock_facts = nullptr) {
    if (out_lock_facts) *out_lock_facts = 0ULL;
    if (!domain.derived_predicates.empty()) return false;
    if (cfg.max_total_lock_facts < 2ULL) return false;

    std::vector<std::uint8_t> act_eligible(domain.actions.size(), 0);
    bool any_eligible = false;
    for (std::size_t aid = 0; aid < domain.actions.size(); ++aid) {
        if (cfg.only_actions && !cfg.only_actions->contains(domain.actions[aid].name)) continue;
        if (is_action_ast_simple_splittable(domain.actions[aid], cfg.min_arity)) {
            act_eligible[aid] = 1;
            any_eligible = true;
        }
    }
    if (!any_eligible) return false;

    // 1. Lightweight type & object index (mirrors Grounder::build_types_and_objects).
    std::unordered_map<std::string, int> type_to_id;
    std::vector<std::string> id_to_type;
    std::vector<std::vector<int>> type_parents;
    auto get_or_add_type = [&](const std::string& name) -> int {
        auto it = type_to_id.find(name);
        if (it != type_to_id.end()) return it->second;
        int id = static_cast<int>(id_to_type.size());
        type_to_id[name] = id;
        id_to_type.push_back(name);
        type_parents.emplace_back();
        return id;
    };

    const int obj_type_id = get_or_add_type("object");
    for (const auto& td : domain.types) {
        int tid = get_or_add_type(td.name);
        if (td.parents.empty()) {
            if (tid != obj_type_id) type_parents[static_cast<std::size_t>(tid)].push_back(obj_type_id);
        } else {
            for (const auto& pname : td.parents) {
                int pid = get_or_add_type(pname);
                if (tid != pid) type_parents[static_cast<std::size_t>(tid)].push_back(pid);
            }
        }
    }
    const std::size_t num_types = id_to_type.size();
    for (std::size_t t = 0; t < num_types; ++t) {
        if (static_cast<int>(t) != obj_type_id && type_parents[t].empty()) {
            type_parents[t].push_back(obj_type_id);
        }
    }
    std::vector<std::vector<bool>> type_is_subtype(num_types, std::vector<bool>(num_types, false));
    for (std::size_t t = 0; t < num_types; ++t) {
        std::vector<int> st{static_cast<int>(t)};
        type_is_subtype[t][t] = true;
        while (!st.empty()) {
            int cur = st.back();
            st.pop_back();
            for (int p : type_parents[static_cast<std::size_t>(cur)]) {
                if (!type_is_subtype[t][static_cast<std::size_t>(p)]) {
                    type_is_subtype[t][static_cast<std::size_t>(p)] = true;
                    st.push_back(p);
                }
            }
        }
    }

    std::unordered_map<std::string, int> obj_to_id;
    std::vector<std::string> id_to_obj;
    std::vector<std::vector<int>> obj_declared_types;
    auto add_object = [&](const TypedParam& tp) {
        int oid = -1;
        auto it = obj_to_id.find(tp.name);
        if (it == obj_to_id.end()) {
            oid = static_cast<int>(id_to_obj.size());
            obj_to_id[tp.name] = oid;
            id_to_obj.push_back(tp.name);
            obj_declared_types.emplace_back();
        } else {
            oid = it->second;
        }
        for (const auto& tname : tp.type.types) {
            int tid = get_or_add_type(tname);
            obj_declared_types[static_cast<std::size_t>(oid)].push_back(tid);
        }
    };
    for (const auto& c : domain.constants) add_object(c);
    for (const auto& o : problem.objects) add_object(o);
    const std::size_t num_objs = id_to_obj.size();
    if (num_objs == 0) return false;

    // Recompute closure if any undeclared type appeared on an object.
    if (id_to_type.size() != num_types) {
        const std::size_t nt2 = id_to_type.size();
        for (std::size_t t = num_types; t < nt2; ++t) {
            if (static_cast<int>(t) != obj_type_id && type_parents[t].empty()) {
                type_parents[t].push_back(obj_type_id);
            }
        }
        type_is_subtype.assign(nt2, std::vector<bool>(nt2, false));
        for (std::size_t t = 0; t < nt2; ++t) {
            std::vector<int> st{static_cast<int>(t)};
            type_is_subtype[t][t] = true;
            while (!st.empty()) {
                int cur = st.back();
                st.pop_back();
                for (int p : type_parents[static_cast<std::size_t>(cur)]) {
                    if (!type_is_subtype[t][static_cast<std::size_t>(p)]) {
                        type_is_subtype[t][static_cast<std::size_t>(p)] = true;
                        st.push_back(p);
                    }
                }
            }
        }
    }

    const std::size_t total_types = id_to_type.size();
    std::vector<std::vector<int>> objects_of_type(total_types);
    for (std::size_t oid = 0; oid < num_objs; ++oid) {
        std::vector<bool> belongs(total_types, false);
        for (int dt : obj_declared_types[oid]) {
            for (std::size_t sup = 0; sup < total_types; ++sup) {
                if (type_is_subtype[static_cast<std::size_t>(dt)][sup]) belongs[sup] = true;
            }
        }
        for (std::size_t tid = 0; tid < total_types; ++tid) {
            if (belongs[tid]) objects_of_type[tid].push_back(static_cast<int>(oid));
        }
    }

    auto get_objs_for_ts = [&](const TypeSpec& ts) -> std::vector<int> {
        if (!ts.is_either && ts.types.size() == 1ULL) {
            auto it = type_to_id.find(ts.types[0]);
            if (it == type_to_id.end()) return {};
            return objects_of_type[static_cast<std::size_t>(it->second)];
        }
        std::vector<int> res;
        for (const auto& tn : ts.types) {
            auto it = type_to_id.find(tn);
            if (it == type_to_id.end()) continue;
            const auto& v = objects_of_type[static_cast<std::size_t>(it->second)];
            res.insert(res.end(), v.begin(), v.end());
        }
        std::sort(res.begin(), res.end());
        res.erase(std::unique(res.begin(), res.end()), res.end());
        return res;
    };

    // Fast pre-filter: if no eligible action has raw type Cartesian product above the
    // applicable estimate threshold, exit immediately without building static indices.
    const double effective_min_est =
        cfg.allow_low_0var_est ? std::min(cfg.min_est_threshold, 2048.0) : cfg.min_est_threshold;
    bool any_large_raw = false;
    for (std::size_t aid = 0; aid < domain.actions.size(); ++aid) {
        if (!act_eligible[aid]) continue;
        double prod = 1.0;
        for (const auto& p : domain.actions[aid].params) {
            const std::size_t dsz = get_objs_for_ts(p.type).size();
            prod *= static_cast<double>(dsz);
            if (prod == 0.0) break;
            if (prod > 1e18) prod = 1e18;
        }
        const bool pass_raw = cfg.allow_low_0var_est ? (prod >= effective_min_est) : (prod > cfg.min_est_threshold);
        if (pass_raw) {
            any_large_raw = true;
        } else {
            act_eligible[aid] = 0;
        }
    }
    if (!any_large_raw) return false;

    // 2. Build static predicate index from domain + problem init.
    std::unordered_map<std::string, int> pred_to_id;
    std::vector<std::string> id_to_pred;
    for (const auto& p : domain.predicates) {
        if (!pred_to_id.contains(p.name)) {
            int pid = static_cast<int>(id_to_pred.size());
            pred_to_id[p.name] = pid;
            id_to_pred.push_back(p.name);
        }
    }
    const std::size_t num_preds = id_to_pred.size();
    std::vector<bool> modified(num_preds, false);
    for (const auto& act : domain.actions) {
        collect_modified_predicates(act.effect.get(), pred_to_id, modified);
    }
    std::vector<bool> is_static(num_preds, false);
    for (std::size_t i = 0; i < num_preds; ++i) {
        is_static[i] = !modified[i];
    }

    std::vector<std::unordered_set<std::vector<int>, VectorIntHash>> static_fact_sets(num_preds);
    std::vector<std::vector<std::vector<int>>> static_tuples(num_preds);
    std::unordered_map<PredArgKey, std::vector<int>, PredArgKeyHash> static_arg_index;
    for (const auto& a : problem.init_pos_atoms) {
        auto pit = pred_to_id.find(a.predicate);
        if (pit == pred_to_id.end()) return false; // Let Grounder report exact ParseError.
        const int pid = pit->second;
        if (!is_static[static_cast<std::size_t>(pid)]) continue;
        std::vector<int> args;
        args.reserve(a.args.size());
        for (const auto& t : a.args) {
            auto oit = obj_to_id.find(t.name);
            if (oit == obj_to_id.end()) return false;
            args.push_back(oit->second);
        }
        if (static_fact_sets[static_cast<std::size_t>(pid)].insert(args).second) {
            const int tidx = static_cast<int>(static_tuples[static_cast<std::size_t>(pid)].size());
            static_tuples[static_cast<std::size_t>(pid)].push_back(std::move(args));
            const auto& tup = static_tuples[static_cast<std::size_t>(pid)].back();
            for (int pos = 0; pos < static_cast<int>(tup.size()); ++pos) {
                static_arg_index[PredArgKey{pid, pos, tup[static_cast<std::size_t>(pos)]}].push_back(tidx);
            }
        }
    }

    // v28_split_ground: Identify irreflexive and asymmetric static binary predicates from :init.
    // - Irreflexive static P: no (x, x) in :init => positive static pre P(u, v) implies u != v.
    // - Asymmetric static P: no (x, y) & (y, x) in :init => P(u, w) & P(w, v) implies u != v.
    std::vector<bool> pred_is_irreflexive_static(num_preds, false);
    std::vector<bool> pred_is_asymmetric_static(num_preds, false);
    if (cfg.use_v28_irreflexive) {
        std::vector<int> pred_arity(num_preds, -1);
        for (const auto& p : domain.predicates) {
            auto pit = pred_to_id.find(p.name);
            if (pit != pred_to_id.end()) {
                pred_arity[static_cast<std::size_t>(pit->second)] = static_cast<int>(p.params.size());
            }
        }
        std::vector<int> rev_buf(2, 0);
        for (std::size_t pid = 0; pid < num_preds; ++pid) {
            if (!is_static[pid] || pred_arity[pid] != 2) continue;
            bool irref = true;
            bool asym = true;
            for (const auto& tup : static_tuples[pid]) {
                if (tup.size() != 2ULL) {
                    irref = false;
                    asym = false;
                    break;
                }
                if (tup[0] == tup[1]) {
                    irref = false;
                    asym = false;
                    break;
                }
                if (asym) {
                    rev_buf[0] = tup[1];
                    rev_buf[1] = tup[0];
                    if (static_fact_sets[pid].contains(rev_buf)) {
                        asym = false;
                    }
                }
            }
            pred_is_irreflexive_static[pid] = irref;
            pred_is_asymmetric_static[pid] = asym;
        }
    }

    const std::size_t num_words = (num_objs + 63ULL) >> 6;
    const double split_dl = guard.elapsed_sec() + 0.15;

    struct ChosenSplit {
        bool valid = false;
        std::uint32_t iface_mask = 0;
        std::vector<int> iface_vars;
        std::uint32_t x1_mask = 0;
        std::uint32_t x2_mask = 0;
        int neq_src_var = -1;
        std::vector<int> neq_dst_vars;
        std::vector<std::pair<int, int>> extra_pre1_neq_const;
        std::vector<std::pair<int, int>> extra_pre2_neq_const;
        double est_all = 0.0;
        double est1 = 0.0;
        double total_est = 0.0;
        std::size_t lock_facts = 0;
        int fluent_pre1 = 0;
        SplitParsedAction parsed;
    };

    std::vector<ChosenSplit> chosen_splits(domain.actions.size());
    bool any_split_chosen = false;

    for (std::size_t aid = 0; aid < domain.actions.size(); ++aid) {
        if (!act_eligible[aid]) continue;
        guard.check_periodic();
        if (guard.elapsed_sec() >= split_dl) break;

        const auto& act = domain.actions[aid];
        const int K = static_cast<int>(act.params.size());
        std::unordered_map<std::string, int> param_to_idx;
        param_to_idx.reserve(act.params.size() * 2ULL);
        std::vector<std::vector<int>> doms(static_cast<std::size_t>(K));
        bool any_empty_dom = false;
        for (int p = 0; p < K; ++p) {
            param_to_idx[act.params[static_cast<std::size_t>(p)].name] = p;
            doms[static_cast<std::size_t>(p)] = get_objs_for_ts(act.params[static_cast<std::size_t>(p)].type);
            if (doms[static_cast<std::size_t>(p)].empty()) any_empty_dom = true;
        }
        if (any_empty_dom) continue;

        auto resolve_ref = [&](const Term& t, TopLevelAtom::ArgRef& out) -> bool {
            if (t.is_var) {
                auto it = param_to_idx.find(t.name);
                if (it == param_to_idx.end()) return false;
                out = TopLevelAtom::ArgRef{true, it->second};
                return true;
            }
            auto it = obj_to_id.find(t.name);
            if (it == obj_to_id.end()) return false;
            out = TopLevelAtom::ArgRef{false, it->second};
            return true;
        };

        SplitParsedAction pa;
        pa.valid = true;

        auto parse_pre = [&](auto& self, const std::shared_ptr<const Formula>& f, bool neg) -> bool {
            if (!f) {
                if (neg) pa.always_false = true;
                return true;
            }
            switch (f->kind) {
                case Formula::Kind::True:
                    if (neg) pa.always_false = true;
                    return true;
                case Formula::Kind::False:
                    if (!neg) pa.always_false = true;
                    return true;
                case Formula::Kind::Not:
                    if (f->children.empty()) {
                        if (neg) pa.always_false = true;
                        return true;
                    }
                    return self(self, f->children[0], !neg);
                case Formula::Kind::And:
                    if (neg) return false;
                    for (const auto& c : f->children) {
                        if (!self(self, c, false)) return false;
                    }
                    return true;
                case Formula::Kind::Or:
                    if (neg) {
                        for (const auto& c : f->children) {
                            if (!self(self, c, true)) return false;
                        }
                        return true;
                    }
                    if (f->children.empty()) {
                        pa.always_false = true;
                        return true;
                    }
                    {
                        SplitStaticOr sor;
                        sor.formula_ptr = f;
                        for (const auto& c : f->children) {
                            if (!c || c->kind != Formula::Kind::Atom) return false;
                            auto pit = pred_to_id.find(c->atom.predicate);
                            if (pit == pred_to_id.end()) return false;
                            if (!is_static[static_cast<std::size_t>(pit->second)]) return false;
                            SplitParsedAtom a;
                            a.pred_id = pit->second;
                            a.args.reserve(c->atom.args.size());
                            for (const auto& t : c->atom.args) {
                                TopLevelAtom::ArgRef ar;
                                if (!resolve_ref(t, ar)) return false;
                                if (ar.is_param) a.var_mask |= (1U << static_cast<unsigned int>(ar.index));
                                a.args.push_back(ar);
                            }
                            sor.var_mask |= a.var_mask;
                            sor.disjuncts.push_back(std::move(a));
                        }
                        pa.static_ors.push_back(std::move(sor));
                        return true;
                    }
                case Formula::Kind::Atom: {
                    auto pit = pred_to_id.find(f->atom.predicate);
                    if (pit == pred_to_id.end()) return false;
                    SplitParsedAtom a;
                    a.pred_id = pit->second;
                    a.args.reserve(f->atom.args.size());
                    for (const auto& t : f->atom.args) {
                        TopLevelAtom::ArgRef ar;
                        if (!resolve_ref(t, ar)) return false;
                        if (ar.is_param) a.var_mask |= (1U << static_cast<unsigned int>(ar.index));
                        a.args.push_back(ar);
                    }
                    if (is_static[static_cast<std::size_t>(a.pred_id)]) {
                        if (!neg) pa.static_pos.push_back(std::move(a));
                        else pa.static_neg.push_back(std::move(a));
                    } else {
                        if (!neg) pa.fluent_pos_pre.push_back(std::move(a));
                        else pa.fluent_neg_pre.push_back(std::move(a));
                    }
                    return true;
                }
                case Formula::Kind::Equals: {
                    TopLevelAtom::ArgRef l, r;
                    if (!resolve_ref(f->eq_lhs, l) || !resolve_ref(f->eq_rhs, r)) return false;
                    if (!neg) pa.eqs.push_back(TopLevelEq{l, r});
                    else pa.neqs.push_back(TopLevelNeq{l, r});
                    return true;
                }
                default:
                    return false;
            }
        };

        auto parse_eff = [&](auto& self, const std::shared_ptr<const Effect>& e) -> bool {
            if (!e) return true;
            switch (e->kind) {
                case Effect::Kind::Empty:
                    return true;
                case Effect::Kind::And:
                    for (const auto& c : e->children) {
                        if (!self(self, c)) return false;
                    }
                    return true;
                case Effect::Kind::Atom:
                case Effect::Kind::NotAtom: {
                    auto pit = pred_to_id.find(e->atom.predicate);
                    if (pit == pred_to_id.end()) return false;
                    SplitParsedAtom a;
                    a.pred_id = pit->second;
                    a.args.reserve(e->atom.args.size());
                    for (const auto& t : e->atom.args) {
                        TopLevelAtom::ArgRef ar;
                        if (!resolve_ref(t, ar)) return false;
                        if (ar.is_param) a.var_mask |= (1U << static_cast<unsigned int>(ar.index));
                        a.args.push_back(ar);
                    }
                    if (e->kind == Effect::Kind::Atom) pa.adds.push_back(std::move(a));
                    else pa.dels.push_back(std::move(a));
                    return true;
                }
                case Effect::Kind::NumericOp: {
                    if (e->num_op != "increase" || e->fluent_name != "total-cost" ||
                        !e->fluent_args.empty() || !e->num_expr) {
                        return false;
                    }
                    std::uint32_t cmask = 0;
                    if (!collect_num_expr_param_mask(e->num_expr.get(), param_to_idx, obj_to_id, cmask)) {
                        return false;
                    }
                    pa.cost_ops.push_back(SplitCostOp{e, cmask});
                    return true;
                }
                default:
                    return false;
            }
        };

        if (!parse_pre(parse_pre, act.precondition, false) ||
            !parse_eff(parse_eff, act.effect) ||
            pa.always_false ||
            (pa.adds.empty() && pa.dels.empty())) {
            continue;
        }

        // AC-3 static domain tightening on doms[0..K-1].
        std::vector<std::uint64_t> dom_bits(static_cast<std::size_t>(K) * num_words, 0ULL);
        std::vector<std::size_t> dom_size(static_cast<std::size_t>(K), 0ULL);
        std::vector<int> dom_singleton(static_cast<std::size_t>(K), -1);
        auto test_b = [&](const std::vector<std::uint64_t>& bits, std::size_t row, int oid) noexcept -> bool {
            const std::size_t u = static_cast<std::size_t>(oid);
            return (bits[row * num_words + (u >> 6)] >> (u & 63ULL)) & 1ULL;
        };
        auto set_b = [&](std::vector<std::uint64_t>& bits, std::size_t row, int oid) noexcept {
            const std::size_t u = static_cast<std::size_t>(oid);
            bits[row * num_words + (u >> 6)] |= (1ULL << (u & 63ULL));
        };
        auto find_sing = [&](std::size_t row) noexcept -> int {
            const std::size_t base = row * num_words;
            for (std::size_t w = 0; w < num_words; ++w) {
                const std::uint64_t wd = dom_bits[base + w];
                if (wd != 0ULL) {
                    return static_cast<int>((w << 6) + static_cast<std::size_t>(std::countr_zero(wd)));
                }
            }
            return -1;
        };

        for (int v = 0; v < K; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            for (int oid : doms[uv]) set_b(dom_bits, uv, oid);
            dom_size[uv] = doms[uv].size();
            if (doms[uv].size() == 1ULL) dom_singleton[uv] = doms[uv][0];
        }

        bool dead = false;
        auto clear_val = [&](std::size_t v, int oid, bool& ch) {
            if (oid < 0 || static_cast<std::size_t>(oid) >= num_objs) return;
            const std::size_t u = static_cast<std::size_t>(oid);
            std::uint64_t& wd = dom_bits[v * num_words + (u >> 6)];
            const std::uint64_t mask = 1ULL << (u & 63ULL);
            if ((wd & mask) != 0ULL) {
                wd &= ~mask;
                --dom_size[v];
                ch = true;
                if (dom_size[v] == 0) dead = true;
                else if (dom_size[v] == 1) dom_singleton[v] = find_sing(v);
            }
        };

        std::vector<std::uint64_t> supp_bits;
        std::vector<int> local_vars;
        std::vector<int> pos_to_local;
        std::vector<int> pos_first_same;
        std::vector<int> const_tup;
        std::size_t ac3_scans = 0;
        constexpr std::size_t kMaxAc3Scans = 300000ULL;

        auto run_ac3 = [&](bool use_binary_neqs) {
            for (int pass = 0; pass < 6 && !dead; ++pass) {
                bool changed = false;
                for (const auto& eq : pa.eqs) {
                    if (!eq.lhs.is_param && !eq.rhs.is_param) {
                        if (eq.lhs.index != eq.rhs.index) { dead = true; break; }
                    } else if (eq.lhs.is_param && !eq.rhs.is_param) {
                        const std::size_t v = static_cast<std::size_t>(eq.lhs.index);
                        if (!test_b(dom_bits, v, eq.rhs.index)) { dead = true; break; }
                        if (dom_size[v] > 1) {
                            std::fill_n(dom_bits.data() + v * num_words, num_words, 0ULL);
                            set_b(dom_bits, v, eq.rhs.index);
                            dom_size[v] = 1;
                            dom_singleton[v] = eq.rhs.index;
                            changed = true;
                        }
                    } else if (!eq.lhs.is_param && eq.rhs.is_param) {
                        const std::size_t v = static_cast<std::size_t>(eq.rhs.index);
                        if (!test_b(dom_bits, v, eq.lhs.index)) { dead = true; break; }
                        if (dom_size[v] > 1) {
                            std::fill_n(dom_bits.data() + v * num_words, num_words, 0ULL);
                            set_b(dom_bits, v, eq.lhs.index);
                            dom_size[v] = 1;
                            dom_singleton[v] = eq.lhs.index;
                            changed = true;
                        }
                    } else if (eq.lhs.index != eq.rhs.index) {
                        const std::size_t v1 = static_cast<std::size_t>(eq.lhs.index);
                        const std::size_t v2 = static_cast<std::size_t>(eq.rhs.index);
                        std::size_t cnt = 0;
                        for (std::size_t w = 0; w < num_words; ++w) {
                            const std::uint64_t inter = dom_bits[v1 * num_words + w] & dom_bits[v2 * num_words + w];
                            dom_bits[v1 * num_words + w] = inter;
                            dom_bits[v2 * num_words + w] = inter;
                            cnt += static_cast<std::size_t>(std::popcount(inter));
                        }
                        if (cnt == 0) { dead = true; break; }
                        if (cnt < dom_size[v1]) {
                            dom_size[v1] = cnt;
                            if (cnt == 1) dom_singleton[v1] = find_sing(v1);
                            changed = true;
                        }
                        if (cnt < dom_size[v2]) {
                            dom_size[v2] = cnt;
                            if (cnt == 1) dom_singleton[v2] = find_sing(v2);
                            changed = true;
                        }
                    }
                }
                if (dead) break;

                for (const auto& neq : pa.neqs) {
                    if (!neq.lhs.is_param && !neq.rhs.is_param) {
                        if (neq.lhs.index == neq.rhs.index) { dead = true; break; }
                    } else if (neq.lhs.is_param && !neq.rhs.is_param) {
                        clear_val(static_cast<std::size_t>(neq.lhs.index), neq.rhs.index, changed);
                    } else if (!neq.lhs.is_param && neq.rhs.is_param) {
                        clear_val(static_cast<std::size_t>(neq.rhs.index), neq.lhs.index, changed);
                    } else if (neq.lhs.index == neq.rhs.index) {
                        dead = true;
                        break;
                    } else if (use_binary_neqs) {
                        const std::size_t v1 = static_cast<std::size_t>(neq.lhs.index);
                        const std::size_t v2 = static_cast<std::size_t>(neq.rhs.index);
                        if (dom_size[v1] == 1) clear_val(v2, dom_singleton[v1], changed);
                        if (!dead && dom_size[v2] == 1) clear_val(v1, dom_singleton[v2], changed);
                    }
                    if (dead) break;
                }
                if (dead) break;

                for (const auto& sa : pa.static_pos) {
                    const int pid = sa.pred_id;
                    const int arity = static_cast<int>(sa.args.size());
                    if (arity == 0) {
                        if (static_fact_sets[static_cast<std::size_t>(pid)].empty()) { dead = true; break; }
                        continue;
                    }
                    const auto& tuples = static_tuples[static_cast<std::size_t>(pid)];
                    if (tuples.empty()) { dead = true; break; }

                    local_vars.clear();
                    pos_to_local.assign(static_cast<std::size_t>(arity), -1);
                    pos_first_same.assign(static_cast<std::size_t>(arity), -1);
                    for (int pos = 0; pos < arity; ++pos) {
                        if (!sa.args[static_cast<std::size_t>(pos)].is_param) continue;
                        const int v = sa.args[static_cast<std::size_t>(pos)].index;
                        int lv = -1;
                        for (std::size_t i = 0; i < local_vars.size(); ++i) {
                            if (local_vars[i] == v) { lv = static_cast<int>(i); break; }
                        }
                        if (lv < 0) {
                            lv = static_cast<int>(local_vars.size());
                            local_vars.push_back(v);
                        } else {
                            for (int p0 = 0; p0 < pos; ++p0) {
                                if (sa.args[static_cast<std::size_t>(p0)].is_param &&
                                    sa.args[static_cast<std::size_t>(p0)].index == v) {
                                    pos_first_same[static_cast<std::size_t>(pos)] = p0;
                                    break;
                                }
                            }
                        }
                        pos_to_local[static_cast<std::size_t>(pos)] = lv;
                    }

                    if (local_vars.empty()) {
                        const_tup.resize(static_cast<std::size_t>(arity));
                        for (int pos = 0; pos < arity; ++pos) {
                            const_tup[static_cast<std::size_t>(pos)] = sa.args[static_cast<std::size_t>(pos)].index;
                        }
                        if (!static_fact_sets[static_cast<std::size_t>(pid)].contains(const_tup)) {
                            dead = true;
                            break;
                        }
                        continue;
                    }

                    const std::vector<int>* single_bucket = nullptr;
                    std::size_t best_scans = tuples.size();
                    for (int pos = 0; pos < arity; ++pos) {
                        const auto& ar = sa.args[static_cast<std::size_t>(pos)];
                        int kval = -1;
                        if (!ar.is_param) kval = ar.index;
                        else if (dom_size[static_cast<std::size_t>(ar.index)] == 1) {
                            kval = dom_singleton[static_cast<std::size_t>(ar.index)];
                        }
                        if (kval >= 0) {
                            auto iit = static_arg_index.find(PredArgKey{pid, pos, kval});
                            if (iit == static_arg_index.end() || iit->second.empty()) {
                                dead = true;
                                break;
                            }
                            if (single_bucket == nullptr || iit->second.size() < best_scans) {
                                single_bucket = &iit->second;
                                best_scans = iit->second.size();
                            }
                        }
                    }
                    if (dead) break;
                    if (best_scans > 60000ULL || ac3_scans + best_scans > kMaxAc3Scans) continue;

                    supp_bits.assign(local_vars.size() * num_words, 0ULL);
                    auto test_tup = [&](const std::vector<int>& tup) {
                        ++ac3_scans;
                        for (int pos = 0; pos < arity; ++pos) {
                            const int tv = tup[static_cast<std::size_t>(pos)];
                            const auto& ar = sa.args[static_cast<std::size_t>(pos)];
                            if (!ar.is_param) {
                                if (tv != ar.index) return;
                            } else {
                                if (!test_b(dom_bits, static_cast<std::size_t>(ar.index), tv)) return;
                                const int p0 = pos_first_same[static_cast<std::size_t>(pos)];
                                if (p0 >= 0 && tup[static_cast<std::size_t>(p0)] != tv) return;
                            }
                        }
                        for (int pos = 0; pos < arity; ++pos) {
                            const int lv = pos_to_local[static_cast<std::size_t>(pos)];
                            if (lv >= 0) {
                                set_b(supp_bits, static_cast<std::size_t>(lv), tup[static_cast<std::size_t>(pos)]);
                            }
                        }
                    };
                    if (single_bucket != nullptr) {
                        for (int tidx : *single_bucket) test_tup(tuples[static_cast<std::size_t>(tidx)]);
                    } else {
                        for (const auto& tup : tuples) test_tup(tup);
                    }

                    for (std::size_t lv = 0; lv < local_vars.size(); ++lv) {
                        const std::size_t v = static_cast<std::size_t>(local_vars[lv]);
                        std::size_t cnt = 0;
                        for (std::size_t w = 0; w < num_words; ++w) {
                            const std::uint64_t inter = dom_bits[v * num_words + w] & supp_bits[lv * num_words + w];
                            dom_bits[v * num_words + w] = inter;
                            cnt += static_cast<std::size_t>(std::popcount(inter));
                        }
                        if (cnt == 0) { dead = true; break; }
                        if (cnt < dom_size[v]) {
                            dom_size[v] = cnt;
                            if (cnt == 1) dom_singleton[v] = find_sing(v);
                            changed = true;
                        }
                    }
                    if (dead) break;
                }
                if (!changed) break;
            }
        };

        // Phase 1: AC-3 strictly on Phi_base (no binary param-param neqs), ensuring every
        // domain consequence is enforced independently by the split halves without crossing neqs.
        run_ac3(false);
        if (dead) continue;
        const std::vector<std::uint64_t> base_dom_bits = dom_bits;
        const std::vector<std::size_t> base_dom_size = dom_size;
        const std::vector<int> base_dom_singleton = dom_singleton;

        // Phase 2: Full AC-3 including binary param-param neqs (used for dead-action skipping,
        // cardinality estimation, and atoms_provably_disjoint once crossing neqs are enforced).
        bool has_binary_param_neq = false;
        for (const auto& neq : pa.neqs) {
            if (neq.lhs.is_param && neq.rhs.is_param && neq.lhs.index != neq.rhs.index) {
                has_binary_param_neq = true;
                break;
            }
        }
        if (has_binary_param_neq) {
            run_ac3(true);
            if (dead) continue;
        }

        // Materialize AC-3 tightened sorted domains for overlap/containment checks.
        for (int v = 0; v < K; ++v) {
            const std::size_t uv = static_cast<std::size_t>(v);
            auto& d = doms[uv];
            d.clear();
            d.reserve(dom_size[uv]);
            const std::size_t base = uv * num_words;
            for (std::size_t w = 0; w < num_words; ++w) {
                std::uint64_t wd = dom_bits[base + w];
                while (wd != 0ULL) {
                    d.push_back(static_cast<int>((w << 6) + static_cast<std::size_t>(std::countr_zero(wd))));
                    wd &= (wd - 1ULL);
                }
            }
        }

        // Precompute static-atom cardinalities & per-position distinct value counts under AC-3 domains.
        struct StaticAtomStats {
            std::size_t valid_tuples = 0;
            std::vector<std::size_t> distinct_at_pos;
        };
        std::vector<StaticAtomStats> sa_stats(pa.static_pos.size());
        bool any_zero_sa = false;
        for (std::size_t si = 0; si < pa.static_pos.size(); ++si) {
            const auto& sa = pa.static_pos[si];
            const auto& tuples = static_tuples[static_cast<std::size_t>(sa.pred_id)];
            const std::size_t arity = sa.args.size();
            sa_stats[si].distinct_at_pos.assign(arity, 1ULL);
            if (arity == 0) {
                sa_stats[si].valid_tuples = static_fact_sets[static_cast<std::size_t>(sa.pred_id)].empty() ? 0ULL : 1ULL;
                if (sa_stats[si].valid_tuples == 0ULL) { any_zero_sa = true; break; }
                continue;
            }
            if (tuples.size() <= 50000ULL) {
                std::vector<std::uint64_t> seen_pos(arity * num_words, 0ULL);
                std::size_t vcnt = 0;
                for (const auto& tup : tuples) {
                    bool ok = true;
                    for (std::size_t pos = 0; pos < arity; ++pos) {
                        const auto& ar = sa.args[pos];
                        if (!ar.is_param) {
                            if (tup[pos] != ar.index) { ok = false; break; }
                        } else if (!test_b(dom_bits, static_cast<std::size_t>(ar.index), tup[pos])) {
                            ok = false;
                            break;
                        }
                    }
                    if (!ok) continue;
                    for (std::size_t p1 = 0; p1 < arity && ok; ++p1) {
                        if (!sa.args[p1].is_param) continue;
                        for (std::size_t p2 = p1 + 1; p2 < arity; ++p2) {
                            if (sa.args[p2].is_param && sa.args[p1].index == sa.args[p2].index &&
                                tup[p1] != tup[p2]) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (!ok) continue;
                    ++vcnt;
                    for (std::size_t pos = 0; pos < arity; ++pos) {
                        if (sa.args[pos].is_param) set_b(seen_pos, pos, tup[pos]);
                    }
                }
                sa_stats[si].valid_tuples = vcnt;
                if (vcnt == 0ULL) { any_zero_sa = true; break; }
                for (std::size_t pos = 0; pos < arity; ++pos) {
                    if (sa.args[pos].is_param) {
                        std::size_t dc = 0;
                        for (std::size_t w = 0; w < num_words; ++w) {
                            dc += static_cast<std::size_t>(std::popcount(seen_pos[pos * num_words + w]));
                        }
                        sa_stats[si].distinct_at_pos[pos] = std::max<std::size_t>(1ULL, dc);
                    }
                }
            } else {
                sa_stats[si].valid_tuples = tuples.size();
                for (std::size_t pos = 0; pos < arity; ++pos) {
                    if (sa.args[pos].is_param) {
                        sa_stats[si].distinct_at_pos[pos] =
                            std::max<std::size_t>(1ULL, dom_size[static_cast<std::size_t>(sa.args[pos].index)]);
                    }
                }
            }
        }
        if (any_zero_sa) continue;

        // Precompute pure-static-Or cardinalities & per-var distinct value counts under AC-3 domains.
        struct StaticOrStats {
            bool uniform_vars = false;
            std::size_t valid_tuples = 0;
            std::vector<std::size_t> distinct_for_var; // indexed by param idx in [0, K)
        };
        std::vector<StaticOrStats> sor_stats(pa.static_ors.size());
        for (std::size_t si = 0; si < pa.static_ors.size(); ++si) {
            const auto& sor = pa.static_ors[si];
            auto& st = sor_stats[si];
            st.distinct_for_var.assign(static_cast<std::size_t>(K), 1ULL);
            bool all_same_mask = !sor.disjuncts.empty();
            for (const auto& d : sor.disjuncts) {
                if (d.var_mask != sor.var_mask) {
                    all_same_mask = false;
                    break;
                }
            }
            st.uniform_vars = all_same_mask;
            if (!all_same_mask) continue;

            std::vector<std::uint64_t> seen_var(static_cast<std::size_t>(K) * num_words, 0ULL);
            std::size_t total_v = 0;
            bool cap_exceeded = false;
            for (const auto& d : sor.disjuncts) {
                const auto& tuples = static_tuples[static_cast<std::size_t>(d.pred_id)];
                const std::size_t arity = d.args.size();
                if (arity == 0) {
                    if (!static_fact_sets[static_cast<std::size_t>(d.pred_id)].empty()) {
                        total_v += 1ULL;
                    }
                    continue;
                }
                if (tuples.size() > 50000ULL) {
                    cap_exceeded = true;
                    total_v += tuples.size();
                    continue;
                }
                for (const auto& tup : tuples) {
                    bool ok = true;
                    for (std::size_t pos = 0; pos < arity; ++pos) {
                        const auto& ar = d.args[pos];
                        if (!ar.is_param) {
                            if (tup[pos] != ar.index) { ok = false; break; }
                        } else if (!test_b(dom_bits, static_cast<std::size_t>(ar.index), tup[pos])) {
                            ok = false;
                            break;
                        }
                    }
                    if (!ok) continue;
                    for (std::size_t p1 = 0; p1 < arity && ok; ++p1) {
                        if (!d.args[p1].is_param) continue;
                        for (std::size_t p2 = p1 + 1; p2 < arity; ++p2) {
                            if (d.args[p2].is_param && d.args[p1].index == d.args[p2].index &&
                                tup[p1] != tup[p2]) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (!ok) continue;
                    ++total_v;
                    for (std::size_t pos = 0; pos < arity; ++pos) {
                        if (d.args[pos].is_param) {
                            set_b(seen_var, static_cast<std::size_t>(d.args[pos].index), tup[pos]);
                        }
                    }
                }
            }
            if (total_v == 0ULL) { any_zero_sa = true; break; }
            st.valid_tuples = total_v;
            for (int v = 0; v < K; ++v) {
                if (!(sor.var_mask & (1U << static_cast<unsigned int>(v)))) continue;
                const std::size_t uv = static_cast<std::size_t>(v);
                if (cap_exceeded) {
                    st.distinct_for_var[uv] = std::max<std::size_t>(1ULL, dom_size[uv]);
                } else {
                    std::size_t dc = 0;
                    for (std::size_t w = 0; w < num_words; ++w) {
                        dc += static_cast<std::size_t>(std::popcount(seen_var[uv * num_words + w]));
                    }
                    st.distinct_for_var[uv] = std::max<std::size_t>(1ULL, dc);
                }
            }
        }
        if (any_zero_sa) continue;

        auto estimate_subset = [&](std::uint32_t target_mask) -> double {
            std::uint32_t bound = 0;
            double est = 1.0;
            while (bound != target_mask) {
                // Propagate parameter equalities inside target_mask first at factor 1.0.
                bool eq_prog = false;
                for (const auto& eq : pa.eqs) {
                    if (eq.lhs.is_param && eq.rhs.is_param) {
                        const std::uint32_t bl = 1U << static_cast<unsigned int>(eq.lhs.index);
                        const std::uint32_t br = 1U << static_cast<unsigned int>(eq.rhs.index);
                        if ((target_mask & bl) && (target_mask & br)) {
                            if ((bound & bl) && !(bound & br)) {
                                bound |= br;
                                eq_prog = true;
                            } else if ((bound & br) && !(bound & bl)) {
                                bound |= bl;
                                eq_prog = true;
                            }
                        }
                    }
                }
                if (eq_prog) continue;

                std::uint32_t best_add = 0;
                double best_factor = 1e30;
                double best_score = 1e30;
                int best_cnt = 0;

                // Single-variable candidates.
                for (int v = 0; v < K; ++v) {
                    const std::uint32_t bit = 1U << static_cast<unsigned int>(v);
                    if (!(target_mask & bit) || (bound & bit)) continue;
                    const double f = static_cast<double>(dom_size[static_cast<std::size_t>(v)]);
                    const double sc = std::log(std::max(1.0, f));
                    if (sc < best_score) {
                        best_score = sc;
                        best_factor = f;
                        best_add = bit;
                        best_cnt = 1;
                    }
                }

                // Static-atom multi-variable / fanout candidates fully contained in target_mask.
                for (std::size_t si = 0; si < pa.static_pos.size(); ++si) {
                    const auto& sa = pa.static_pos[si];
                    if ((sa.var_mask & ~target_mask) != 0U) continue;
                    const std::uint32_t unb = sa.var_mask & ~bound;
                    if (unb == 0U) continue;
                    const int unb_cnt = std::popcount(unb);
                    double prod_u = 1.0;
                    for (int v = 0; v < K; ++v) {
                        if (unb & (1U << static_cast<unsigned int>(v))) {
                            prod_u *= static_cast<double>(dom_size[static_cast<std::size_t>(v)]);
                            if (prod_u > 1e18) prod_u = 1e18;
                        }
                    }
                    double f = prod_u;
                    const std::uint32_t b_in = sa.var_mask & bound;
                    if (b_in == 0U) {
                        f = std::min(prod_u, static_cast<double>(sa_stats[si].valid_tuples));
                    } else {
                        double denom = 1.0;
                        for (std::size_t pos = 0; pos < sa.args.size(); ++pos) {
                            const auto& ar = sa.args[pos];
                            if (ar.is_param && (bound & (1U << static_cast<unsigned int>(ar.index)))) {
                                denom = std::max(denom, static_cast<double>(sa_stats[si].distinct_at_pos[pos]));
                            }
                        }
                        f = std::min(prod_u, std::max(1.0, static_cast<double>(sa_stats[si].valid_tuples) / denom));
                    }
                    const double sc = std::log(std::max(1.0, f)) / static_cast<double>(unb_cnt);
                    if (sc < best_score - 1e-9 ||
                        (std::abs(sc - best_score) <= 1e-9 && unb_cnt > best_cnt)) {
                        best_score = sc;
                        best_factor = f;
                        best_add = unb;
                        best_cnt = unb_cnt;
                    }
                }

                // Pure-static-Or multi-variable / fanout candidates fully contained in target_mask.
                for (std::size_t si = 0; si < pa.static_ors.size(); ++si) {
                    const auto& sor = pa.static_ors[si];
                    const auto& st = sor_stats[si];
                    if (!st.uniform_vars || (sor.var_mask & ~target_mask) != 0U) continue;
                    const std::uint32_t unb = sor.var_mask & ~bound;
                    if (unb == 0U) continue;
                    const int unb_cnt = std::popcount(unb);
                    double prod_u = 1.0;
                    for (int v = 0; v < K; ++v) {
                        if (unb & (1U << static_cast<unsigned int>(v))) {
                            prod_u *= static_cast<double>(dom_size[static_cast<std::size_t>(v)]);
                            if (prod_u > 1e18) prod_u = 1e18;
                        }
                    }
                    double f = prod_u;
                    const std::uint32_t b_in = sor.var_mask & bound;
                    if (b_in == 0U) {
                        f = std::min(prod_u, static_cast<double>(st.valid_tuples));
                    } else {
                        double denom = 1.0;
                        for (int v = 0; v < K; ++v) {
                            if (b_in & (1U << static_cast<unsigned int>(v))) {
                                denom = std::max(denom, static_cast<double>(st.distinct_for_var[static_cast<std::size_t>(v)]));
                            }
                        }
                        f = std::min(prod_u, std::max(1.0, static_cast<double>(st.valid_tuples) / denom));
                    }
                    const double sc = std::log(std::max(1.0, f)) / static_cast<double>(unb_cnt);
                    if (sc < best_score - 1e-9 ||
                        (std::abs(sc - best_score) <= 1e-9 && unb_cnt > best_cnt)) {
                        best_score = sc;
                        best_factor = f;
                        best_add = unb;
                        best_cnt = unb_cnt;
                    }
                }

                if (best_add == 0U) break;
                est *= std::max(1.0, best_factor);
                if (est > 1e18) est = 1e18;
                bound |= best_add;
            }
            return est;
        };

        const std::uint32_t all_mask = (1U << static_cast<unsigned int>(K)) - 1U;
        const double est_all = estimate_subset(all_mask);
        if (cfg.allow_low_0var_est ? (est_all < effective_min_est) : (est_all <= cfg.min_est_threshold)) {
            continue;
        }

        // Build parameter primal coupling graph (all atoms, static_ors, eqs, cost_ops; neqs separate).
        std::vector<std::uint32_t> adj(static_cast<std::size_t>(K), 0U);
        auto add_clique = [&](std::uint32_t mask) {
            if (std::popcount(mask) < 2) return;
            for (int v = 0; v < K; ++v) {
                if (mask & (1U << static_cast<unsigned int>(v))) {
                    adj[static_cast<std::size_t>(v)] |= (mask & ~(1U << static_cast<unsigned int>(v)));
                }
            }
        };
        for (const auto& a : pa.static_pos) add_clique(a.var_mask);
        for (const auto& a : pa.static_neg) add_clique(a.var_mask);
        for (const auto& sor : pa.static_ors) add_clique(sor.var_mask);
        for (const auto& a : pa.fluent_pos_pre) add_clique(a.var_mask);
        for (const auto& a : pa.fluent_neg_pre) add_clique(a.var_mask);
        for (const auto& a : pa.adds) add_clique(a.var_mask);
        for (const auto& a : pa.dels) add_clique(a.var_mask);
        for (const auto& eq : pa.eqs) {
            if (eq.lhs.is_param && eq.rhs.is_param && eq.lhs.index != eq.rhs.index) {
                add_clique((1U << static_cast<unsigned int>(eq.lhs.index)) |
                           (1U << static_cast<unsigned int>(eq.rhs.index)));
            }
        }
        for (const auto& co : pa.cost_ops) add_clique(co.var_mask);

        auto domains_overlap = [&](int v1, int v2) noexcept -> bool {
            const std::size_t b1 = static_cast<std::size_t>(v1) * num_words;
            const std::size_t b2 = static_cast<std::size_t>(v2) * num_words;
            for (std::size_t w = 0; w < num_words; ++w) {
                if ((dom_bits[b1 + w] & dom_bits[b2 + w]) != 0ULL) return true;
            }
            return false;
        };

        auto base_domains_overlap = [&](int v1, int v2) noexcept -> bool {
            const std::size_t b1 = static_cast<std::size_t>(v1) * num_words;
            const std::size_t b2 = static_cast<std::size_t>(v2) * num_words;
            for (std::size_t w = 0; w < num_words; ++w) {
                if ((base_dom_bits[b1 + w] & base_dom_bits[b2 + w]) != 0ULL) return true;
            }
            return false;
        };

        std::vector<std::uint32_t> static_neq_mask(static_cast<std::size_t>(K), 0U);
        if (cfg.use_v28_irreflexive) {
            for (const auto& a : pa.static_pos) {
                if (a.args.size() != 2ULL) continue;
                const std::size_t apid = static_cast<std::size_t>(a.pred_id);
                if (pred_is_irreflexive_static[apid] && a.args[0].is_param && a.args[1].is_param) {
                    const int u = a.args[0].index;
                    const int v = a.args[1].index;
                    if (u != v) {
                        static_neq_mask[static_cast<std::size_t>(u)] |=
                            (1U << static_cast<unsigned int>(v));
                        static_neq_mask[static_cast<std::size_t>(v)] |=
                            (1U << static_cast<unsigned int>(u));
                    }
                }
                if (pred_is_asymmetric_static[apid] && a.args[0].is_param) {
                    for (const auto& b : pa.static_pos) {
                        if (b.pred_id != a.pred_id || b.args.size() != 2ULL) continue;
                        if (!b.args[1].is_param) continue;
                        if (a.args[1].is_param == b.args[0].is_param &&
                            a.args[1].index == b.args[0].index) {
                            const int u = a.args[0].index;
                            const int v = b.args[1].index;
                            if (u != v) {
                                static_neq_mask[static_cast<std::size_t>(u)] |=
                                    (1U << static_cast<unsigned int>(v));
                                static_neq_mask[static_cast<std::size_t>(v)] |=
                                    (1U << static_cast<unsigned int>(u));
                            }
                        }
                    }
                }
            }
        }

        auto has_param_neq = [&](int v1, int v2) noexcept -> bool {
            if (cfg.use_v28_irreflexive &&
                (static_neq_mask[static_cast<std::size_t>(v1)] &
                 (1U << static_cast<unsigned int>(v2))) != 0U) {
                return true;
            }
            for (const auto& neq : pa.neqs) {
                if (neq.lhs.is_param && neq.rhs.is_param) {
                    if ((neq.lhs.index == v1 && neq.rhs.index == v2) ||
                        (neq.lhs.index == v2 && neq.rhs.index == v1)) {
                        return true;
                    }
                }
            }
            return false;
        };

        auto atoms_provably_disjoint = [&](const SplitParsedAtom& a1,
                                           const SplitParsedAtom& a2) noexcept -> bool {
            if (a1.pred_id != a2.pred_id || a1.args.size() != a2.args.size()) return true;
            for (std::size_t j = 0; j < a1.args.size(); ++j) {
                const auto& u = a1.args[j];
                const auto& v = a2.args[j];
                if (!u.is_param && !v.is_param) {
                    if (u.index != v.index) return true;
                } else if (u.is_param && !v.is_param) {
                    if (!test_b(dom_bits, static_cast<std::size_t>(u.index), v.index)) return true;
                } else if (!u.is_param && v.is_param) {
                    if (!test_b(dom_bits, static_cast<std::size_t>(v.index), u.index)) return true;
                } else if (u.index != v.index) {
                    if (!domains_overlap(u.index, v.index) || has_param_neq(u.index, v.index)) {
                        return true;
                    }
                }
            }
            return false;
        };

        ChosenSplit best;
        best.total_est = std::numeric_limits<double>::infinity();

        struct PairTighten {
            std::uint32_t sa_mask = 0U;
            std::size_t bound = 0ULL;
        };

        auto try_orientation = [&](std::uint32_t i_mask,
                                   const std::vector<int>& ivars,
                                   std::size_t base_idom,
                                   const std::vector<PairTighten>* extra_tightens,
                                   std::uint32_t g1_mask,
                                   std::uint32_t g2_mask) {
            if (g1_mask == 0U || g2_mask == 0U) return;
            if (!cfg.allow_0var_iface) {
                if (i_mask == 0U) return;
                bool couples_both = false;
                for (int iv : ivars) {
                    const std::uint32_t nb = adj[static_cast<std::size_t>(iv)];
                    if ((nb & g1_mask) != 0U && (nb & g2_mask) != 0U) {
                        couples_both = true;
                        break;
                    }
                }
                if (!couples_both) return;
            }
            std::size_t idom = base_idom;
            if (extra_tightens != nullptr) {
                for (const auto& pt : *extra_tightens) {
                    if ((pt.sa_mask & g2_mask) == 0U) {
                        idom = std::min(idom, pt.bound);
                    }
                }
            }
            if (idom == 0ULL || idom > cfg.max_lock_per_pred) return;
            const std::uint32_t x1_mask = g1_mask | i_mask;
            const std::uint32_t x2_mask = g2_mask | i_mask;

            // Check crossing neqs using strictly Phi_base domains:
            // - Provably disjoint under Phi_base alone -> already tautologically distinct.
            // - Singleton under Phi_base on one side -> exact unary (not (= ?other c)) on the
            //   opposite half (sound and complete modulo Phi_base, no s3 step needed).
            // - Otherwise -> at most 1 distinct source param u in g1_mask via tx_src + s3.
            int neq_src = -1;
            std::vector<int> neq_dsts;
            std::vector<std::pair<int, int>> extra_pre1_neq_const;
            std::vector<std::pair<int, int>> extra_pre2_neq_const;
            for (const auto& neq : pa.neqs) {
                if (!neq.lhs.is_param || !neq.rhs.is_param) continue;
                const std::uint32_t bl = 1U << static_cast<unsigned int>(neq.lhs.index);
                const std::uint32_t br = 1U << static_cast<unsigned int>(neq.rhs.index);
                int u = -1, v = -1;
                if ((g1_mask & bl) && (g2_mask & br)) {
                    u = neq.lhs.index;
                    v = neq.rhs.index;
                } else if ((g1_mask & br) && (g2_mask & bl)) {
                    u = neq.rhs.index;
                    v = neq.lhs.index;
                } else {
                    continue;
                }
                if (!base_domains_overlap(u, v)) continue;
                const std::size_t uu = static_cast<std::size_t>(u);
                const std::size_t uv = static_cast<std::size_t>(v);
                if (base_dom_size[uu] == 1ULL && base_dom_singleton[uu] >= 0) {
                    const std::pair<int, int> nc{v, base_dom_singleton[uu]};
                    if (std::find(extra_pre2_neq_const.begin(), extra_pre2_neq_const.end(), nc) ==
                        extra_pre2_neq_const.end()) {
                        extra_pre2_neq_const.push_back(nc);
                    }
                    continue;
                }
                if (base_dom_size[uv] == 1ULL && base_dom_singleton[uv] >= 0) {
                    const std::pair<int, int> nc{u, base_dom_singleton[uv]};
                    if (std::find(extra_pre1_neq_const.begin(), extra_pre1_neq_const.end(), nc) ==
                        extra_pre1_neq_const.end()) {
                        extra_pre1_neq_const.push_back(nc);
                    }
                    continue;
                }
                if (neq_src < 0) {
                    neq_src = u;
                } else if (neq_src != u) {
                    return; // >= 2 distinct crossing-neq source vars -> skip.
                }
                if (std::find(neq_dsts.begin(), neq_dsts.end(), v) == neq_dsts.end()) {
                    neq_dsts.push_back(v);
                }
            }
            const std::size_t ndom =
                (neq_src >= 0) ? dom_size[static_cast<std::size_t>(neq_src)] : 0ULL;
            if (ndom > cfg.max_lock_per_pred) return;
            const std::size_t schema_locks = idom + (neq_src >= 0 ? (ndom + 1ULL) : 0ULL);
            if (schema_locks + 1ULL > cfg.max_total_lock_facts) return;

            // Check exact non-interference between Eff_1 and (Pre_2 U Eff_2) under simultaneous
            // add-wins semantics:
            // - Eff_1 (adds and dels) must be disjoint from Pre_2 (pos and neg).
            // - Adds in Eff_1 must be disjoint from Dels in Eff_2 (add-then-del != add-wins).
            // - Dels in Eff_1 followed by Adds in Eff_2 yield True (identical to add-wins),
            //   and same-polarity (Add+Add, Del+Del) is idempotent.
            auto in_x2_only = [&](std::uint32_t m) noexcept -> bool {
                return (m & g2_mask) != 0U;
            };
            auto check_eff1_vs_all2 = [&](const std::vector<SplitParsedAtom>& eff1_list,
                                          bool is_add_list) -> bool {
                for (const auto& a1 : eff1_list) {
                    if (in_x2_only(a1.var_mask)) continue;
                    for (const auto& a2 : pa.fluent_pos_pre) {
                        if (in_x2_only(a2.var_mask) && !atoms_provably_disjoint(a1, a2)) return false;
                    }
                    for (const auto& a2 : pa.fluent_neg_pre) {
                        if (in_x2_only(a2.var_mask) && !atoms_provably_disjoint(a1, a2)) return false;
                    }
                    if (is_add_list) {
                        for (const auto& a2 : pa.dels) {
                            if (in_x2_only(a2.var_mask) && !atoms_provably_disjoint(a1, a2)) return false;
                        }
                    }
                }
                return true;
            };
            if (!check_eff1_vs_all2(pa.adds, true) || !check_eff1_vs_all2(pa.dels, false)) return;

            const double est1 = estimate_subset(x1_mask);
            const double est2 = estimate_subset(x2_mask);
            const double est3 =
                (neq_src >= 0) ? static_cast<double>(dom_size[static_cast<std::size_t>(neq_src)]) : 0.0;
            const double tot = est1 + est2 + est3;
            if (est_all <= cfg.min_est_threshold) {
                if (!cfg.allow_low_0var_est || i_mask != 0U ||
                    est_all < 2048.0 || tot > est_all * 0.15) {
                    return;
                }
            } else {
                if (tot > est_all * cfg.max_ratio) return;
            }

            int cur_fpre1 = 0;
            for (const auto& a : pa.fluent_pos_pre) {
                if ((a.var_mask & g2_mask) == 0U) ++cur_fpre1;
            }
            for (const auto& a : pa.fluent_neg_pre) {
                if ((a.var_mask & g2_mask) == 0U) ++cur_fpre1;
            }

            const int cur_has_neq = (neq_src >= 0) ? 1 : 0;
            const int best_has_neq = (best.neq_src_var >= 0) ? 1 : 0;
            const bool better =
                !best.valid ||
                (tot < best.total_est - 1e-6) ||
                (std::abs(tot - best.total_est) <= 1e-6 &&
                 (cur_has_neq < best_has_neq ||
                  (cfg.allow_2var_iface && cur_has_neq == best_has_neq &&
                   (schema_locks < best.lock_facts ||
                    (schema_locks == best.lock_facts &&
                     (cur_fpre1 > best.fluent_pre1 ||
                      (cur_fpre1 == best.fluent_pre1 && est1 < best.est1 - 1e-6)))))));
            if (better) {
                best.valid = true;
                best.iface_mask = i_mask;
                best.iface_vars = ivars;
                best.x1_mask = x1_mask;
                best.x2_mask = x2_mask;
                best.neq_src_var = neq_src;
                best.neq_dst_vars = std::move(neq_dsts);
                best.extra_pre1_neq_const = std::move(extra_pre1_neq_const);
                best.extra_pre2_neq_const = std::move(extra_pre2_neq_const);
                best.est_all = est_all;
                best.est1 = est1;
                best.total_est = tot;
                best.lock_facts = schema_locks;
                best.fluent_pre1 = cur_fpre1;
            }
        };

        auto search_separator = [&](std::uint32_t i_mask,
                                    const std::vector<int>& ivars,
                                    std::size_t base_idom,
                                    const std::vector<PairTighten>* extra_tightens = nullptr) {
            std::size_t opt_idom = base_idom;
            if (extra_tightens != nullptr) {
                for (const auto& pt : *extra_tightens) {
                    opt_idom = std::min(opt_idom, pt.bound);
                }
            }
            if (opt_idom == 0ULL || opt_idom > cfg.max_lock_per_pred) return;
            std::uint32_t unvisited = all_mask & ~i_mask;
            std::vector<std::uint32_t> comps;
            while (unvisited != 0U) {
                const int start = std::countr_zero(unvisited);
                std::uint32_t comp = 0U;
                std::uint32_t frontier = 1U << static_cast<unsigned int>(start);
                unvisited &= ~frontier;
                while (frontier != 0U) {
                    const int u = std::countr_zero(frontier);
                    frontier &= (frontier - 1U);
                    comp |= (1U << static_cast<unsigned int>(u));
                    const std::uint32_t nbs = adj[static_cast<std::size_t>(u)] & unvisited;
                    frontier |= nbs;
                    unvisited &= ~nbs;
                }
                comps.push_back(comp);
            }
            const std::size_t r = comps.size();
            if (r < 2ULL) return;

            if (r <= 10ULL) {
                const std::uint32_t lim = 1U << static_cast<unsigned int>(r - 1ULL);
                for (std::uint32_t sub = 1U; sub < lim; ++sub) {
                    std::uint32_t m1 = 0U;
                    std::uint32_t m2 = 0U;
                    for (std::size_t ci = 0; ci < r; ++ci) {
                        if (sub & (1U << static_cast<unsigned int>(ci))) m1 |= comps[ci];
                        else m2 |= comps[ci];
                    }
                    try_orientation(i_mask, ivars, base_idom, extra_tightens, m1, m2);
                    try_orientation(i_mask, ivars, base_idom, extra_tightens, m2, m1);
                }
            } else {
                // Greedy log-balanced bipartition + single-component splits when r > 10.
                std::vector<std::pair<double, std::uint32_t>> cw;
                cw.reserve(r);
                for (std::uint32_t c : comps) {
                    cw.emplace_back(std::log(std::max(1.0, estimate_subset(c | i_mask))), c);
                }
                std::sort(cw.begin(), cw.end(),
                          [](const auto& a, const auto& b) { return a.first > b.first; });
                std::uint32_t m1 = 0U, m2 = 0U;
                double w1 = 0.0, w2 = 0.0;
                for (const auto& [w, cm] : cw) {
                    if (w1 <= w2) { m1 |= cm; w1 += w; }
                    else { m2 |= cm; w2 += w; }
                }
                try_orientation(i_mask, ivars, base_idom, extra_tightens, m1, m2);
                try_orientation(i_mask, ivars, base_idom, extra_tightens, m2, m1);
                for (std::uint32_t c : comps) {
                    const std::uint32_t rest = (all_mask & ~i_mask) & ~c;
                    try_orientation(i_mask, ivars, base_idom, extra_tightens, c, rest);
                    try_orientation(i_mask, ivars, base_idom, extra_tightens, rest, c);
                }
            }
        };

        // Try separator I = empty (0-var, if allowed) and every single-parameter separator I = {v}.
        std::vector<int> ivars_buf;
        ivars_buf.reserve(2);
        if (cfg.allow_0var_iface) {
            search_separator(0U, ivars_buf, 1ULL);
        }
        for (int v = 0; v < K; ++v) {
            const std::size_t d = dom_size[static_cast<std::size_t>(v)];
            if (d == 0ULL || d > cfg.max_lock_per_pred) continue;
            ivars_buf.assign(1, v);
            search_separator(1U << static_cast<unsigned int>(v), ivars_buf, d);
        }

        // Under v26_ground_split, also try 2-variable separators I = {v1, v2} (treewidth-2).
        if (cfg.allow_2var_iface && K >= 4 && est_all > cfg.min_est_threshold) {
            for (int v1 = 0; v1 < K; ++v1) {
                if (guard.elapsed_sec() >= split_dl) break;
                const std::size_t d1 = dom_size[static_cast<std::size_t>(v1)];
                if (d1 == 0ULL) continue;
                for (int v2 = v1 + 1; v2 < K; ++v2) {
                    const std::size_t d2 = dom_size[static_cast<std::size_t>(v2)];
                    if (d2 == 0ULL) continue;
                    const std::uint32_t pair_mask =
                        (1U << static_cast<unsigned int>(v1)) |
                        (1U << static_cast<unsigned int>(v2));

                    std::size_t base_pair_bound = cfg.max_lock_per_pred + 1ULL;
                    if (d1 <= cfg.max_lock_per_pred && d2 <= cfg.max_lock_per_pred &&
                        d1 <= (std::numeric_limits<std::size_t>::max() / d2)) {
                        base_pair_bound = d1 * d2;
                    }
                    for (const auto& eq : pa.eqs) {
                        if (eq.lhs.is_param && eq.rhs.is_param &&
                            ((eq.lhs.index == v1 && eq.rhs.index == v2) ||
                             (eq.lhs.index == v2 && eq.rhs.index == v1))) {
                            base_pair_bound = std::min(base_pair_bound, std::min(d1, d2));
                        }
                    }
                    std::vector<PairTighten> extra_tightens;
                    for (std::size_t si = 0; si < pa.static_pos.size() && base_pair_bound > 0ULL; ++si) {
                        const auto& sa = pa.static_pos[si];
                        if ((sa.var_mask & pair_mask) != pair_mask) continue;
                        if (sa.var_mask == pair_mask) {
                            base_pair_bound = std::min(base_pair_bound, sa_stats[si].valid_tuples);
                            continue;
                        }
                        std::size_t sa_pair_bound = sa_stats[si].valid_tuples;
                        const auto& tuples = static_tuples[static_cast<std::size_t>(sa.pred_id)];
                        if (tuples.size() <= 50000ULL && sa_stats[si].valid_tuples > 0ULL) {
                            int pos1 = -1;
                            int pos2 = -1;
                            const std::size_t arity = sa.args.size();
                            for (std::size_t pos = 0; pos < arity; ++pos) {
                                if (sa.args[pos].is_param) {
                                    if (sa.args[pos].index == v1 && pos1 < 0) pos1 = static_cast<int>(pos);
                                    if (sa.args[pos].index == v2 && pos2 < 0) pos2 = static_cast<int>(pos);
                                }
                            }
                            if (pos1 >= 0 && pos2 >= 0) {
                                std::unordered_set<std::uint64_t> seen_pairs;
                                bool exceeded = false;
                                for (const auto& tup : tuples) {
                                    bool ok = true;
                                    for (std::size_t pos = 0; pos < arity; ++pos) {
                                        const auto& ar = sa.args[pos];
                                        if (!ar.is_param) {
                                            if (tup[pos] != ar.index) { ok = false; break; }
                                        } else if (!test_b(dom_bits, static_cast<std::size_t>(ar.index), tup[pos])) {
                                            ok = false;
                                            break;
                                        }
                                    }
                                    if (!ok) continue;
                                    for (std::size_t p1 = 0; p1 < arity && ok; ++p1) {
                                        if (!sa.args[p1].is_param) continue;
                                        for (std::size_t p2 = p1 + 1; p2 < arity; ++p2) {
                                            if (sa.args[p2].is_param && sa.args[p1].index == sa.args[p2].index &&
                                                tup[p1] != tup[p2]) {
                                                ok = false;
                                                break;
                                            }
                                        }
                                    }
                                    if (!ok) continue;
                                    const std::uint64_t key =
                                        (static_cast<std::uint64_t>(static_cast<std::uint32_t>(
                                             tup[static_cast<std::size_t>(pos1)]))
                                         << 32) |
                                        static_cast<std::uint64_t>(static_cast<std::uint32_t>(
                                            tup[static_cast<std::size_t>(pos2)]));
                                    seen_pairs.insert(key);
                                    if (seen_pairs.size() > cfg.max_lock_per_pred) {
                                        exceeded = true;
                                        break;
                                    }
                                }
                                if (!exceeded) {
                                    sa_pair_bound = std::min(sa_pair_bound, seen_pairs.size());
                                }
                            }
                        }
                        if (sa_pair_bound < base_pair_bound) {
                            extra_tightens.push_back(PairTighten{sa.var_mask, sa_pair_bound});
                        }
                    }
                    for (std::size_t si = 0; si < pa.static_ors.size() && base_pair_bound > 0ULL; ++si) {
                        const auto& sor = pa.static_ors[si];
                        if (sor_stats[si].uniform_vars && sor.var_mask == pair_mask) {
                            base_pair_bound = std::min(base_pair_bound, sor_stats[si].valid_tuples);
                        }
                    }
                    std::size_t opt_bound = base_pair_bound;
                    for (const auto& pt : extra_tightens) {
                        opt_bound = std::min(opt_bound, pt.bound);
                    }
                    if (opt_bound == 0ULL || opt_bound > cfg.max_lock_per_pred) continue;
                    ivars_buf.clear();
                    ivars_buf.push_back(v1);
                    ivars_buf.push_back(v2);
                    search_separator(pair_mask, ivars_buf, base_pair_bound,
                                     extra_tightens.empty() ? nullptr : &extra_tightens);
                }
            }
        }

        if (best.valid) {
            best.parsed = std::move(pa);
            any_split_chosen = true;
            chosen_splits[aid] = std::move(best);
        }
    }

    if (!any_split_chosen) return false;

    // Enforce global synthetic lock-fact cap across all selected split schemas,
    // prioritizing largest absolute op reduction.
    std::vector<std::size_t> cand_aids;
    for (std::size_t aid = 0; aid < chosen_splits.size(); ++aid) {
        if (chosen_splits[aid].valid) cand_aids.push_back(aid);
    }
    std::sort(cand_aids.begin(), cand_aids.end(), [&](std::size_t a, std::size_t b) {
        const auto& ca = chosen_splits[a];
        const auto& cb = chosen_splits[b];
        return (ca.est_all - ca.total_est) > (cb.est_all - cb.total_est);
    });
    std::size_t used_locks = 1ULL; // 1 for __ap_tx_idle__
    bool kept_any = false;
    for (std::size_t aid : cand_aids) {
        auto& cs = chosen_splits[aid];
        if (used_locks + cs.lock_facts <= cfg.max_total_lock_facts) {
            used_locks += cs.lock_facts;
            kept_any = true;
        } else {
            cs.valid = false;
        }
    }
    if (!kept_any) return false;
    if (out_lock_facts) *out_lock_facts = used_locks;

    // 3. Construct transformed DomainAST, ProblemAST, and SplitActionPlanMap.
    out_domain = domain;
    out_problem = problem;
    out_map.entries.clear();

    std::unordered_set<std::string> used_preds;
    for (const auto& p : out_domain.predicates) used_preds.insert(p.name);
    std::unordered_set<std::string> used_acts;
    for (const auto& a : out_domain.actions) used_acts.insert(a.name);

    auto alloc_pred = [&](const std::string& base) -> std::string {
        std::string cand = base;
        int suf = 0;
        while (!used_preds.insert(cand).second) {
            cand = base + "_" + std::to_string(++suf);
        }
        return cand;
    };
    auto alloc_act = [&](const std::string& base) -> std::string {
        std::string cand = base;
        int suf = 0;
        while (!used_acts.insert(cand).second) {
            cand = base + "_" + std::to_string(++suf);
        }
        return cand;
    };

    const std::string tx_idle_pred = alloc_pred("__ap_tx_idle__");
    out_domain.predicates.push_back(PredicateDecl{tx_idle_pred, {}});
    out_problem.init_pos_atoms.push_back(Atom{tx_idle_pred, {}});

    auto tx_idle_formula = make_split_atom_formula(tx_idle_pred, {});
    if (!out_problem.goal || out_problem.goal->kind == Formula::Kind::True) {
        out_problem.goal = tx_idle_formula;
    } else {
        out_problem.goal = make_split_and_formula({out_problem.goal, tx_idle_formula});
    }

    const bool has_action_costs = detect_action_costs(domain, problem);
    std::vector<ActionDecl> new_actions;
    new_actions.reserve(domain.actions.size() + 8ULL);

    for (std::size_t aid = 0; aid < domain.actions.size(); ++aid) {
        const auto& orig = domain.actions[aid];
        const auto& cs = chosen_splits[aid];
        if (!cs.valid) {
            ActionDecl copy = orig;
            if (!copy.precondition || copy.precondition->kind == Formula::Kind::True) {
                copy.precondition = tx_idle_formula;
            } else {
                copy.precondition = make_split_and_formula({copy.precondition, tx_idle_formula});
            }
            new_actions.push_back(std::move(copy));
            continue;
        }

        const int K = static_cast<int>(orig.params.size());
        const std::uint32_t i_mask = cs.iface_mask;
        const std::uint32_t g2_mask = cs.x2_mask & ~i_mask;

        std::vector<int> x1_params;
        std::vector<int> x2_params;
        for (int p = 0; p < K; ++p) {
            const std::uint32_t bit = 1U << static_cast<unsigned int>(p);
            if (cs.x1_mask & bit) x1_params.push_back(p);
            if (cs.x2_mask & bit) x2_params.push_back(p);
        }

        const std::string tx_p1_pred = alloc_pred("__ap_tx_p1_" + std::to_string(aid));
        std::vector<TypedParam> tx_p1_params;
        tx_p1_params.reserve(cs.iface_vars.size());
        for (std::size_t ii = 0; ii < cs.iface_vars.size(); ++ii) {
            const int iv = cs.iface_vars[ii];
            tx_p1_params.push_back(TypedParam{
                "?__ap_i" + std::to_string(ii),
                orig.params[static_cast<std::size_t>(iv)].type});
        }
        out_domain.predicates.push_back(PredicateDecl{tx_p1_pred, std::move(tx_p1_params)});

        std::string tx_p2_pred;
        std::string tx_src_pred;
        const bool has_neq_step = (cs.neq_src_var >= 0);
        if (has_neq_step) {
            tx_p2_pred = alloc_pred("__ap_tx_p2_" + std::to_string(aid));
            tx_src_pred = alloc_pred("__ap_tx_src_" + std::to_string(aid));
            out_domain.predicates.push_back(PredicateDecl{tx_p2_pred, {}});
            out_domain.predicates.push_back(PredicateDecl{
                tx_src_pred, {TypedParam{"?__ap_s", TypeSpec::single("object")}}});
        }

        const std::string s1_name = alloc_act(orig.name + "__ap_s1_" + std::to_string(aid));
        const std::string s2_name = alloc_act(orig.name + "__ap_s2_" + std::to_string(aid));
        const std::string s3_name =
            has_neq_step ? alloc_act(orig.name + "__ap_s3_" + std::to_string(aid)) : std::string{};

        auto arg_to_term = [&](const TopLevelAtom::ArgRef& ar) -> Term {
            if (ar.is_param) {
                return Term{orig.params[static_cast<std::size_t>(ar.index)].name, true};
            }
            return Term{id_to_obj[static_cast<std::size_t>(ar.index)], false};
        };
        auto atom_to_terms = [&](const SplitParsedAtom& a) -> std::vector<Term> {
            std::vector<Term> ts;
            ts.reserve(a.args.size());
            for (const auto& ar : a.args) ts.push_back(arg_to_term(ar));
            return ts;
        };

        std::vector<Term> iface_terms;
        iface_terms.reserve(cs.iface_vars.size());
        for (int iv : cs.iface_vars) {
            iface_terms.push_back(Term{orig.params[static_cast<std::size_t>(iv)].name, true});
        }

        std::vector<std::shared_ptr<const Formula>> pre1;
        std::vector<std::shared_ptr<const Formula>> pre2;
        std::vector<std::shared_ptr<const Effect>> eff1;
        std::vector<std::shared_ptr<const Effect>> eff2;

        // Transaction protocol preconditions & effects.
        pre1.push_back(tx_idle_formula);
        eff1.push_back(make_split_atom_effect(tx_idle_pred, {}, true));
        eff1.push_back(make_split_atom_effect(tx_p1_pred, iface_terms, false));
        if (has_neq_step) {
            const Term src_t{orig.params[static_cast<std::size_t>(cs.neq_src_var)].name, true};
            eff1.push_back(make_split_atom_effect(tx_src_pred, {src_t}, false));
        }

        pre2.push_back(make_split_atom_formula(tx_p1_pred, iface_terms));
        if (has_neq_step) {
            for (int v : cs.neq_dst_vars) {
                const Term dst_t{orig.params[static_cast<std::size_t>(v)].name, true};
                pre2.push_back(make_split_not_formula(make_split_atom_formula(tx_src_pred, {dst_t})));
            }
        }
        eff2.push_back(make_split_atom_effect(tx_p1_pred, iface_terms, true));
        if (has_neq_step) {
            eff2.push_back(make_split_atom_effect(tx_p2_pred, {}, false));
        } else {
            eff2.push_back(make_split_atom_effect(tx_idle_pred, {}, false));
        }

        // Partition static preconditions (static atoms with vars subset of I go to both).
        auto push_static = [&](const SplitParsedAtom& a, bool neg) {
            auto f = make_split_atom_formula(id_to_pred[static_cast<std::size_t>(a.pred_id)],
                                             atom_to_terms(a));
            if (neg) f = make_split_not_formula(std::move(f));
            if ((a.var_mask & ~i_mask) == 0U) {
                pre1.push_back(f);
                pre2.push_back(std::move(f));
            } else if ((a.var_mask & g2_mask) != 0U) {
                pre2.push_back(std::move(f));
            } else {
                pre1.push_back(std::move(f));
            }
        };
        for (const auto& a : cs.parsed.static_pos) push_static(a, false);
        for (const auto& a : cs.parsed.static_neg) push_static(a, true);
        for (const auto& sor : cs.parsed.static_ors) {
            if ((sor.var_mask & ~i_mask) == 0U) {
                pre1.push_back(sor.formula_ptr);
                pre2.push_back(sor.formula_ptr);
            } else if ((sor.var_mask & g2_mask) != 0U) {
                pre2.push_back(sor.formula_ptr);
            } else {
                pre1.push_back(sor.formula_ptr);
            }
        }

        // Partition fluent preconditions (vars subset of X1 -> pre1, else pre2).
        auto push_fluent_pre = [&](const SplitParsedAtom& a, bool neg) {
            auto f = make_split_atom_formula(id_to_pred[static_cast<std::size_t>(a.pred_id)],
                                             atom_to_terms(a));
            if (neg) f = make_split_not_formula(std::move(f));
            if ((a.var_mask & g2_mask) != 0U) pre2.push_back(std::move(f));
            else pre1.push_back(std::move(f));
        };
        for (const auto& a : cs.parsed.fluent_pos_pre) push_fluent_pre(a, false);
        for (const auto& a : cs.parsed.fluent_neg_pre) push_fluent_pre(a, true);

        // Partition eqs and non-crossing neqs.
        for (const auto& eq : cs.parsed.eqs) {
            std::uint32_t m = 0U;
            if (eq.lhs.is_param) m |= (1U << static_cast<unsigned int>(eq.lhs.index));
            if (eq.rhs.is_param) m |= (1U << static_cast<unsigned int>(eq.rhs.index));
            auto f = make_split_eq_formula(arg_to_term(eq.lhs), arg_to_term(eq.rhs));
            if ((m & ~i_mask) == 0U) {
                pre1.push_back(f);
                pre2.push_back(std::move(f));
            } else if ((m & g2_mask) != 0U) {
                pre2.push_back(std::move(f));
            } else {
                pre1.push_back(std::move(f));
            }
        }
        for (const auto& neq : cs.parsed.neqs) {
            std::uint32_t m = 0U;
            if (neq.lhs.is_param) m |= (1U << static_cast<unsigned int>(neq.lhs.index));
            if (neq.rhs.is_param) m |= (1U << static_cast<unsigned int>(neq.rhs.index));
            const bool in_g1 = (m & (cs.x1_mask & ~i_mask)) != 0U;
            const bool in_g2 = (m & g2_mask) != 0U;
            if (in_g1 && in_g2) continue; // Handled by tx-src, extra_pre*_neq_const, or Phi_base-disjoint domains.
            auto f = make_split_not_formula(
                make_split_eq_formula(arg_to_term(neq.lhs), arg_to_term(neq.rhs)));
            if ((m & ~i_mask) == 0U) {
                pre1.push_back(f);
                pre2.push_back(std::move(f));
            } else if (in_g2) {
                pre2.push_back(std::move(f));
            } else {
                pre1.push_back(std::move(f));
            }
        }
        for (const auto& [pidx, oid] : cs.extra_pre1_neq_const) {
            pre1.push_back(make_split_not_formula(make_split_eq_formula(
                Term{orig.params[static_cast<std::size_t>(pidx)].name, true},
                Term{id_to_obj[static_cast<std::size_t>(oid)], false})));
        }
        for (const auto& [pidx, oid] : cs.extra_pre2_neq_const) {
            pre2.push_back(make_split_not_formula(make_split_eq_formula(
                Term{orig.params[static_cast<std::size_t>(pidx)].name, true},
                Term{id_to_obj[static_cast<std::size_t>(oid)], false})));
        }

        // Partition fluent effects & numeric cost terms.
        for (const auto& a : cs.parsed.adds) {
            auto e = make_split_atom_effect(id_to_pred[static_cast<std::size_t>(a.pred_id)],
                                            atom_to_terms(a), false);
            if ((a.var_mask & g2_mask) != 0U) eff2.push_back(std::move(e));
            else eff1.push_back(std::move(e));
        }
        for (const auto& a : cs.parsed.dels) {
            auto e = make_split_atom_effect(id_to_pred[static_cast<std::size_t>(a.pred_id)],
                                            atom_to_terms(a), true);
            if ((a.var_mask & g2_mask) != 0U) eff2.push_back(std::move(e));
            else eff1.push_back(std::move(e));
        }
        for (const auto& co : cs.parsed.cost_ops) {
            if ((co.var_mask & g2_mask) != 0U) eff2.push_back(co.eff_ptr);
            else eff1.push_back(co.eff_ptr);
        }
        if (!has_action_costs) {
            // In unit-cost domains, split1 pays cost 1.0 and split2/split3 pay cost 0.0.
            eff2.push_back(make_split_zero_cost_effect());
        }

        ActionDecl s1;
        s1.name = s1_name;
        s1.params.reserve(x1_params.size());
        for (int p : x1_params) s1.params.push_back(orig.params[static_cast<std::size_t>(p)]);
        s1.precondition = make_split_and_formula(std::move(pre1));
        s1.effect = make_split_and_effect(std::move(eff1));
        new_actions.push_back(std::move(s1));

        ActionDecl s2;
        s2.name = s2_name;
        s2.params.reserve(x2_params.size());
        for (int p : x2_params) s2.params.push_back(orig.params[static_cast<std::size_t>(p)]);
        s2.precondition = make_split_and_formula(std::move(pre2));
        s2.effect = make_split_and_effect(std::move(eff2));
        new_actions.push_back(std::move(s2));

        if (has_neq_step) {
            const auto& src_param = orig.params[static_cast<std::size_t>(cs.neq_src_var)];
            const Term src_t{src_param.name, true};
            ActionDecl s3;
            s3.name = s3_name;
            s3.params.push_back(src_param);
            s3.precondition = make_split_and_formula({
                make_split_atom_formula(tx_p2_pred, {}),
                make_split_atom_formula(tx_src_pred, {src_t})});
            std::vector<std::shared_ptr<const Effect>> eff3{
                make_split_atom_effect(tx_p2_pred, {}, true),
                make_split_atom_effect(tx_src_pred, {src_t}, true),
                make_split_atom_effect(tx_idle_pred, {}, false)};
            if (!has_action_costs) {
                eff3.push_back(make_split_zero_cost_effect());
            }
            s3.effect = make_split_and_effect(std::move(eff3));
            new_actions.push_back(std::move(s3));
        }

        SplitActionEntry entry;
        entry.orig_name = orig.name;
        entry.orig_arity = K;
        entry.split1_name = s1_name;
        entry.split2_name = s2_name;
        entry.split3_name = s3_name;
        entry.split3_orig_param = cs.neq_src_var;
        entry.split1_param_map = std::move(x1_params);
        entry.split2_param_map = std::move(x2_params);
        out_map.entries.push_back(std::move(entry));
    }

    out_domain.actions = std::move(new_actions);
    return !out_map.entries.empty();
}

} // namespace

bool desugar_split_plan(const SplitActionPlanMap& map,
                        std::vector<std::string>& plan) {
    if (!map.active()) return true;

    auto split_tokens = [](const std::string& line, std::vector<std::string>& toks) {
        toks.clear();
        std::size_t pos = 0;
        const std::size_t n = line.size();
        while (pos < n) {
            while (pos < n && (line[pos] == ' ' || line[pos] == '\t' || line[pos] == '\r' || line[pos] == '\n')) {
                ++pos;
            }
            if (pos >= n) break;
            const std::size_t start = pos;
            while (pos < n && line[pos] != ' ' && line[pos] != '\t' && line[pos] != '\r' && line[pos] != '\n') {
                ++pos;
            }
            toks.emplace_back(line.data() + start, pos - start);
        }
    };

    const std::size_t n_entries = map.entries.size();
    std::vector<bool> done(n_entries, false);
    std::size_t remaining = n_entries;

    std::vector<std::string> out_plan;
    std::vector<std::string> tok1;
    std::vector<std::string> tok2;
    std::vector<std::string> tok3;
    std::vector<std::string> orig_args;

    while (remaining > 0ULL) {
        std::unordered_set<std::string> pending_orig;
        pending_orig.reserve(remaining * 2ULL);
        for (std::size_t idx = 0; idx < n_entries; ++idx) {
            if (!done[idx]) pending_orig.insert(map.entries[idx].orig_name);
        }

        std::vector<std::size_t> layer;
        layer.reserve(remaining);
        std::unordered_map<std::string, std::size_t> s1_to_idx;
        std::unordered_set<std::string> s2_or_s3_names;
        for (std::size_t idx = 0; idx < n_entries; ++idx) {
            if (done[idx]) continue;
            const auto& e = map.entries[idx];
            if (pending_orig.contains(e.split1_name) ||
                pending_orig.contains(e.split2_name) ||
                (!e.split3_name.empty() && pending_orig.contains(e.split3_name))) {
                continue;
            }
            layer.push_back(idx);
            s1_to_idx[e.split1_name] = idx;
            s2_or_s3_names.insert(e.split2_name);
            if (!e.split3_name.empty()) {
                s2_or_s3_names.insert(e.split3_name);
            }
        }
        if (layer.empty()) return false;

        out_plan.clear();
        out_plan.reserve(plan.size());

        std::size_t i = 0;
        while (i < plan.size()) {
            split_tokens(plan[i], tok1);
            if (tok1.empty()) {
                ++i;
                continue;
            }
            auto it = s1_to_idx.find(tok1[0]);
            if (it == s1_to_idx.end()) {
                if (s2_or_s3_names.contains(tok1[0])) {
                    return false; // Unexpected split2/split3 outside valid transaction.
                }
                out_plan.push_back(plan[i]);
                ++i;
                continue;
            }

            const auto& e = map.entries[it->second];
            if (tok1.size() != 1ULL + e.split1_param_map.size()) return false;
            if (i + 1ULL >= plan.size()) return false;

            split_tokens(plan[i + 1ULL], tok2);
            if (tok2.size() != 1ULL + e.split2_param_map.size() || tok2[0] != e.split2_name) {
                return false;
            }

            orig_args.assign(static_cast<std::size_t>(e.orig_arity), std::string{});
            for (std::size_t k = 0; k < e.split1_param_map.size(); ++k) {
                const int pidx = e.split1_param_map[k];
                if (pidx < 0 || pidx >= e.orig_arity) return false;
                orig_args[static_cast<std::size_t>(pidx)] = tok1[1ULL + k];
            }
            for (std::size_t k = 0; k < e.split2_param_map.size(); ++k) {
                const int pidx = e.split2_param_map[k];
                if (pidx < 0 || pidx >= e.orig_arity) return false;
                auto& slot = orig_args[static_cast<std::size_t>(pidx)];
                if (slot.empty()) {
                    slot = tok2[1ULL + k];
                } else if (slot != tok2[1ULL + k]) {
                    return false; // Mismatched shared interface argument.
                }
            }
            for (const auto& a : orig_args) {
                if (a.empty()) return false;
            }

            if (!e.split3_name.empty()) {
                if (i + 2ULL >= plan.size()) return false;
                split_tokens(plan[i + 2ULL], tok3);
                if (tok3.size() != 2ULL || tok3[0] != e.split3_name) return false;
                if (e.split3_orig_param < 0 || e.split3_orig_param >= e.orig_arity ||
                    tok3[1] != orig_args[static_cast<std::size_t>(e.split3_orig_param)]) {
                    return false;
                }
                i += 3ULL;
            } else {
                i += 2ULL;
            }

            std::string rebuilt = e.orig_name;
            for (const auto& a : orig_args) {
                rebuilt.push_back(' ');
                rebuilt.append(a);
            }
            out_plan.push_back(std::move(rebuilt));
        }

        plan.swap(out_plan);
        for (std::size_t idx : layer) {
            done[idx] = true;
            --remaining;
        }
    }

    return true;
}

Task ground_task(const DomainAST& domain,
                 const ProblemAST& problem,
                 ResourceGuard& guard,
                 bool v21_fixes,
                 bool v22_bwd_prune,
                 bool v23_bwd_gate,
                 bool v24_axioms,
                 bool v24_ground_opt,
                 bool v25_ground_opt,
                 SplitActionPlanMap* out_split_map,
                 bool v26_ground_split,
                 bool v28_split_ground,
                 bool v29_ground,
                 bool v30_ground) {
    if (out_split_map) {
        out_split_map->entries.clear();
    }
    const bool eff_v29_ground = v29_ground && v28_split_ground && v26_ground_split;
    if (!v25_ground_opt || out_split_map == nullptr) {
        Grounder g(domain, problem, guard, v21_fixes, v22_bwd_prune, v23_bwd_gate,
                   v24_axioms, v24_ground_opt, v25_ground_opt, 0ULL, v26_ground_split,
                   v28_split_ground, eff_v29_ground, v30_ground);
        return g.run();
    }

    auto has_headroom = [&]() -> bool {
        const double tl = guard.time_limit_sec();
        const bool time_ok = (tl < 0.0) || (guard.elapsed_sec() < tl * 0.85);
        const bool mem_ok =
            (guard.memory_limit_mb() == 0ULL) ||
            (guard.current_rss_bytes() < guard.memory_limit_mb() * 750ULL * 1024ULL);
        return time_ok && mem_ok;
    };

    auto run_round2 = [&](const DomainAST& r1_dom,
                          const ProblemAST& r1_prob,
                          const SplitConfig& r2_base_cfg,
                          std::size_t r1_locks,
                          SplitActionPlanMap& map_io,
                          DomainAST& r2_dom,
                          ProblemAST& r2_prob) -> bool {
        const std::size_t rem_locks =
            (r2_base_cfg.max_total_lock_facts > r1_locks)
                ? (r2_base_cfg.max_total_lock_facts - r1_locks)
                : 0ULL;
        if (rem_locks < 2ULL) return false;
        std::unordered_set<std::string> r1_halves;
        r1_halves.reserve(map_io.entries.size() * 4ULL);
        for (const auto& e : map_io.entries) {
            r1_halves.insert(e.split1_name);
            r1_halves.insert(e.split2_name);
        }
        SplitConfig r2_cfg = r2_base_cfg;
        r2_cfg.min_arity = 4ULL;
        r2_cfg.max_total_lock_facts = rem_locks;
        r2_cfg.only_actions = &r1_halves;
        SplitActionPlanMap map2;
        if (try_split_action_schemas(r1_dom, r1_prob, guard, r2_dom, r2_prob, map2, r2_cfg)) {
            for (auto& e : map2.entries) {
                map_io.entries.push_back(std::move(e));
            }
            return true;
        }
        return false;
    };

    // Reactive treewidth action-schema splitting:
    // - Always attempt standard unsplit grounding first (0 overhead on tasks grounding cleanly
    //   below 200k operators, or below 1M when v28_split_ground is disabled).
    // - When unsplit grounding lands in the (200k, 1M] "unsplit valley" under v28_split_ground,
    //   selectively test non-zero-separator splitting of bloated schemas (>= 60k ops) and commit
    //   only if total ops drop by >= 2.5x or fall to <= 200k (unlocking h^2/h_add/landmarks/RB).
    // - When unsplit grounding trips kSplitTriggerOps (1M) or hits the hard operator limit,
    //   activate generalized 0/1/2-var splitting (with relaxed max_ratio=0.35 and irreflexive/
    //   asymmetric static binary disjointness under v28_split_ground) and Round-2 splitting.
    constexpr std::size_t kSplitTriggerOps = 1000000ULL;
    constexpr std::size_t kSub1MSplitMinOps = 650000ULL;
    constexpr std::size_t kSub1MSchemaMinOps = 60000ULL;

    bool hit_soft_limit = false;
    bool hit_hard_op_limit = false;
    std::exception_ptr hard_exc;
    Task orig_task;
    bool orig_done = false;
    std::size_t est_base_facts = 0ULL;
    try {
        Grounder g(domain, problem, guard, v21_fixes, v22_bwd_prune, v23_bwd_gate,
                   v24_axioms, v24_ground_opt, v25_ground_opt, kSplitTriggerOps,
                   v26_ground_split, v28_split_ground, eff_v29_ground, v30_ground,
                   &est_base_facts);
        orig_task = g.run();
        orig_done = true;
    } catch (const SplitFallbackTrigger&) {
        hit_soft_limit = true;
    } catch (const ResourceLimitException& e) {
        if (std::string_view(e.what()).find("operator limit") == std::string_view::npos) {
            throw;
        }
        hit_hard_op_limit = true;
        hard_exc = std::current_exception();
    }

    if (orig_done) {
        const std::size_t orig_ops = orig_task.operators.size();
        const bool is_sub1m_valley = (orig_ops > kSub1MSplitMinOps);
        const bool sub1m_high_density =
            orig_task.num_base_facts > 0 &&
            orig_ops >= static_cast<std::size_t>(orig_task.num_base_facts) * 120ULL;
        const bool is_high_density_sub650k =
            eff_v29_ground && orig_ops >= 100000ULL && orig_ops <= kSub1MSplitMinOps &&
            orig_task.num_base_facts > 0 &&
            orig_ops >= static_cast<std::size_t>(orig_task.num_base_facts) * 250ULL;
        if (v28_split_ground && v26_ground_split &&
            (is_sub1m_valley || is_high_density_sub650k) &&
            domain.derived_predicates.empty() && !orig_task.has_axioms() &&
            has_headroom()) {
            std::unordered_map<std::string, std::size_t> schema_ops;
            schema_ops.reserve(domain.actions.size() * 2ULL + 8ULL);
            for (const auto& op : orig_task.operators) {
                if (op.name_len == 0U) continue;
                const std::string_view sv(orig_task.op_name_pool.data() + op.name_offset, op.name_len);
                const std::size_t sp = sv.find(' ');
                const std::string_view sname = (sp == std::string_view::npos) ? sv : sv.substr(0, sp);
                ++schema_ops[std::string(sname)];
            }
            const std::size_t schema_min_ops =
                is_high_density_sub650k ? 10000ULL : kSub1MSchemaMinOps;
            std::unordered_set<std::string> heavy_schemas;
            for (const auto& [sname, cnt] : schema_ops) {
                if (cnt >= schema_min_ops) {
                    heavy_schemas.insert(sname);
                }
            }
            if (!heavy_schemas.empty()) {
                SplitConfig sub_cfg;
                sub_cfg.min_arity = 4ULL;
                sub_cfg.min_est_threshold = 8192.0;
                sub_cfg.max_ratio = 0.25;
                const std::size_t adaptive_total = std::clamp<std::size_t>(
                    static_cast<std::size_t>(std::max(0, orig_task.num_base_facts)) / 8ULL,
                    512ULL, 1024ULL);
                sub_cfg.max_total_lock_facts = adaptive_total;
                sub_cfg.max_lock_per_pred = std::min<std::size_t>(512ULL, adaptive_total / 2ULL);
                sub_cfg.allow_0var_iface = false; // Never split on 0-var separator below 1M
                sub_cfg.allow_2var_iface = true;
                sub_cfg.allow_low_0var_est = false;
                sub_cfg.use_v28_irreflexive = true;
                sub_cfg.only_actions = &heavy_schemas;

                DomainAST split_domain;
                ProblemAST split_problem;
                SplitActionPlanMap cand_map;
                std::size_t r1_locks = 0ULL;
                if (try_split_action_schemas(domain, problem, guard, split_domain, split_problem,
                                             cand_map, sub_cfg, &r1_locks)) {
                    std::size_t split_orig_ops = 0ULL;
                    for (const auto& e : cand_map.entries) {
                        auto it = schema_ops.find(e.orig_name);
                        if (it != schema_ops.end()) split_orig_ops += it->second;
                    }
                    const std::size_t unsplit_ops =
                        (orig_ops > split_orig_ops) ? (orig_ops - split_orig_ops) : 0ULL;
                    const bool can_achieve_target =
                        is_high_density_sub650k
                            ? (unsplit_ops * 10ULL <= orig_ops && unsplit_ops <= 25000ULL)
                            : (eff_v29_ground
                                   ? (unsplit_ops * 5ULL <= orig_ops * 2ULL)
                                   : ((unsplit_ops <= kSub1MSplitMinOps) ||
                                      (unsplit_ops * 5ULL <= orig_ops * 2ULL)));
                    if (can_achieve_target && has_headroom()) {
                        DomainAST split_domain2;
                        ProblemAST split_problem2;
                        const bool did_r2 = run_round2(split_domain, split_problem, sub_cfg, r1_locks,
                                                       cand_map, split_domain2, split_problem2);
                        const DomainAST* active_dom = did_r2 ? &split_domain2 : &split_domain;
                        const ProblemAST* active_prob = did_r2 ? &split_problem2 : &split_problem;
                        const std::size_t accept_cap =
                            is_high_density_sub650k
                                ? std::min<std::size_t>(orig_ops / 10ULL, 25000ULL)
                                : (eff_v29_ground
                                       ? ((orig_ops * 2ULL) / 5ULL)
                                       : std::max<std::size_t>(kSub1MSplitMinOps,
                                                               (orig_ops * 2ULL) / 5ULL));
                        try {
                            Grounder gs(*active_dom, *active_prob, guard, v21_fixes, v22_bwd_prune,
                                        v23_bwd_gate, v24_axioms, v24_ground_opt, v25_ground_opt,
                                        accept_cap, v26_ground_split, v28_split_ground,
                                        eff_v29_ground, v30_ground);
                            Task split_task = gs.run();
                            const std::size_t new_ops = split_task.operators.size();
                            const bool sub1m_massive_red =
                                v30_ground
                                    ? (new_ops * 10ULL <= orig_ops && new_ops <= 100000ULL)
                                    : (new_ops * 20ULL <= orig_ops && new_ops <= 30000ULL);
                            const bool accept =
                                is_high_density_sub650k
                                    ? (new_ops * 10ULL <= orig_ops && new_ops <= 25000ULL)
                                    : (eff_v29_ground
                                           ? ((sub1m_high_density && new_ops * 5ULL <= orig_ops * 2ULL) ||
                                              sub1m_massive_red)
                                           : ((new_ops <= kSub1MSplitMinOps && new_ops < orig_ops) ||
                                              (new_ops * 5ULL <= orig_ops * 2ULL)));
                            if (accept) {
                                *out_split_map = std::move(cand_map);
                                return split_task;
                            }
                        } catch (const SplitFallbackTrigger&) {
                        } catch (const ResourceLimitException&) {
                        } catch (const std::bad_alloc&) {
                        }
                    }
                }
            }
        }
        return orig_task;
    }

    if ((hit_soft_limit || hit_hard_op_limit) && has_headroom()) {
        SplitConfig cfg;
        if (v26_ground_split) {
            cfg.min_arity = 4ULL;
            cfg.min_est_threshold = 8192.0;
            cfg.max_ratio = v28_split_ground ? 0.35 : 0.25;
            if (v30_ground) {
                const std::size_t adaptive_total = std::clamp<std::size_t>(
                    est_base_facts / 8ULL, 512ULL, 1024ULL);
                cfg.max_total_lock_facts = adaptive_total;
                cfg.max_lock_per_pred = std::min<std::size_t>(512ULL, adaptive_total / 2ULL);
            } else {
                cfg.max_lock_per_pred = 256ULL;
                cfg.max_total_lock_facts = 512ULL;
            }
            cfg.allow_0var_iface = true;
            cfg.allow_2var_iface = true;
            cfg.allow_low_0var_est = true;
            cfg.use_v28_irreflexive = v28_split_ground;
        }
        DomainAST split_domain;
        ProblemAST split_problem;
        std::size_t r1_locks = 0ULL;
        if (try_split_action_schemas(domain, problem, guard, split_domain, split_problem,
                                     *out_split_map, cfg, &r1_locks)) {
            DomainAST split_domain2;
            ProblemAST split_problem2;
            const bool did_r2 = run_round2(split_domain, split_problem, cfg, r1_locks,
                                           *out_split_map, split_domain2, split_problem2);
            const DomainAST* active_dom = did_r2 ? &split_domain2 : &split_domain;
            const ProblemAST* active_prob = did_r2 ? &split_problem2 : &split_problem;
            try {
                Grounder g(*active_dom, *active_prob, guard, v21_fixes, v22_bwd_prune, v23_bwd_gate,
                           v24_axioms, v24_ground_opt, v25_ground_opt, 0ULL, v26_ground_split,
                           v28_split_ground, eff_v29_ground, v30_ground);
                return g.run();
            } catch (...) {
                out_split_map->entries.clear();
                throw;
            }
        }
        out_split_map->entries.clear();
    }

    if (hit_hard_op_limit) {
        std::rethrow_exception(hard_exc);
    }
    // Soft trigger tripped but no schema qualified for splitting; finish normal unsplit grounding.
    Grounder g(domain, problem, guard, v21_fixes, v22_bwd_prune, v23_bwd_gate,
               v24_axioms, v24_ground_opt, v25_ground_opt, 0ULL, v26_ground_split,
               v28_split_ground, eff_v29_ground, v30_ground);
    return g.run();
}

} // namespace autoplan
