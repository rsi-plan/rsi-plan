#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace autoplan {

struct CondNode {
    enum class Kind {
        True,
        False,
        Atom,
        Not,
        And,
        Or
    };
    Kind kind = Kind::True;
    int fact_id = -1;
    std::vector<int> children; // indices into Task::cond_nodes
};

struct CondEffect {
    std::vector<int> pos_cond;
    std::vector<int> neg_cond;
    int extra_cond = -1; // -1 if none
    std::vector<int> adds;
    std::vector<int> dels;
};

struct Axiom {
    int head_fact_id = -1;
    std::vector<int> pos_cond;
    std::vector<int> neg_cond;
    int extra_cond = -1;
};

struct GroundOperator {
    std::uint32_t name_offset = 0;
    std::uint32_t name_len = 0;
    double cost = 1.0;
    std::vector<int> pos_pre;
    std::vector<int> neg_pre;
    int extra_cond = -1; // -1 if none
    std::vector<int> add_effects;
    std::vector<int> del_effects;
    std::vector<CondEffect> cond_effects;
};

struct State {
    std::vector<std::uint64_t> words;

    State() = default;
    explicit State(int num_facts)
        : words((static_cast<std::size_t>(num_facts) + 63) / 64, 0ULL) {}

    bool test(int fact) const {
        return (words[static_cast<std::size_t>(fact) >> 6] >> (fact & 63)) & 1ULL;
    }

    void set(int fact) {
        words[static_cast<std::size_t>(fact) >> 6] |= (1ULL << (fact & 63));
    }

    void clear(int fact) {
        words[static_cast<std::size_t>(fact) >> 6] &= ~(1ULL << (fact & 63));
    }

    void clear_range(int begin_fact, int end_fact) {
        if (begin_fact >= end_fact || words.empty()) return;
        std::size_t b = (begin_fact > 0) ? static_cast<std::size_t>(begin_fact) : 0ULL;
        std::size_t e = static_cast<std::size_t>(end_fact);
        std::size_t total_bits = words.size() * 64ULL;
        if (e > total_bits) e = total_bits;
        if (b >= e) return;

        std::size_t first_word = b >> 6;
        std::size_t last_word = (e - 1ULL) >> 6;
        unsigned int first_bit = static_cast<unsigned int>(b & 63ULL);
        unsigned int end_bit = static_cast<unsigned int>(e & 63ULL);

        std::uint64_t start_mask = (~0ULL) << first_bit;
        std::uint64_t end_mask = (end_bit == 0U) ? (~0ULL) : ((1ULL << end_bit) - 1ULL);

        if (first_word == last_word) {
            words[first_word] &= ~(start_mask & end_mask);
        } else {
            words[first_word] &= ~start_mask;
            for (std::size_t w = first_word + 1; w < last_word; ++w) {
                words[w] = 0ULL;
            }
            words[last_word] &= ~end_mask;
        }
    }

    bool operator==(const State& other) const = default;
};

using WorkingState = State;

struct StateHash {
    std::size_t operator()(const State& s) const noexcept {
        std::uint64_t h = 0x9e3779b97f4a7c15ULL;
        for (std::uint64_t w : s.words) {
            w += 0x9e3779b97f4a7c15ULL;
            w = (w ^ (w >> 30)) * 0xbf58476d1ce4e5b9ULL;
            w = (w ^ (w >> 27)) * 0x94d049bb133111ebULL;
            w ^= (w >> 31);
            h ^= w + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return static_cast<std::size_t>(h);
    }
};

struct LiftedInvariantArg {
    enum class Kind : std::uint8_t {
        Param,
        Counted,
        Const
    };
    Kind kind = Kind::Param;
    int param_idx = -1;
    std::string const_name;
};

struct LiftedInvariantPart {
    std::string predicate;
    int counted_pos = -1; // -1 if no counted position (e.g. 0-ary or all args fixed)
    std::vector<LiftedInvariantArg> args;
};

struct LiftedInvariant {
    int arity = 0; // number of fixed parameters
    std::vector<LiftedInvariantPart> parts;
};

struct Task {
    int num_base_facts = 0;
    int num_facts = 0;
    std::vector<std::string> fact_names;

    WorkingState initial_state;

    std::vector<int> goal_pos;
    std::vector<int> goal_neg;
    int goal_extra_cond = -1;

    std::vector<CondNode> cond_nodes;
    std::vector<GroundOperator> operators;
    std::vector<char> op_name_pool;
    std::vector<std::vector<Axiom>> strata_axioms;
    std::vector<bool> stratum_is_recursive;
    std::vector<LiftedInvariant> lifted_invariants;
    bool has_action_costs = false;

    bool has_axioms() const { return !strata_axioms.empty(); }

    bool has_conditional_effects() const {
        for (const auto& op : operators) {
            if (!op.cond_effects.empty()) return true;
        }
        return false;
    }

    bool has_extra_conds() const {
        if (goal_extra_cond >= 0) return true;
        for (const auto& op : operators) {
            if (op.extra_cond >= 0) return true;
            for (const auto& ce : op.cond_effects) {
                if (ce.extra_cond >= 0) return true;
            }
        }
        return false;
    }

    std::string_view op_name(int op_id) const {
        const GroundOperator& op = operators[static_cast<std::size_t>(op_id)];
        if (op.name_len == 0) return {};
        return std::string_view(op_name_pool.data() + op.name_offset, op.name_len);
    }

    bool eval_cond_node(int node_idx, const WorkingState& s) const {
        if (node_idx < 0) return true;
        const CondNode& n = cond_nodes[static_cast<std::size_t>(node_idx)];
        switch (n.kind) {
            case CondNode::Kind::True:
                return true;
            case CondNode::Kind::False:
                return false;
            case CondNode::Kind::Atom:
                return s.test(n.fact_id);
            case CondNode::Kind::Not:
                return !eval_cond_node(n.children[0], s);
            case CondNode::Kind::And:
                for (int c : n.children) {
                    if (!eval_cond_node(c, s)) return false;
                }
                return true;
            case CondNode::Kind::Or:
                for (int c : n.children) {
                    if (eval_cond_node(c, s)) return true;
                }
                return false;
        }
        return false;
    }

    void evaluate_axioms(WorkingState& ws) const {
        if (!has_axioms()) return;
        ws.clear_range(num_base_facts, num_facts);

        auto axiom_holds = [&](const Axiom& ax) -> bool {
            for (int f : ax.pos_cond) {
                if (!ws.test(f)) return false;
            }
            for (int f : ax.neg_cond) {
                if (ws.test(f)) return false;
            }
            if (ax.extra_cond >= 0 && !eval_cond_node(ax.extra_cond, ws)) {
                return false;
            }
            return true;
        };

        for (std::size_t s = 0; s < strata_axioms.size(); ++s) {
            const auto& axioms = strata_axioms[s];
            if (!stratum_is_recursive[s]) {
                for (const Axiom& ax : axioms) {
                    if (!ws.test(ax.head_fact_id) && axiom_holds(ax)) {
                        ws.set(ax.head_fact_id);
                    }
                }
            } else {
                bool changed = true;
                while (changed) {
                    changed = false;
                    for (const Axiom& ax : axioms) {
                        if (!ws.test(ax.head_fact_id) && axiom_holds(ax)) {
                            ws.set(ax.head_fact_id);
                            changed = true;
                        }
                    }
                }
            }
        }
    }

    bool is_applicable(const GroundOperator& op, const WorkingState& s) const {
        for (int f : op.pos_pre) {
            if (!s.test(f)) return false;
        }
        for (int f : op.neg_pre) {
            if (s.test(f)) return false;
        }
        if (op.extra_cond >= 0 && !eval_cond_node(op.extra_cond, s)) {
            return false;
        }
        return true;
    }

    bool is_goal(const WorkingState& s) const {
        for (int f : goal_pos) {
            if (!s.test(f)) return false;
        }
        for (int f : goal_neg) {
            if (s.test(f)) return false;
        }
        if (goal_extra_cond >= 0 && !eval_cond_node(goal_extra_cond, s)) {
            return false;
        }
        return true;
    }

    void apply(const GroundOperator& op,
               const WorkingState& pre_ws,
               WorkingState& next_ws,
               std::vector<int>& scratch_fired) const {
        // PDDL simultaneous semantics: evaluate all conditions on pre_ws,
        // copy pre_ws -> next_ws, apply all deletes first, then all adds (add-after-delete wins).
        if (op.cond_effects.empty()) {
            next_ws = pre_ws;
            for (int f : op.del_effects) next_ws.clear(f);
            for (int f : op.add_effects) next_ws.set(f);
            return;
        }

        scratch_fired.clear();
        for (std::size_t i = 0; i < op.cond_effects.size(); ++i) {
            const CondEffect& ce = op.cond_effects[i];
            bool ok = true;
            for (int f : ce.pos_cond) {
                if (!pre_ws.test(f)) { ok = false; break; }
            }
            if (!ok) continue;
            for (int f : ce.neg_cond) {
                if (pre_ws.test(f)) { ok = false; break; }
            }
            if (!ok) continue;
            if (ce.extra_cond >= 0 && !eval_cond_node(ce.extra_cond, pre_ws)) {
                continue;
            }
            scratch_fired.push_back(static_cast<int>(i));
        }

        next_ws = pre_ws;
        for (int f : op.del_effects) next_ws.clear(f);
        for (int idx : scratch_fired) {
            for (int f : op.cond_effects[static_cast<std::size_t>(idx)].dels) {
                next_ws.clear(f);
            }
        }
        for (int f : op.add_effects) next_ws.set(f);
        for (int idx : scratch_fired) {
            for (int f : op.cond_effects[static_cast<std::size_t>(idx)].adds) {
                next_ws.set(f);
            }
        }
    }
};

} // namespace autoplan
