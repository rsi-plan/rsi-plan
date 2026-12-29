#include "fdr.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <queue>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

struct StringViewHash {
    using is_transparent = void;
    std::size_t operator()(std::string_view sv) const noexcept {
        std::uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : sv) {
            h ^= c;
            h *= 1099511628211ULL;
        }
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccdULL;
        h ^= h >> 33;
        return static_cast<std::size_t>(h);
    }
};

struct CandKey {
    int pred_id = -1;
    int omit_pos = -1;
    std::vector<int> fixed_args;

    bool operator==(const CandKey& o) const noexcept {
        return pred_id == o.pred_id && omit_pos == o.omit_pos && fixed_args == o.fixed_args;
    }
};

struct CandKeyHash {
    std::size_t operator()(const CandKey& k) const noexcept {
        std::uint64_t h = static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.pred_id));
        h = h * 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.omit_pos));
        for (int a : k.fixed_args) {
            std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(a));
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return static_cast<std::size_t>(h);
    }
};

struct Fixed1Key {
    int pred_id = -1;
    int fixed_pos = -1;
    int fixed_arg = -1;

    bool operator==(const Fixed1Key& o) const noexcept {
        return pred_id == o.pred_id && fixed_pos == o.fixed_pos && fixed_arg == o.fixed_arg;
    }
};

struct Fixed1KeyHash {
    std::size_t operator()(const Fixed1Key& k) const noexcept {
        std::uint64_t h = static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.pred_id));
        h = h * 0x9e3779b97f4a7c15ULL ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.fixed_pos));
        std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.fixed_arg));
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        return static_cast<std::size_t>(h);
    }
};

struct VectorIntHash {
    std::size_t operator()(const std::vector<int>& v) const noexcept {
        std::uint64_t h = static_cast<std::uint64_t>(v.size()) * 0x9e3779b97f4a7c15ULL;
        for (int a : v) {
            std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(a));
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return static_cast<std::size_t>(h);
    }
};

struct VerifiedGroup {
    std::vector<int> facts;
    bool is_closed = false;
    bool from_h2 = false;
    bool has_goal = false;
};

} // namespace

FDREncoder::FDREncoder(const Task& task, ResourceGuard& guard, const H2Result* h2,
                       bool v22_hygiene, bool v24_fdr, bool v25_fdr)
    : task_(&task), num_base_facts_(task.num_base_facts) {
    if (num_base_facts_ <= 0) {
        num_vars_ = 0;
        words_per_state_ = 1;
        default_packed_.assign(1, 0ULL);
        return;
    }

    // 1. Parse base fact names and generate syntactic candidate mutex groups.
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> pred_intern;
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> arg_intern;
    auto intern = [](auto& tbl, std::string_view sv) -> int {
        auto it = tbl.find(sv);
        if (it != tbl.end()) return it->second;
        int id = static_cast<int>(tbl.size());
        tbl.emplace(std::string(sv), id);
        return id;
    };

    std::unordered_map<CandKey, std::vector<int>, CandKeyHash> cand_map;
    std::unordered_map<Fixed1Key, std::vector<int>, Fixed1KeyHash> fixed1_map;
    constexpr int kMaxFixed1Arity = 8;
    constexpr std::size_t kMaxFixed1GroupSize = 4096;
    constexpr std::size_t kMaxFixed1Cands = 32768;
    constexpr std::size_t kMaxFixed1TotalEntries = 600000;
    std::size_t fixed1_total_entries = 0;
    std::vector<std::vector<int>> arg0_cands;
    std::vector<std::vector<int>> arg1_cands;
    std::vector<int> arg_ids;
    CandKey key;

    const bool has_lifted = !task.lifted_invariants.empty();
    // Always synthesize syntactic candidates alongside lifted invariants so a smaller closed
    // lifted group never blocks discovery of a larger multi-predicate syntactic SAS+ variable.
    const bool skip_covered_syntactic = false;
    std::vector<std::vector<int>> pred_to_facts;
    std::vector<std::uint32_t> fact_args_offset;
    std::vector<int> fact_args_data;
    std::vector<int> fact_pred_id;
    std::vector<std::uint8_t> fact_is_nullary(static_cast<std::size_t>(num_base_facts_), 0);
    if (has_lifted) {
        fact_args_offset.resize(static_cast<std::size_t>(num_base_facts_ + 1), 0);
    }
    if (skip_covered_syntactic) {
        fact_pred_id.assign(static_cast<std::size_t>(num_base_facts_), -1);
    }

    for (int f = 0; f < num_base_facts_; ++f) {
        if ((f & 4095) == 0) guard.check_periodic();
        if (has_lifted) {
            fact_args_offset[static_cast<std::size_t>(f)] =
                static_cast<std::uint32_t>(fact_args_data.size());
            fact_args_offset[static_cast<std::size_t>(f + 1)] =
                static_cast<std::uint32_t>(fact_args_data.size());
        }

        const std::string& name = task.fact_names[static_cast<std::size_t>(f)];
        std::string_view sv(name);
        while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '(')) {
            sv.remove_prefix(1);
        }
        while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == ')')) {
            sv.remove_suffix(1);
        }
        if (sv.empty()) continue;

        auto skip_ws = [&](std::size_t& pos) {
            while (pos < sv.size() && (sv[pos] == ' ' || sv[pos] == '\t')) ++pos;
        };
        auto next_tok = [&](std::size_t& pos) -> std::string_view {
            skip_ws(pos);
            std::size_t start = pos;
            while (pos < sv.size() && sv[pos] != ' ' && sv[pos] != '\t') ++pos;
            return sv.substr(start, pos - start);
        };

        std::size_t pos = 0;
        std::string_view pred_tok = next_tok(pos);
        if (pred_tok.empty()) continue;
        int pred_id = intern(pred_intern, pred_tok);

        arg_ids.clear();
        while (pos < sv.size()) {
            std::string_view arg_tok = next_tok(pos);
            if (arg_tok.empty()) break;
            arg_ids.push_back(intern(arg_intern, arg_tok));
        }
        fact_is_nullary[static_cast<std::size_t>(f)] = arg_ids.empty() ? 1U : 0U;

        if (has_lifted) {
            if (static_cast<std::size_t>(pred_id) >= pred_to_facts.size()) {
                pred_to_facts.resize(static_cast<std::size_t>(pred_id) + 1);
            }
            pred_to_facts[static_cast<std::size_t>(pred_id)].push_back(f);
            fact_args_data.insert(fact_args_data.end(), arg_ids.begin(), arg_ids.end());
            fact_args_offset[static_cast<std::size_t>(f + 1)] =
                static_cast<std::uint32_t>(fact_args_data.size());
        }
        if (skip_covered_syntactic) {
            fact_pred_id[static_cast<std::size_t>(f)] = pred_id;
            continue;
        }

        const int arity = static_cast<int>(arg_ids.size());
        if (arity == 0) {
            continue;
        }

        for (int omit = 0; omit < arity; ++omit) {
            key.pred_id = pred_id;
            key.omit_pos = omit;
            key.fixed_args.clear();
            key.fixed_args.reserve(static_cast<std::size_t>(arity - 1));
            for (int i = 0; i < arity; ++i) {
                if (i != omit) key.fixed_args.push_back(arg_ids[static_cast<std::size_t>(i)]);
            }
            cand_map[key].push_back(f);
        }

        // Full-predicate group for arity 2 (arity 1 already has fixed_args = {} via omit = 0).
        if (arity == 2) {
            key.pred_id = pred_id;
            key.omit_pos = -1;
            key.fixed_args.clear();
            cand_map[key].push_back(f);
        }

        // Single-fixed-arg candidates for arity >= 3 (e.g., road_connect(?r, ?a, ?b) fixing ?r).
        if (v24_fdr && arity >= 3 && arity <= kMaxFixed1Arity) {
            for (int k = 0; k < arity; ++k) {
                Fixed1Key f1k{pred_id, k, arg_ids[static_cast<std::size_t>(k)]};
                auto it = fixed1_map.find(f1k);
                if (it == fixed1_map.end()) {
                    if (fixed1_map.size() < kMaxFixed1Cands &&
                        fixed1_total_entries < kMaxFixed1TotalEntries) {
                        fixed1_map.emplace(f1k, std::vector<int>{f});
                        ++fixed1_total_entries;
                    }
                } else {
                    auto& vec = it->second;
                    if (!vec.empty() && vec[0] >= 0) {
                        if (vec.size() >= kMaxFixed1GroupSize ||
                            fixed1_total_entries >= kMaxFixed1TotalEntries) {
                            std::vector<int>{-1}.swap(vec);
                        } else {
                            vec.push_back(f);
                            ++fixed1_total_entries;
                        }
                    }
                }
            }
        }

        // Cross-predicate candidate groups keyed by arg0 (arity >= 1) and arg1 (arity >= 2).
        const std::size_t a0 = static_cast<std::size_t>(arg_ids[0]);
        if (a0 >= arg0_cands.size()) {
            arg0_cands.resize(a0 + 1);
        }
        arg0_cands[a0].push_back(f);

        if (arity >= 2) {
            const std::size_t a1 = static_cast<std::size_t>(arg_ids[1]);
            if (a1 >= arg1_cands.size()) {
                arg1_cands.resize(a1 + 1);
            }
            arg1_cands[a1].push_back(f);
        }
    }

    auto append_lifted_candidates = [&](std::vector<std::vector<int>>& out) {
        if (!has_lifted) return;
        std::unordered_map<std::vector<int>, std::vector<int>, VectorIntHash> lifted_groups;
        std::vector<int> fixed_key;
        std::vector<int> expected_consts;
        for (const LiftedInvariant& inv : task.lifted_invariants) {
            guard.check_periodic();
            if (inv.arity < 0) continue;
            lifted_groups.clear();
            for (const LiftedInvariantPart& part : inv.parts) {
                auto pit = pred_intern.find(part.predicate);
                if (pit == pred_intern.end()) continue;
                const std::size_t pid = static_cast<std::size_t>(pit->second);
                if (pid >= pred_to_facts.size()) continue;
                const std::size_t part_arity = part.args.size();

                bool const_missing = false;
                expected_consts.assign(part_arity, -1);
                for (std::size_t pos = 0; pos < part_arity; ++pos) {
                    if (part.args[pos].kind == LiftedInvariantArg::Kind::Const) {
                        auto ait = arg_intern.find(part.args[pos].const_name);
                        if (ait == arg_intern.end()) {
                            const_missing = true;
                            break;
                        }
                        expected_consts[pos] = ait->second;
                    }
                }
                if (const_missing) continue;

                for (int f : pred_to_facts[pid]) {
                    const std::uint32_t abeg = fact_args_offset[static_cast<std::size_t>(f)];
                    const std::uint32_t aend = fact_args_offset[static_cast<std::size_t>(f + 1)];
                    if (static_cast<std::size_t>(aend - abeg) != part_arity) continue;

                    fixed_key.assign(static_cast<std::size_t>(inv.arity), -1);
                    bool ok = true;
                    for (std::size_t pos = 0; pos < part_arity; ++pos) {
                        const int aid = fact_args_data[abeg + pos];
                        const LiftedInvariantArg& la = part.args[pos];
                        if (la.kind == LiftedInvariantArg::Kind::Counted) {
                            continue;
                        } else if (la.kind == LiftedInvariantArg::Kind::Const) {
                            if (aid != expected_consts[pos]) {
                                ok = false;
                                break;
                            }
                        } else {
                            const int pidx = la.param_idx;
                            if (pidx < 0 || pidx >= inv.arity) {
                                ok = false;
                                break;
                            }
                            if (fixed_key[static_cast<std::size_t>(pidx)] < 0) {
                                fixed_key[static_cast<std::size_t>(pidx)] = aid;
                            } else if (fixed_key[static_cast<std::size_t>(pidx)] != aid) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (ok) {
                        lifted_groups[fixed_key].push_back(f);
                    }
                }
            }
            for (auto& kv : lifted_groups) {
                auto& vec = kv.second;
                if (vec.size() < 2) continue;
                std::sort(vec.begin(), vec.end());
                vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
                if (vec.size() >= 2) {
                    out.push_back(std::move(vec));
                }
            }
        }
    };

    auto flush_syntactic_candidates = [&](std::vector<std::vector<int>>& out) {
        out.reserve(out.size() + cand_map.size() + fixed1_map.size() + arg0_cands.size() + arg1_cands.size());
        for (auto& kv : cand_map) {
            auto& vec = kv.second;
            if (vec.size() < 2) continue;
            std::sort(vec.begin(), vec.end());
            vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            if (vec.size() >= 2) {
                out.push_back(std::move(vec));
            }
        }
        cand_map.clear();
        for (auto& kv : fixed1_map) {
            auto& vec = kv.second;
            if (vec.size() < 2 || vec[0] < 0) continue;
            std::sort(vec.begin(), vec.end());
            vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            if (vec.size() >= 2) {
                out.push_back(std::move(vec));
            }
        }
        fixed1_map.clear();
        for (auto& vec : arg0_cands) {
            if (vec.size() < 2) continue;
            std::sort(vec.begin(), vec.end());
            vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            if (vec.size() >= 2) {
                out.push_back(std::move(vec));
            }
        }
        arg0_cands.clear();
        for (auto& vec : arg1_cands) {
            if (vec.size() < 2) continue;
            std::sort(vec.begin(), vec.end());
            vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            if (vec.size() >= 2) {
                out.push_back(std::move(vec));
            }
        }
        arg1_cands.clear();
    };

    // 2. Build CSR reverse index over [0, num_base_facts_).
    // When v22_hygiene is enabled and conditional effects exist, build a separate
    // CE-indexed CSR (unconditional ops + per-fact CE add/del lists) to avoid
    // scanning unrelated CEs on every touching op.
    const int num_ops = static_cast<int>(task.operators.size());
    std::vector<std::uint32_t> op_ce_off;
    std::size_t total_ces = 0;
    if (v22_hygiene) {
        op_ce_off.resize(static_cast<std::size_t>(num_ops) + 1, 0);
        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            op_ce_off[static_cast<std::size_t>(op_idx)] = static_cast<std::uint32_t>(total_ces);
            total_ces += task.operators[static_cast<std::size_t>(op_idx)].cond_effects.size();
        }
        op_ce_off[static_cast<std::size_t>(num_ops)] = static_cast<std::uint32_t>(total_ces);
    }
    const bool use_ce_index = (v22_hygiene && total_ces > 0);

    std::vector<std::size_t> touch_offsets;
    std::vector<int> touch_ops;

    std::vector<std::size_t> touch_uncond_off;
    std::vector<int> touch_uncond_ops;
    std::vector<int> ce_to_op;
    std::vector<std::size_t> touch_ce_add_off;
    std::vector<int> touch_ce_add_data;
    std::vector<std::size_t> touch_ce_del_off;
    std::vector<int> touch_ce_del_data;

    {
        std::vector<int> fact_op_stamp(static_cast<std::size_t>(num_base_facts_), 0);
        if (use_ce_index) {
            touch_uncond_off.assign(static_cast<std::size_t>(num_base_facts_ + 1), 0);
            touch_ce_add_off.assign(static_cast<std::size_t>(num_base_facts_ + 1), 0);
            touch_ce_del_off.assign(static_cast<std::size_t>(num_base_facts_ + 1), 0);

            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if ((op_idx & 2047) == 0) guard.check_periodic();
                const int stamp = op_idx + 1;
                const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                auto count_uncond = [&](int f) {
                    if (f >= 0 && f < num_base_facts_) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (fact_op_stamp[uf] != stamp) {
                            fact_op_stamp[uf] = stamp;
                            ++touch_uncond_off[uf + 1];
                        }
                    }
                };
                for (int f : op.add_effects) count_uncond(f);
                for (int f : op.del_effects) count_uncond(f);
                for (const CondEffect& ce : op.cond_effects) {
                    for (int f : ce.adds) {
                        if (f >= 0 && f < num_base_facts_) {
                            ++touch_ce_add_off[static_cast<std::size_t>(f) + 1];
                        }
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < num_base_facts_) {
                            ++touch_ce_del_off[static_cast<std::size_t>(f) + 1];
                        }
                    }
                }
            }

            for (int f = 0; f < num_base_facts_; ++f) {
                const std::size_t uf = static_cast<std::size_t>(f);
                touch_uncond_off[uf + 1] += touch_uncond_off[uf];
                touch_ce_add_off[uf + 1] += touch_ce_add_off[uf];
                touch_ce_del_off[uf + 1] += touch_ce_del_off[uf];
            }

            touch_uncond_ops.resize(touch_uncond_off.back(), 0);
            touch_ce_add_data.resize(touch_ce_add_off.back(), 0);
            touch_ce_del_data.resize(touch_ce_del_off.back(), 0);
            ce_to_op.resize(total_ces, 0);

            std::vector<std::size_t> uncond_cur = touch_uncond_off;
            std::vector<std::size_t> ce_add_cur = touch_ce_add_off;
            std::vector<std::size_t> ce_del_cur = touch_ce_del_off;
            std::fill(fact_op_stamp.begin(), fact_op_stamp.end(), 0);

            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if ((op_idx & 2047) == 0) guard.check_periodic();
                const int stamp = op_idx + 1;
                const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                auto fill_uncond = [&](int f) {
                    if (f >= 0 && f < num_base_facts_) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (fact_op_stamp[uf] != stamp) {
                            fact_op_stamp[uf] = stamp;
                            touch_uncond_ops[uncond_cur[uf]++] = op_idx;
                        }
                    }
                };
                for (int f : op.add_effects) fill_uncond(f);
                for (int f : op.del_effects) fill_uncond(f);
                const std::uint32_t base_ce = op_ce_off[static_cast<std::size_t>(op_idx)];
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const int flat_ce = static_cast<int>(base_ce + ci);
                    ce_to_op[static_cast<std::size_t>(flat_ce)] = op_idx;
                    const CondEffect& ce = op.cond_effects[ci];
                    for (int f : ce.adds) {
                        if (f >= 0 && f < num_base_facts_) {
                            touch_ce_add_data[ce_add_cur[static_cast<std::size_t>(f)]++] = flat_ce;
                        }
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < num_base_facts_) {
                            touch_ce_del_data[ce_del_cur[static_cast<std::size_t>(f)]++] = flat_ce;
                        }
                    }
                }
            }
        } else {
            touch_offsets.assign(static_cast<std::size_t>(num_base_facts_ + 1), 0);
            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if ((op_idx & 2047) == 0) guard.check_periodic();
                const int stamp = op_idx + 1;
                const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                auto count_fact = [&](int f) {
                    if (f >= 0 && f < num_base_facts_) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (fact_op_stamp[uf] != stamp) {
                            fact_op_stamp[uf] = stamp;
                            ++touch_offsets[uf + 1];
                        }
                    }
                };
                for (int f : op.add_effects) count_fact(f);
                for (int f : op.del_effects) count_fact(f);
                for (const CondEffect& ce : op.cond_effects) {
                    for (int f : ce.adds) count_fact(f);
                    for (int f : ce.dels) count_fact(f);
                }
            }

            for (int f = 0; f < num_base_facts_; ++f) {
                touch_offsets[static_cast<std::size_t>(f + 1)] +=
                    touch_offsets[static_cast<std::size_t>(f)];
            }
            touch_ops.resize(touch_offsets.back(), 0);
            std::vector<std::size_t> write_pos = touch_offsets;
            std::fill(fact_op_stamp.begin(), fact_op_stamp.end(), 0);

            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if ((op_idx & 2047) == 0) guard.check_periodic();
                const int stamp = op_idx + 1;
                const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                auto fill_fact = [&](int f) {
                    if (f >= 0 && f < num_base_facts_) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (fact_op_stamp[uf] != stamp) {
                            fact_op_stamp[uf] = stamp;
                            touch_ops[write_pos[uf]++] = op_idx;
                        }
                    }
                };
                for (int f : op.add_effects) fill_fact(f);
                for (int f : op.del_effects) fill_fact(f);
                for (const CondEffect& ce : op.cond_effects) {
                    for (int f : ce.adds) fill_fact(f);
                    for (int f : ce.dels) fill_fact(f);
                }
            }
        }
    }

    // Index h2 mutex groups per fact if available (used both for seeding and CE mutual exclusion).
    const bool has_h2 = (h2 != nullptr && h2->computed && !h2->mutex_groups.empty());
    std::vector<std::vector<int>> fact_to_h2_groups;
    std::vector<int> h2_group_stamp;
    std::vector<int> h2_group_first_fact;
    int h2_pair_stamp = 0;
    if (has_h2) {
        fact_to_h2_groups.resize(static_cast<std::size_t>(num_base_facts_));
        for (std::size_t gi = 0; gi < h2->mutex_groups.size(); ++gi) {
            for (int f : h2->mutex_groups[gi]) {
                if (f >= 0 && f < num_base_facts_) {
                    fact_to_h2_groups[static_cast<std::size_t>(f)].push_back(static_cast<int>(gi));
                }
            }
        }
        h2_group_stamp.assign(h2->mutex_groups.size(), 0);
        h2_group_first_fact.assign(h2->mutex_groups.size(), -1);
    }

    // Scratch arrays for verification.
    std::vector<int> in_group_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> op_seen_stamp(static_cast<std::size_t>(num_ops), 0);
    std::vector<int> pre_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> add_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> uncond_add_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> ce_cond_pos_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> pair_pos_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> ce_all_dels_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> ce_all_adds_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    std::vector<int> ce_new_add_stamp(static_cast<std::size_t>(num_base_facts_), 0);
    int group_stamp = 0;
    int op_stamp = 0;
    int ce_stamp = 0;
    int pair_stamp = 0;

    // CE-indexed per-group touch scratch arrays (used only when use_ce_index == true).
    struct CETouchNode {
        int ci = -1;
        int next = -1;
    };
    std::vector<int> touched_ops_list;
    std::vector<int> op_touched_stamp;
    std::vector<int> op_add_ce_head;
    std::vector<int> op_del_ce_head;
    std::vector<int> ce_add_seen_stamp;
    std::vector<int> ce_del_seen_stamp;
    std::vector<CETouchNode> ce_add_nodes;
    std::vector<CETouchNode> ce_del_nodes;
    if (use_ce_index) {
        op_touched_stamp.assign(static_cast<std::size_t>(num_ops), 0);
        op_add_ce_head.assign(static_cast<std::size_t>(num_ops), -1);
        op_del_ce_head.assign(static_cast<std::size_t>(num_ops), -1);
        ce_add_seen_stamp.assign(total_ces, 0);
        ce_del_seen_stamp.assign(total_ces, 0);
    }

    auto collect_group_touches = [&](const std::vector<int>& grp) {
        touched_ops_list.clear();
        ce_add_nodes.clear();
        ce_del_nodes.clear();
        auto ensure_op = [&](int op_idx) {
            const std::size_t uoi = static_cast<std::size_t>(op_idx);
            if (op_touched_stamp[uoi] != group_stamp) {
                op_touched_stamp[uoi] = group_stamp;
                op_add_ce_head[uoi] = -1;
                op_del_ce_head[uoi] = -1;
                touched_ops_list.push_back(op_idx);
            }
        };
        for (int f : grp) {
            const std::size_t uf = static_cast<std::size_t>(f);
            for (std::size_t idx = touch_uncond_off[uf]; idx < touch_uncond_off[uf + 1]; ++idx) {
                ensure_op(touch_uncond_ops[idx]);
            }
            for (std::size_t idx = touch_ce_add_off[uf]; idx < touch_ce_add_off[uf + 1]; ++idx) {
                const int flat_ce = touch_ce_add_data[idx];
                const std::size_t ufce = static_cast<std::size_t>(flat_ce);
                if (ce_add_seen_stamp[ufce] != group_stamp) {
                    ce_add_seen_stamp[ufce] = group_stamp;
                    const int op_idx = ce_to_op[ufce];
                    ensure_op(op_idx);
                    const std::size_t uoi = static_cast<std::size_t>(op_idx);
                    const int ci = flat_ce - static_cast<int>(op_ce_off[uoi]);
                    const int node_idx = static_cast<int>(ce_add_nodes.size());
                    ce_add_nodes.push_back(CETouchNode{ci, op_add_ce_head[uoi]});
                    op_add_ce_head[uoi] = node_idx;
                }
            }
            for (std::size_t idx = touch_ce_del_off[uf]; idx < touch_ce_del_off[uf + 1]; ++idx) {
                const int flat_ce = touch_ce_del_data[idx];
                const std::size_t ufce = static_cast<std::size_t>(flat_ce);
                if (ce_del_seen_stamp[ufce] != group_stamp) {
                    ce_del_seen_stamp[ufce] = group_stamp;
                    const int op_idx = ce_to_op[ufce];
                    ensure_op(op_idx);
                    const std::size_t uoi = static_cast<std::size_t>(op_idx);
                    const int ci = flat_ce - static_cast<int>(op_ce_off[uoi]);
                    const int node_idx = static_cast<int>(ce_del_nodes.size());
                    ce_del_nodes.push_back(CETouchNode{ci, op_del_ce_head[uoi]});
                    op_del_ce_head[uoi] = node_idx;
                }
            }
        }
    };

    std::vector<VerifiedGroup> verified_groups;

    // 3a. Seed verified groups directly from h2->mutex_groups.
    if (h2 != nullptr && h2->computed) {
        for (const auto& raw_g : h2->mutex_groups) {
            guard.check_periodic();
            std::vector<int> g;
            g.reserve(raw_g.size());
            for (int f : raw_g) {
                if (f >= 0 && f < num_base_facts_) g.push_back(f);
            }
            std::sort(g.begin(), g.end());
            g.erase(std::unique(g.begin(), g.end()), g.end());
            if (g.size() < 2) continue;

            int init_count = 0;
            for (int f : g) {
                if (task.initial_state.test(f)) {
                    ++init_count;
                    if (init_count > 1) break;
                }
            }
            if (init_count > 1) continue;

            bool is_closed = (init_count == 1);
            if (is_closed) {
                ++group_stamp;
                for (int f : g) {
                    in_group_stamp[static_cast<std::size_t>(f)] = group_stamp;
                }
                auto check_h2_closed_op = [&](int op_idx) {
                    const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                    bool any_uncond_add_in_G = false;
                    for (int af : op.add_effects) {
                        if (af >= 0 && af < num_base_facts_ &&
                            in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                            any_uncond_add_in_G = true;
                            break;
                        }
                    }
                    if (any_uncond_add_in_G) return;

                    for (int df : op.del_effects) {
                        if (df >= 0 && df < num_base_facts_ &&
                            in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                            is_closed = false;
                            return;
                        }
                    }

                    if (use_ce_index) {
                        const std::size_t uoi = static_cast<std::size_t>(op_idx);
                        const std::size_t base_ce = static_cast<std::size_t>(op_ce_off[uoi]);
                        for (int cur = op_del_ce_head[uoi];
                             cur != -1;
                             cur = ce_del_nodes[static_cast<std::size_t>(cur)].next) {
                            const int ci = ce_del_nodes[static_cast<std::size_t>(cur)].ci;
                            if (ce_add_seen_stamp[base_ce + static_cast<std::size_t>(ci)] != group_stamp) {
                                is_closed = false;
                                return;
                            }
                        }
                    } else {
                        for (const CondEffect& ce : op.cond_effects) {
                            bool ce_dels_G = false;
                            for (int df : ce.dels) {
                                if (df >= 0 && df < num_base_facts_ &&
                                    in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                                    ce_dels_G = true;
                                    break;
                                }
                            }
                            if (!ce_dels_G) continue;
                            bool ce_adds_G = false;
                            for (int af : ce.adds) {
                                if (af >= 0 && af < num_base_facts_ &&
                                    in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                                    ce_adds_G = true;
                                    break;
                                }
                            }
                            if (!ce_adds_G) {
                                is_closed = false;
                                return;
                            }
                        }
                    }
                };

                if (use_ce_index) {
                    collect_group_touches(g);
                    for (int op_idx : touched_ops_list) {
                        check_h2_closed_op(op_idx);
                        if (!is_closed) break;
                    }
                } else {
                    for (int f : g) {
                        const std::size_t begin = touch_offsets[static_cast<std::size_t>(f)];
                        const std::size_t end = touch_offsets[static_cast<std::size_t>(f + 1)];
                        for (std::size_t idx = begin; idx < end; ++idx) {
                            const int op_idx = touch_ops[idx];
                            if (op_seen_stamp[static_cast<std::size_t>(op_idx)] == group_stamp) continue;
                            op_seen_stamp[static_cast<std::size_t>(op_idx)] = group_stamp;
                            check_h2_closed_op(op_idx);
                            if (!is_closed) break;
                        }
                        if (!is_closed) break;
                    }
                }
            }

            verified_groups.push_back(VerifiedGroup{std::move(g), is_closed, true});
        }
    }

    // 3b. Syntactic verification with CE-aware soundness rules (i)-(iv) + v24 complement-flag locks.
    std::vector<int> ce_adding_indices;
    std::vector<int> combined_pos_facts;

    // Complement-flag lock & full-delete scratch arrays (used only when v24_fdr is true).
    std::vector<int> op_can_del_L_stamp;
    std::vector<int> op_uncond_del_L_stamp;
    std::vector<int> lock_op_seen_stamp;
    std::vector<int> lock_del_wipe_stamp;
    std::vector<int> lock_pos_stamp;
    std::vector<int> lock_add_stamp;
    std::vector<int> L_del_ops;
    std::vector<std::pair<int, int>> L_del_ces;
    std::vector<int> cand_locks;
    std::vector<int> active_ce_indices;
    int lock_stamp = 0;
    int lock_wipe_stamp = 0;
    int lock_pos_chk_stamp = 0;
    int lock_add_chk_stamp = 0;
    if (v24_fdr) {
        op_can_del_L_stamp.assign(static_cast<std::size_t>(num_ops), 0);
        op_uncond_del_L_stamp.assign(static_cast<std::size_t>(num_ops), 0);
        lock_op_seen_stamp.assign(static_cast<std::size_t>(num_ops), 0);
        lock_del_wipe_stamp.assign(static_cast<std::size_t>(num_base_facts_), 0);
        lock_pos_stamp.assign(static_cast<std::size_t>(num_base_facts_), 0);
        lock_add_stamp.assign(static_cast<std::size_t>(num_base_facts_), 0);
    }

    auto verify_candidate = [&](const std::vector<int>& cand, bool& out_is_closed) -> bool {
        guard.check_periodic();

        int init_count = 0;
        for (int f : cand) {
            if (task.initial_state.test(f)) {
                ++init_count;
                if (init_count > 1) break;
            }
        }
        if (init_count > 1) return false;

        ++group_stamp;
        for (int f : cand) {
            in_group_stamp[static_cast<std::size_t>(f)] = group_stamp;
        }

        bool valid = true;
        bool is_closed = (init_count == 1);
        int fail_op = -1;
        int fail_ce = -1;
        int fail_ce1 = -1;
        int fail_ce2 = -1;
        bool lock_impossible = false;

        auto has_full_del_other_G = [&](const GroundOperator& op, const CondEffect* ce_ptr,
                                        int keep_g) -> bool {
            const std::size_t del_ub = op.del_effects.size() + op.neg_pre.size() +
                                       (ce_ptr ? (ce_ptr->dels.size() + ce_ptr->neg_cond.size()) : 0ULL);
            if (del_ub + 1ULL < cand.size()) return false;
            ++lock_wipe_stamp;
            auto mark_w = [&](int f) {
                if (f >= 0 && f < num_base_facts_) {
                    lock_del_wipe_stamp[static_cast<std::size_t>(f)] = lock_wipe_stamp;
                }
            };
            for (int f : op.del_effects) mark_w(f);
            for (int f : op.neg_pre) mark_w(f);
            if (ce_ptr) {
                for (int f : ce_ptr->dels) mark_w(f);
                for (int f : ce_ptr->neg_cond) mark_w(f);
            }
            for (int g : cand) {
                if (g == keep_g) continue;
                if (lock_del_wipe_stamp[static_cast<std::size_t>(g)] != lock_wipe_stamp) {
                    return false;
                }
            }
            return true;
        };

        auto check_op = [&](int op_idx) {
            const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];

            ce_adding_indices.clear();
            if (use_ce_index) {
                for (int cur = op_add_ce_head[static_cast<std::size_t>(op_idx)];
                     cur != -1;
                     cur = ce_add_nodes[static_cast<std::size_t>(cur)].next) {
                    ce_adding_indices.push_back(ce_add_nodes[static_cast<std::size_t>(cur)].ci);
                }
            } else {
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const CondEffect& ce = op.cond_effects[ci];
                    for (int af : ce.adds) {
                        if (af >= 0 && af < num_base_facts_ &&
                            in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                            ce_adding_indices.push_back(static_cast<int>(ci));
                            break;
                        }
                    }
                }
            }

            ++op_stamp;
            for (int pf : op.pos_pre) {
                if (pf >= 0 && pf < num_base_facts_) {
                    pre_stamp[static_cast<std::size_t>(pf)] = op_stamp;
                }
            }

            bool any_uncond_add_in_G = false;
            int distinct_uncond_G_adds = 0;
            int first_uncond_G_add = -1;
            for (int af : op.add_effects) {
                if (af >= 0 && af < num_base_facts_) {
                    const std::size_t uaf = static_cast<std::size_t>(af);
                    const bool first_seen = (add_stamp[uaf] != op_stamp);
                    add_stamp[uaf] = op_stamp;
                    if (in_group_stamp[uaf] == group_stamp) {
                        any_uncond_add_in_G = true;
                        if (first_seen) {
                            ++distinct_uncond_G_adds;
                            if (first_uncond_G_add < 0) first_uncond_G_add = af;
                        }
                    }
                }
            }

            bool has_uncond_del_in_G = false;
            for (int df : op.del_effects) {
                if (df >= 0 && df < num_base_facts_ &&
                    in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                    has_uncond_del_in_G = true;
                    break;
                }
            }

            if (ce_adding_indices.empty()) {
                int uncond_adds_count = 0;
                for (int af : op.add_effects) {
                    if (af >= 0 && af < num_base_facts_ &&
                        in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                        const std::size_t uaf = static_cast<std::size_t>(af);
                        if (pre_stamp[uaf] != op_stamp && uncond_add_stamp[uaf] != op_stamp) {
                            uncond_add_stamp[uaf] = op_stamp;
                            ++uncond_adds_count;
                            if (uncond_adds_count > 1) {
                                valid = false;
                                lock_impossible = true;
                                return;
                            }
                        }
                    }
                }

                bool has_guaranteed_consumed_del = false;
                if (uncond_adds_count == 1) {
                    for (int df : op.del_effects) {
                        if (df >= 0 && df < num_base_facts_ &&
                            in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                            const std::size_t udf = static_cast<std::size_t>(df);
                            if (pre_stamp[udf] == op_stamp && add_stamp[udf] != op_stamp) {
                                has_guaranteed_consumed_del = true;
                                break;
                            }
                        }
                    }
                    if (!has_guaranteed_consumed_del && v24_fdr && distinct_uncond_G_adds == 1 &&
                        has_full_del_other_G(op, nullptr, first_uncond_G_add)) {
                        has_guaranteed_consumed_del = true;
                    }
                    if (!has_guaranteed_consumed_del) {
                        valid = false;
                        fail_op = op_idx;
                        fail_ce = -1;
                        return;
                    }
                }

                if (is_closed && !any_uncond_add_in_G) {
                    if (has_uncond_del_in_G) {
                        is_closed = false;
                    } else if (use_ce_index) {
                        if (op_del_ce_head[static_cast<std::size_t>(op_idx)] != -1) {
                            is_closed = false;
                        }
                    } else {
                        for (const CondEffect& ce : op.cond_effects) {
                            for (int df : ce.dels) {
                                if (df >= 0 && df < num_base_facts_ &&
                                    in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                                    is_closed = false;
                                    break;
                                }
                            }
                            if (!is_closed) break;
                        }
                    }
                }
            } else {
                // CE-aware syntactic verification: rules (i)-(iv).
                // (i) op.add_effects intersect G == empty
                if (any_uncond_add_in_G) {
                    valid = false;
                    lock_impossible = true;
                    return;
                }

                // (iv) force is_closed = false if op.del_effects or any ce.dels touches G
                // without a guaranteed compensating add in G.
                if (is_closed) {
                    if (has_uncond_del_in_G) {
                        is_closed = false;
                    } else if (use_ce_index) {
                        const std::size_t uoi = static_cast<std::size_t>(op_idx);
                        const std::size_t base_ce = static_cast<std::size_t>(op_ce_off[uoi]);
                        for (int cur = op_del_ce_head[uoi];
                             cur != -1;
                             cur = ce_del_nodes[static_cast<std::size_t>(cur)].next) {
                            const int ci = ce_del_nodes[static_cast<std::size_t>(cur)].ci;
                            if (ce_add_seen_stamp[base_ce + static_cast<std::size_t>(ci)] != group_stamp) {
                                is_closed = false;
                                break;
                            }
                        }
                    } else {
                        for (const CondEffect& ce : op.cond_effects) {
                            bool ce_dels_G = false;
                            for (int df : ce.dels) {
                                if (df >= 0 && df < num_base_facts_ &&
                                    in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                                    ce_dels_G = true;
                                    break;
                                }
                            }
                            if (!ce_dels_G) continue;
                            bool ce_adds_G = false;
                            for (int af : ce.adds) {
                                if (af >= 0 && af < num_base_facts_ &&
                                    in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                                    ce_adds_G = true;
                                    break;
                                }
                            }
                            if (!ce_adds_G) {
                                is_closed = false;
                                break;
                            }
                        }
                    }
                }

                // (ii) Each ce with ce.adds intersect G != empty adds at most 1 new fact in G
                // and deletes a guaranteed df in (op.pos_pre U ce.pos_cond) intersect G
                // not in (op.add_effects U ce.adds).
                for (int ci : ce_adding_indices) {
                    const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                    ++ce_stamp;

                    for (int pf : ce.pos_cond) {
                        if (pf >= 0 && pf < num_base_facts_) {
                            ce_cond_pos_stamp[static_cast<std::size_t>(pf)] = ce_stamp;
                        }
                    }
                    for (int df : op.del_effects) {
                        if (df >= 0 && df < num_base_facts_) {
                            ce_all_dels_stamp[static_cast<std::size_t>(df)] = ce_stamp;
                        }
                    }
                    for (int df : ce.dels) {
                        if (df >= 0 && df < num_base_facts_) {
                            ce_all_dels_stamp[static_cast<std::size_t>(df)] = ce_stamp;
                        }
                    }
                    int distinct_ce_G_adds = 0;
                    int first_ce_G_add = -1;
                    for (int af : ce.adds) {
                        if (af >= 0 && af < num_base_facts_) {
                            const std::size_t uaf = static_cast<std::size_t>(af);
                            const bool first_seen = (ce_all_adds_stamp[uaf] != ce_stamp);
                            ce_all_adds_stamp[uaf] = ce_stamp;
                            if (first_seen && in_group_stamp[uaf] == group_stamp) {
                                ++distinct_ce_G_adds;
                                if (first_ce_G_add < 0) first_ce_G_add = af;
                            }
                        }
                    }

                    int new_ce_adds_count = 0;
                    for (int af : ce.adds) {
                        if (af >= 0 && af < num_base_facts_ &&
                            in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                            const std::size_t uaf = static_cast<std::size_t>(af);
                            const bool already_guaranteed =
                                (pre_stamp[uaf] == op_stamp || ce_cond_pos_stamp[uaf] == ce_stamp) &&
                                (ce_all_dels_stamp[uaf] != ce_stamp);
                            if (!already_guaranteed && ce_new_add_stamp[uaf] != ce_stamp) {
                                ce_new_add_stamp[uaf] = ce_stamp;
                                ++new_ce_adds_count;
                                if (new_ce_adds_count > 1) {
                                    valid = false;
                                    lock_impossible = true;
                                    return;
                                }
                            }
                        }
                    }

                    auto check_guaranteed_del = [&](int df) -> bool {
                        if (df < 0 || df >= num_base_facts_) return false;
                        const std::size_t udf = static_cast<std::size_t>(df);
                        if (in_group_stamp[udf] != group_stamp) return false;
                        const bool in_pre = (pre_stamp[udf] == op_stamp || ce_cond_pos_stamp[udf] == ce_stamp);
                        const bool in_adds = (add_stamp[udf] == op_stamp || ce_all_adds_stamp[udf] == ce_stamp);
                        return in_pre && !in_adds;
                    };

                    bool has_guaranteed_del = false;
                    for (int df : op.del_effects) {
                        if (check_guaranteed_del(df)) {
                            has_guaranteed_del = true;
                            break;
                        }
                    }
                    if (!has_guaranteed_del) {
                        for (int df : ce.dels) {
                            if (check_guaranteed_del(df)) {
                                has_guaranteed_del = true;
                                break;
                            }
                        }
                    }
                    if (!has_guaranteed_del && v24_fdr && distinct_ce_G_adds == 1 &&
                        has_full_del_other_G(op, &ce, first_ce_G_add)) {
                        has_guaranteed_del = true;
                    }
                    if (!has_guaranteed_del) {
                        valid = false;
                        fail_op = op_idx;
                        fail_ce = ci;
                        return;
                    }
                }

                // (iii) Every pair ce1 != ce2 both adding in G must be mutually exclusive.
                for (std::size_t ai = 0; ai < ce_adding_indices.size(); ++ai) {
                    const CondEffect& ce1 =
                        op.cond_effects[static_cast<std::size_t>(ce_adding_indices[ai])];
                    for (std::size_t aj = ai + 1; aj < ce_adding_indices.size(); ++aj) {
                        const CondEffect& ce2 =
                            op.cond_effects[static_cast<std::size_t>(ce_adding_indices[aj])];

                        ++pair_stamp;
                        combined_pos_facts.clear();
                        int distinct_G_pos = 0;
                        int first_G_fact = -1;

                        auto add_pos_fact = [&](int pf) {
                            if (pf < 0 || pf >= num_base_facts_) return;
                            const std::size_t upf = static_cast<std::size_t>(pf);
                            if (pair_pos_stamp[upf] == pair_stamp) return;
                            pair_pos_stamp[upf] = pair_stamp;
                            combined_pos_facts.push_back(pf);
                            if (in_group_stamp[upf] == group_stamp) {
                                if (first_G_fact < 0) {
                                    first_G_fact = pf;
                                    distinct_G_pos = 1;
                                } else if (pf != first_G_fact) {
                                    distinct_G_pos = 2;
                                }
                            }
                        };

                        for (int pf : op.pos_pre) add_pos_fact(pf);
                        for (int pf : ce1.pos_cond) add_pos_fact(pf);
                        for (int pf : ce2.pos_cond) add_pos_fact(pf);

                        if (distinct_G_pos >= 2) {
                            continue; // Distinct facts in G in pos_pre U pos_cond
                        }

                        bool complementary = false;
                        auto check_neg_fact = [&](int nf) {
                            if (nf >= 0 && nf < num_base_facts_ &&
                                pair_pos_stamp[static_cast<std::size_t>(nf)] == pair_stamp) {
                                complementary = true;
                            }
                        };
                        for (int nf : op.neg_pre) {
                            check_neg_fact(nf);
                            if (complementary) break;
                        }
                        if (!complementary) {
                            for (int nf : ce1.neg_cond) {
                                check_neg_fact(nf);
                                if (complementary) break;
                            }
                        }
                        if (!complementary) {
                            for (int nf : ce2.neg_cond) {
                                check_neg_fact(nf);
                                if (complementary) break;
                            }
                        }
                        if (complementary) continue;

                        bool h2_mutex_pair = false;
                        if (has_h2) {
                            ++h2_pair_stamp;
                            for (int pf : combined_pos_facts) {
                                for (int gi : fact_to_h2_groups[static_cast<std::size_t>(pf)]) {
                                    if (h2_group_stamp[static_cast<std::size_t>(gi)] == h2_pair_stamp &&
                                        h2_group_first_fact[static_cast<std::size_t>(gi)] != pf) {
                                        h2_mutex_pair = true;
                                        break;
                                    }
                                    if (h2_group_stamp[static_cast<std::size_t>(gi)] != h2_pair_stamp) {
                                        h2_group_stamp[static_cast<std::size_t>(gi)] = h2_pair_stamp;
                                        h2_group_first_fact[static_cast<std::size_t>(gi)] = pf;
                                    }
                                }
                                if (h2_mutex_pair) break;
                            }
                        }
                        if (!h2_mutex_pair) {
                            valid = false;
                            fail_op = op_idx;
                            fail_ce = -2;
                            fail_ce1 = ce_adding_indices[ai];
                            fail_ce2 = ce_adding_indices[aj];
                            return;
                        }
                    }
                }
            }
        };

        if (use_ce_index) {
            collect_group_touches(cand);
            for (int op_idx : touched_ops_list) {
                check_op(op_idx);
                if (!valid) break;
            }
        } else {
            for (int f : cand) {
                const std::size_t begin = touch_offsets[static_cast<std::size_t>(f)];
                const std::size_t end = touch_offsets[static_cast<std::size_t>(f + 1)];
                for (std::size_t idx = begin; idx < end; ++idx) {
                    const int op_idx = touch_ops[idx];
                    if (op_seen_stamp[static_cast<std::size_t>(op_idx)] == group_stamp) continue;
                    op_seen_stamp[static_cast<std::size_t>(op_idx)] = group_stamp;
                    check_op(op_idx);
                    if (!valid) break;
                }
                if (!valid) break;
            }
        }

        if (valid) {
            out_is_closed = is_closed;
            return true;
        }
        if (!v24_fdr || lock_impossible || fail_op < 0) {
            return false;
        }
        if (v25_fdr) {
            // Restrict complement-flag lock merging to predicates with arity >= 1 so
            // nullary state-machine mode flags are never merged by complement-flag locks.
            for (int f : cand) {
                if (f >= 0 && f < num_base_facts_ &&
                    fact_is_nullary[static_cast<std::size_t>(f)] != 0U) {
                    return false;
                }
            }
        }

        // Complement-flag lock verification fallback:
        // Prove joint inductive invariant I(s) := (|s ∩ G| <= 1) ∧ ((s ∩ G != ∅) => L ∈ s).
        // Candidate lock L must appear in neg_pre ∩ add_effects (or CE equivalent) of fail_op.
        cand_locks.clear();
        {
            const GroundOperator& fop = task.operators[static_cast<std::size_t>(fail_op)];
            auto try_add_lock = [&](int lf) {
                if (lf < 0 || lf >= num_base_facts_) return;
                if (in_group_stamp[static_cast<std::size_t>(lf)] == group_stamp) return;
                if (init_count == 1 && !task.initial_state.test(lf)) return;
                for (int ex : cand_locks) {
                    if (ex == lf) return;
                }
                if (cand_locks.size() < 16ULL) {
                    cand_locks.push_back(lf);
                }
            };
            if (fail_ce == -1) {
                if (!fop.neg_pre.empty() && !fop.add_effects.empty()) {
                    ++lock_add_chk_stamp;
                    for (int af : fop.add_effects) {
                        if (af >= 0 && af < num_base_facts_) {
                            lock_add_stamp[static_cast<std::size_t>(af)] = lock_add_chk_stamp;
                        }
                    }
                    for (int nf : fop.neg_pre) {
                        if (nf >= 0 && nf < num_base_facts_ &&
                            lock_add_stamp[static_cast<std::size_t>(nf)] == lock_add_chk_stamp) {
                            try_add_lock(nf);
                        }
                    }
                }
            } else if (fail_ce >= 0) {
                const CondEffect& fce = fop.cond_effects[static_cast<std::size_t>(fail_ce)];
                ++lock_add_chk_stamp;
                for (int af : fop.add_effects) {
                    if (af >= 0 && af < num_base_facts_) {
                        lock_add_stamp[static_cast<std::size_t>(af)] = lock_add_chk_stamp;
                    }
                }
                for (int af : fce.adds) {
                    if (af >= 0 && af < num_base_facts_) {
                        lock_add_stamp[static_cast<std::size_t>(af)] = lock_add_chk_stamp;
                    }
                }
                for (int nf : fop.neg_pre) {
                    if (nf >= 0 && nf < num_base_facts_ &&
                        lock_add_stamp[static_cast<std::size_t>(nf)] == lock_add_chk_stamp) {
                        try_add_lock(nf);
                    }
                }
                for (int nf : fce.neg_cond) {
                    if (nf >= 0 && nf < num_base_facts_ &&
                        lock_add_stamp[static_cast<std::size_t>(nf)] == lock_add_chk_stamp) {
                        try_add_lock(nf);
                    }
                }
            } else if (fail_ce == -2 && fail_ce1 >= 0 && fail_ce2 >= 0) {
                const CondEffect& ce1 = fop.cond_effects[static_cast<std::size_t>(fail_ce1)];
                const CondEffect& ce2 = fop.cond_effects[static_cast<std::size_t>(fail_ce2)];
                for (int nf : fop.neg_pre) try_add_lock(nf);
                for (int nf : ce1.neg_cond) try_add_lock(nf);
                for (int nf : ce2.neg_cond) try_add_lock(nf);
            }
        }
        if (cand_locks.empty()) return false;

        auto vec_contains = [](const std::vector<int>& v, int x) noexcept -> bool {
            for (int e : v) {
                if (e == x) return true;
            }
            return false;
        };

        auto ces_mutex_under_lock = [&](const GroundOperator& op,
                                        const CondEffect& ce1,
                                        const CondEffect& ce2,
                                        int L) -> bool {
            ++pair_stamp;
            combined_pos_facts.clear();
            int distinct_G_pos = 0;
            int first_G_fact = -1;
            auto add_pf = [&](int pf) {
                if (pf < 0 || pf >= num_base_facts_) return;
                const std::size_t upf = static_cast<std::size_t>(pf);
                if (pair_pos_stamp[upf] == pair_stamp) return;
                pair_pos_stamp[upf] = pair_stamp;
                combined_pos_facts.push_back(pf);
                if (in_group_stamp[upf] == group_stamp) {
                    if (first_G_fact < 0) {
                        first_G_fact = pf;
                        distinct_G_pos = 1;
                    } else if (pf != first_G_fact) {
                        distinct_G_pos = 2;
                    }
                }
            };
            for (int pf : op.pos_pre) add_pf(pf);
            for (int pf : ce1.pos_cond) add_pf(pf);
            for (int pf : ce2.pos_cond) add_pf(pf);
            if (distinct_G_pos >= 2) return true;

            auto neg_hits = [&](int nf) -> bool {
                if (nf < 0 || nf >= num_base_facts_) return false;
                if (pair_pos_stamp[static_cast<std::size_t>(nf)] == pair_stamp) return true;
                if (nf == L && distinct_G_pos >= 1) return true;
                return false;
            };
            for (int nf : op.neg_pre) {
                if (neg_hits(nf)) return true;
            }
            for (int nf : ce1.neg_cond) {
                if (neg_hits(nf)) return true;
            }
            for (int nf : ce2.neg_cond) {
                if (neg_hits(nf)) return true;
            }
            if (has_h2) {
                ++h2_pair_stamp;
                for (int pf : combined_pos_facts) {
                    for (int gi : fact_to_h2_groups[static_cast<std::size_t>(pf)]) {
                        if (h2_group_stamp[static_cast<std::size_t>(gi)] == h2_pair_stamp &&
                            h2_group_first_fact[static_cast<std::size_t>(gi)] != pf) {
                            return true;
                        }
                        if (h2_group_stamp[static_cast<std::size_t>(gi)] != h2_pair_stamp) {
                            h2_group_stamp[static_cast<std::size_t>(gi)] = h2_pair_stamp;
                            h2_group_first_fact[static_cast<std::size_t>(gi)] = pf;
                        }
                    }
                }
            }
            return false;
        };

        auto verify_lock = [&](int L) -> bool {
            guard.check_periodic();
            ++lock_stamp;
            L_del_ops.clear();
            L_del_ces.clear();
            const std::size_t uL = static_cast<std::size_t>(L);

            // Collect all ops / CEs in the entire task that can net-delete L.
            if (use_ce_index) {
                for (std::size_t idx = touch_uncond_off[uL]; idx < touch_uncond_off[uL + 1]; ++idx) {
                    const int op_idx = touch_uncond_ops[idx];
                    const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                    if (vec_contains(op.del_effects, L) && !vec_contains(op.add_effects, L)) {
                        const std::size_t uoi = static_cast<std::size_t>(op_idx);
                        op_can_del_L_stamp[uoi] = lock_stamp;
                        op_uncond_del_L_stamp[uoi] = lock_stamp;
                        L_del_ops.push_back(op_idx);
                    }
                }
                for (std::size_t idx = touch_ce_del_off[uL]; idx < touch_ce_del_off[uL + 1]; ++idx) {
                    const int flat_ce = touch_ce_del_data[idx];
                    const int op_idx = ce_to_op[static_cast<std::size_t>(flat_ce)];
                    const std::size_t uoi = static_cast<std::size_t>(op_idx);
                    const GroundOperator& op = task.operators[uoi];
                    if (vec_contains(op.add_effects, L)) continue;
                    const int ci = flat_ce - static_cast<int>(op_ce_off[uoi]);
                    const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                    if (vec_contains(ce.adds, L)) continue;
                    if (op_can_del_L_stamp[uoi] != lock_stamp) {
                        op_can_del_L_stamp[uoi] = lock_stamp;
                        L_del_ops.push_back(op_idx);
                    }
                    L_del_ces.emplace_back(op_idx, ci);
                }
            } else {
                for (std::size_t idx = touch_offsets[uL]; idx < touch_offsets[uL + 1]; ++idx) {
                    const int op_idx = touch_ops[idx];
                    const std::size_t uoi = static_cast<std::size_t>(op_idx);
                    const GroundOperator& op = task.operators[uoi];
                    if (vec_contains(op.add_effects, L)) continue;
                    if (vec_contains(op.del_effects, L)) {
                        op_can_del_L_stamp[uoi] = lock_stamp;
                        op_uncond_del_L_stamp[uoi] = lock_stamp;
                        L_del_ops.push_back(op_idx);
                    } else {
                        for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                            const CondEffect& ce = op.cond_effects[ci];
                            if (vec_contains(ce.dels, L) && !vec_contains(ce.adds, L)) {
                                if (op_can_del_L_stamp[uoi] != lock_stamp) {
                                    op_can_del_L_stamp[uoi] = lock_stamp;
                                    L_del_ops.push_back(op_idx);
                                }
                                L_del_ces.emplace_back(op_idx, static_cast<int>(ci));
                            }
                        }
                    }
                }
            }

            // Check 2a: Every op unconditionally deleting L guarantees s' ∩ G = ∅ (unless a firing CE re-adds L).
            for (int op_idx : L_del_ops) {
                const std::size_t uoi = static_cast<std::size_t>(op_idx);
                if (op_uncond_del_L_stamp[uoi] != lock_stamp) continue;
                const GroundOperator& op = task.operators[uoi];

                ++lock_pos_chk_stamp;
                int distinct_G_pos = 0;
                int first_G_pos = -1;
                for (int pf : op.pos_pre) {
                    if (pf < 0 || pf >= num_base_facts_) continue;
                    const std::size_t upf = static_cast<std::size_t>(pf);
                    lock_pos_stamp[upf] = lock_pos_chk_stamp;
                    if (in_group_stamp[upf] == group_stamp) {
                        if (first_G_pos < 0) {
                            first_G_pos = pf;
                            distinct_G_pos = 1;
                        } else if (pf != first_G_pos) {
                            distinct_G_pos = 2;
                        }
                    }
                }
                if (distinct_G_pos >= 2) continue; // Dead under I(s)

                bool neg_L = false;
                bool dead_op = false;
                for (int nf : op.neg_pre) {
                    if (nf < 0 || nf >= num_base_facts_) continue;
                    if (lock_pos_stamp[static_cast<std::size_t>(nf)] == lock_pos_chk_stamp) {
                        dead_op = true;
                        break;
                    }
                    if (nf == L) {
                        neg_L = true;
                        if (distinct_G_pos >= 1) {
                            dead_op = true;
                            break;
                        }
                    }
                }
                if (dead_op) continue;

                // Must not unconditionally add any fact in G.
                for (int af : op.add_effects) {
                    if (af >= 0 && af < num_base_facts_ &&
                        in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                        return false;
                    }
                }
                // Any CE adding to G must also add L (otherwise L is deleted while G becomes non-empty).
                if (use_ce_index) {
                    if (op_touched_stamp[uoi] == group_stamp) {
                        for (int cur = op_add_ce_head[uoi];
                             cur != -1;
                             cur = ce_add_nodes[static_cast<std::size_t>(cur)].next) {
                            const int ci = ce_add_nodes[static_cast<std::size_t>(cur)].ci;
                            if (!vec_contains(op.cond_effects[static_cast<std::size_t>(ci)].adds, L)) {
                                return false;
                            }
                        }
                    }
                } else {
                    for (const CondEffect& ce : op.cond_effects) {
                        bool adds_G = false;
                        for (int af : ce.adds) {
                            if (af >= 0 && af < num_base_facts_ &&
                                in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                                adds_G = true;
                                break;
                            }
                        }
                        if (adds_G && !vec_contains(ce.adds, L)) return false;
                    }
                }

                // Guarantee (s ∩ G) \ Del = ∅:
                if (neg_L) continue; // L ∉ s => s ∩ G = ∅ by I(s)
                bool consumed_G_pre = false;
                if (distinct_G_pos == 1) {
                    for (int df : op.del_effects) {
                        if (df == first_G_pos) {
                            consumed_G_pre = true;
                            break;
                        }
                    }
                }
                if (consumed_G_pre) continue;

                // Full wipe of G (via uncond del / neg_pre / guaranteed firing CEs):
                if (op.del_effects.size() + op.neg_pre.size() + op.cond_effects.size() < cand.size()) {
                    return false;
                }
                ++lock_wipe_stamp;
                for (int df : op.del_effects) {
                    if (df >= 0 && df < num_base_facts_) {
                        lock_del_wipe_stamp[static_cast<std::size_t>(df)] = lock_wipe_stamp;
                    }
                }
                for (int nf : op.neg_pre) {
                    if (nf >= 0 && nf < num_base_facts_) {
                        lock_del_wipe_stamp[static_cast<std::size_t>(nf)] = lock_wipe_stamp;
                    }
                }
                auto mark_guaranteed_del_ce = [&](const CondEffect& ce) {
                    if (ce.extra_cond >= 0) return;
                    for (int df : ce.dels) {
                        if (df < 0 || df >= num_base_facts_) continue;
                        const std::size_t udf = static_cast<std::size_t>(df);
                        if (in_group_stamp[udf] != group_stamp ||
                            lock_del_wipe_stamp[udf] == lock_wipe_stamp) {
                            continue;
                        }
                        if (vec_contains(ce.adds, df)) continue;
                        bool cond_ok = true;
                        for (int pf : ce.pos_cond) {
                            if (pf != df && pf != L &&
                                (pf < 0 || pf >= num_base_facts_ ||
                                 lock_pos_stamp[static_cast<std::size_t>(pf)] != lock_pos_chk_stamp)) {
                                cond_ok = false;
                                break;
                            }
                        }
                        if (!cond_ok) continue;
                        for (int nf : ce.neg_cond) {
                            if (nf < 0 || nf >= num_base_facts_) {
                                cond_ok = false;
                                break;
                            }
                            const bool other_G = (in_group_stamp[static_cast<std::size_t>(nf)] == group_stamp &&
                                                  nf != df);
                            if (!other_G && !vec_contains(op.neg_pre, nf)) {
                                cond_ok = false;
                                break;
                            }
                        }
                        if (cond_ok) {
                            lock_del_wipe_stamp[udf] = lock_wipe_stamp;
                        }
                    }
                };
                if (use_ce_index) {
                    if (op_touched_stamp[uoi] == group_stamp) {
                        for (int cur = op_del_ce_head[uoi];
                             cur != -1;
                             cur = ce_del_nodes[static_cast<std::size_t>(cur)].next) {
                            const int ci = ce_del_nodes[static_cast<std::size_t>(cur)].ci;
                            mark_guaranteed_del_ce(op.cond_effects[static_cast<std::size_t>(ci)]);
                        }
                    }
                } else {
                    for (const CondEffect& ce : op.cond_effects) {
                        mark_guaranteed_del_ce(ce);
                    }
                }
                for (int g : cand) {
                    if (lock_del_wipe_stamp[static_cast<std::size_t>(g)] != lock_wipe_stamp) {
                        return false;
                    }
                }
            }

            // Check 2b: Every CE deleting L (when op does not unconditionally delete/add L).
            for (const auto& [op_idx, ci] : L_del_ces) {
                const std::size_t uoi = static_cast<std::size_t>(op_idx);
                if (op_uncond_del_L_stamp[uoi] == lock_stamp) continue;
                const GroundOperator& op = task.operators[uoi];
                const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];

                ++lock_pos_chk_stamp;
                int distinct_G_pos = 0;
                int first_G_pos = -1;
                auto mark_pos = [&](int pf) {
                    if (pf < 0 || pf >= num_base_facts_) return;
                    const std::size_t upf = static_cast<std::size_t>(pf);
                    lock_pos_stamp[upf] = lock_pos_chk_stamp;
                    if (in_group_stamp[upf] == group_stamp) {
                        if (first_G_pos < 0) {
                            first_G_pos = pf;
                            distinct_G_pos = 1;
                        } else if (pf != first_G_pos) {
                            distinct_G_pos = 2;
                        }
                    }
                };
                for (int pf : op.pos_pre) mark_pos(pf);
                for (int pf : ce.pos_cond) mark_pos(pf);
                if (distinct_G_pos >= 2) continue;

                bool neg_L = false;
                bool dead_ce = false;
                auto check_neg = [&](int nf) {
                    if (nf < 0 || nf >= num_base_facts_) return;
                    if (lock_pos_stamp[static_cast<std::size_t>(nf)] == lock_pos_chk_stamp) {
                        dead_ce = true;
                        return;
                    }
                    if (nf == L) {
                        neg_L = true;
                        if (distinct_G_pos >= 1) dead_ce = true;
                    }
                };
                for (int nf : op.neg_pre) {
                    check_neg(nf);
                    if (dead_ce) break;
                }
                if (!dead_ce) {
                    for (int nf : ce.neg_cond) {
                        check_neg(nf);
                        if (dead_ce) break;
                    }
                }
                if (dead_ce) continue;

                for (int af : op.add_effects) {
                    if (af >= 0 && af < num_base_facts_ &&
                        in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                        return false;
                    }
                }

                // Every CE adding to G must either add L or be mutually exclusive with ce.
                auto check_co_add_ce = [&](int ci2) -> bool {
                    const CondEffect& ce_add = op.cond_effects[static_cast<std::size_t>(ci2)];
                    if (vec_contains(ce_add.adds, L)) return true;
                    if (ci2 == ci) return false;
                    return ces_mutex_under_lock(op, ce, ce_add, L);
                };
                if (use_ce_index) {
                    if (op_touched_stamp[uoi] == group_stamp) {
                        for (int cur = op_add_ce_head[uoi];
                             cur != -1;
                             cur = ce_add_nodes[static_cast<std::size_t>(cur)].next) {
                            if (!check_co_add_ce(ce_add_nodes[static_cast<std::size_t>(cur)].ci)) {
                                return false;
                            }
                        }
                    }
                } else {
                    for (std::size_t ci2 = 0; ci2 < op.cond_effects.size(); ++ci2) {
                        bool adds_G = false;
                        for (int af : op.cond_effects[ci2].adds) {
                            if (af >= 0 && af < num_base_facts_ &&
                                in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                                adds_G = true;
                                break;
                            }
                        }
                        if (adds_G && !check_co_add_ce(static_cast<int>(ci2))) return false;
                    }
                }

                if (neg_L) continue;
                bool consumed_G_pre = false;
                if (distinct_G_pos == 1 && !vec_contains(ce.adds, first_G_pos)) {
                    if (vec_contains(op.del_effects, first_G_pos) || vec_contains(ce.dels, first_G_pos)) {
                        consumed_G_pre = true;
                    }
                }
                if (consumed_G_pre) continue;

                // Full wipe check for ce:
                if (op.del_effects.size() + ce.dels.size() + op.neg_pre.size() + ce.neg_cond.size() <
                    cand.size()) {
                    return false;
                }
                ++lock_wipe_stamp;
                auto mark_w2 = [&](int f) {
                    if (f >= 0 && f < num_base_facts_) {
                        lock_del_wipe_stamp[static_cast<std::size_t>(f)] = lock_wipe_stamp;
                    }
                };
                for (int f : op.del_effects) mark_w2(f);
                for (int f : ce.dels) mark_w2(f);
                for (int f : op.neg_pre) mark_w2(f);
                for (int f : ce.neg_cond) mark_w2(f);
                for (int g : cand) {
                    if (lock_del_wipe_stamp[static_cast<std::size_t>(g)] != lock_wipe_stamp ||
                        vec_contains(ce.adds, g)) {
                        return false;
                    }
                }
            }

            // Check 1: Every op touching G preserves BOTH Part A (|s' ∩ G| <= 1) and Part B (s' ∩ G != ∅ => L ∈ s').
            auto check_lock_G_op = [&](int op_idx) -> bool {
                const std::size_t uoi = static_cast<std::size_t>(op_idx);
                const GroundOperator& op = task.operators[uoi];

                ce_adding_indices.clear();
                if (use_ce_index) {
                    for (int cur = op_add_ce_head[uoi];
                         cur != -1;
                         cur = ce_add_nodes[static_cast<std::size_t>(cur)].next) {
                        ce_adding_indices.push_back(ce_add_nodes[static_cast<std::size_t>(cur)].ci);
                    }
                } else {
                    for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                        for (int af : op.cond_effects[ci].adds) {
                            if (af >= 0 && af < num_base_facts_ &&
                                in_group_stamp[static_cast<std::size_t>(af)] == group_stamp) {
                                ce_adding_indices.push_back(static_cast<int>(ci));
                                break;
                            }
                        }
                    }
                }

                ++op_stamp;
                bool pos_pre_L = false;
                int distinct_G_pre = 0;
                int first_G_pre = -1;
                for (int pf : op.pos_pre) {
                    if (pf < 0 || pf >= num_base_facts_) continue;
                    const std::size_t upf = static_cast<std::size_t>(pf);
                    pre_stamp[upf] = op_stamp;
                    if (pf == L) pos_pre_L = true;
                    if (in_group_stamp[upf] == group_stamp) {
                        if (first_G_pre < 0) {
                            first_G_pre = pf;
                            distinct_G_pre = 1;
                        } else if (pf != first_G_pre) {
                            distinct_G_pre = 2;
                        }
                    }
                }
                if (distinct_G_pre >= 2) return true; // Dead under I(s)

                bool neg_pre_L = false;
                for (int nf : op.neg_pre) {
                    if (nf < 0 || nf >= num_base_facts_) continue;
                    if (pre_stamp[static_cast<std::size_t>(nf)] == op_stamp) return true; // Dead op
                    if (nf == L) {
                        neg_pre_L = true;
                        if (distinct_G_pre >= 1) return true; // Dead under I(s)
                    }
                }

                bool uncond_adds_L = false;
                int distinct_uncond_G_adds = 0;
                int first_uncond_G_add = -1;
                int new_uncond_G_adds = 0;
                for (int af : op.add_effects) {
                    if (af < 0 || af >= num_base_facts_) continue;
                    const std::size_t uaf = static_cast<std::size_t>(af);
                    const bool first_seen = (add_stamp[uaf] != op_stamp);
                    add_stamp[uaf] = op_stamp;
                    if (af == L) uncond_adds_L = true;
                    if (first_seen && in_group_stamp[uaf] == group_stamp) {
                        ++distinct_uncond_G_adds;
                        if (first_uncond_G_add < 0) first_uncond_G_add = af;
                        if (pre_stamp[uaf] != op_stamp) {
                            ++new_uncond_G_adds;
                        }
                    }
                }

                const bool op_can_del_L = (op_can_del_L_stamp[uoi] == lock_stamp);

                if (ce_adding_indices.empty()) {
                    if (distinct_uncond_G_adds == 0) return true;
                    // Part B: L must hold in s'.
                    const bool L_guaranteed =
                        uncond_adds_L || (!op_can_del_L && (pos_pre_L || distinct_G_pre >= 1));
                    if (!L_guaranteed) return false;
                    // Part A: |s' ∩ G| <= 1.
                    if (new_uncond_G_adds == 0) return true;
                    if (new_uncond_G_adds == 1) {
                        for (int df : op.del_effects) {
                            if (df >= 0 && df < num_base_facts_ &&
                                in_group_stamp[static_cast<std::size_t>(df)] == group_stamp) {
                                const std::size_t udf = static_cast<std::size_t>(df);
                                if (pre_stamp[udf] == op_stamp && add_stamp[udf] != op_stamp) {
                                    return true;
                                }
                            }
                        }
                    }
                    if (distinct_uncond_G_adds == 1 && neg_pre_L) return true;
                    if (distinct_uncond_G_adds == 1 &&
                        has_full_del_other_G(op, nullptr, first_uncond_G_add)) {
                        return true;
                    }
                    return false;
                }

                // CE-adding op: disallow mixed unconditional adds in G.
                if (distinct_uncond_G_adds > 0) return false;

                active_ce_indices.clear();
                for (int ci : ce_adding_indices) {
                    const CondEffect& ce = op.cond_effects[static_cast<std::size_t>(ci)];
                    ++ce_stamp;

                    bool ce_pos_L = pos_pre_L;
                    int ce_distinct_G_pos = distinct_G_pre;
                    int ce_first_G_pos = first_G_pre;
                    for (int pf : ce.pos_cond) {
                        if (pf < 0 || pf >= num_base_facts_) continue;
                        const std::size_t upf = static_cast<std::size_t>(pf);
                        ce_cond_pos_stamp[upf] = ce_stamp;
                        if (pf == L) ce_pos_L = true;
                        if (in_group_stamp[upf] == group_stamp) {
                            if (ce_first_G_pos < 0) {
                                ce_first_G_pos = pf;
                                ce_distinct_G_pos = 1;
                            } else if (pf != ce_first_G_pos) {
                                ce_distinct_G_pos = 2;
                            }
                        }
                    }
                    if (ce_distinct_G_pos >= 2) continue; // Dead CE under I(s)

                    bool ce_neg_L = neg_pre_L;
                    bool ce_dead = false;
                    for (int nf : op.neg_pre) {
                        if (nf >= 0 && nf < num_base_facts_ &&
                            ce_cond_pos_stamp[static_cast<std::size_t>(nf)] == ce_stamp) {
                            ce_dead = true;
                            break;
                        }
                    }
                    if (!ce_dead) {
                        for (int nf : ce.neg_cond) {
                            if (nf < 0 || nf >= num_base_facts_) continue;
                            const std::size_t unf = static_cast<std::size_t>(nf);
                            if (pre_stamp[unf] == op_stamp || ce_cond_pos_stamp[unf] == ce_stamp) {
                                ce_dead = true;
                                break;
                            }
                            if (nf == L) ce_neg_L = true;
                        }
                    }
                    if (ce_dead || (ce_neg_L && ce_distinct_G_pos >= 1)) continue;

                    active_ce_indices.push_back(ci);

                    for (int df : op.del_effects) {
                        if (df >= 0 && df < num_base_facts_) {
                            ce_all_dels_stamp[static_cast<std::size_t>(df)] = ce_stamp;
                        }
                    }
                    for (int df : ce.dels) {
                        if (df >= 0 && df < num_base_facts_) {
                            ce_all_dels_stamp[static_cast<std::size_t>(df)] = ce_stamp;
                        }
                    }

                    bool ce_adds_L = uncond_adds_L;
                    int distinct_ce_G_adds = 0;
                    int first_ce_G_add = -1;
                    for (int af : ce.adds) {
                        if (af < 0 || af >= num_base_facts_) continue;
                        const std::size_t uaf = static_cast<std::size_t>(af);
                        const bool first_seen = (ce_all_adds_stamp[uaf] != ce_stamp);
                        ce_all_adds_stamp[uaf] = ce_stamp;
                        if (af == L) ce_adds_L = true;
                        if (first_seen && in_group_stamp[uaf] == group_stamp) {
                            ++distinct_ce_G_adds;
                            if (first_ce_G_add < 0) first_ce_G_add = af;
                        }
                    }

                    // Part B for ce:
                    const bool ce_L_guaranteed =
                        ce_adds_L || (!op_can_del_L && (ce_pos_L || ce_distinct_G_pos >= 1));
                    if (!ce_L_guaranteed) return false;

                    // Part A for ce:
                    int new_ce_adds = 0;
                    for (int af : ce.adds) {
                        if (af < 0 || af >= num_base_facts_) continue;
                        const std::size_t uaf = static_cast<std::size_t>(af);
                        if (in_group_stamp[uaf] != group_stamp) continue;
                        const bool already_guaranteed =
                            (pre_stamp[uaf] == op_stamp || ce_cond_pos_stamp[uaf] == ce_stamp) &&
                            (ce_all_dels_stamp[uaf] != ce_stamp);
                        if (!already_guaranteed && ce_new_add_stamp[uaf] != ce_stamp) {
                            ce_new_add_stamp[uaf] = ce_stamp;
                            ++new_ce_adds;
                        }
                    }

                    bool ce_part_a_ok = false;
                    if (new_ce_adds == 0) {
                        ce_part_a_ok = true;
                    } else if (new_ce_adds == 1) {
                        auto is_g_del = [&](int df) -> bool {
                            if (df < 0 || df >= num_base_facts_) return false;
                            const std::size_t udf = static_cast<std::size_t>(df);
                            if (in_group_stamp[udf] != group_stamp) return false;
                            const bool in_pre = (pre_stamp[udf] == op_stamp ||
                                                 ce_cond_pos_stamp[udf] == ce_stamp);
                            const bool in_adds = (add_stamp[udf] == op_stamp ||
                                                  ce_all_adds_stamp[udf] == ce_stamp);
                            return in_pre && !in_adds;
                        };
                        for (int df : op.del_effects) {
                            if (is_g_del(df)) {
                                ce_part_a_ok = true;
                                break;
                            }
                        }
                        if (!ce_part_a_ok) {
                            for (int df : ce.dels) {
                                if (is_g_del(df)) {
                                    ce_part_a_ok = true;
                                    break;
                                }
                            }
                        }
                    }
                    if (!ce_part_a_ok && distinct_ce_G_adds == 1 && ce_neg_L) {
                        ce_part_a_ok = true;
                    }
                    if (!ce_part_a_ok && distinct_ce_G_adds == 1 &&
                        has_full_del_other_G(op, &ce, first_ce_G_add)) {
                        ce_part_a_ok = true;
                    }
                    if (!ce_part_a_ok) return false;
                }

                // Pairwise mutual exclusion among active G-adding CEs under I(s).
                for (std::size_t ai = 0; ai < active_ce_indices.size(); ++ai) {
                    const CondEffect& ce1 =
                        op.cond_effects[static_cast<std::size_t>(active_ce_indices[ai])];
                    for (std::size_t aj = ai + 1; aj < active_ce_indices.size(); ++aj) {
                        const CondEffect& ce2 =
                            op.cond_effects[static_cast<std::size_t>(active_ce_indices[aj])];
                        if (!ces_mutex_under_lock(op, ce1, ce2, L)) {
                            return false;
                        }
                    }
                }
                return true;
            };

            if (use_ce_index) {
                for (int op_idx : touched_ops_list) {
                    if (!check_lock_G_op(op_idx)) return false;
                }
            } else {
                for (int f : cand) {
                    const std::size_t begin = touch_offsets[static_cast<std::size_t>(f)];
                    const std::size_t end = touch_offsets[static_cast<std::size_t>(f + 1)];
                    for (std::size_t idx = begin; idx < end; ++idx) {
                        const int op_idx = touch_ops[idx];
                        if (lock_op_seen_stamp[static_cast<std::size_t>(op_idx)] == lock_stamp) continue;
                        lock_op_seen_stamp[static_cast<std::size_t>(op_idx)] = lock_stamp;
                        if (!check_lock_G_op(op_idx)) return false;
                    }
                }
            }
            return true;
        };

        for (int L : cand_locks) {
            if (verify_lock(L)) {
                out_is_closed = false;
                return true;
            }
        }
        return false;
    };

    if (skip_covered_syntactic) {
        // Verify lifted-invariant candidates first; only synthesize syntactic omit-1/arg0/arg1
        // candidates that contain at least one base fact not yet covered by a closed lifted invariant.
        std::vector<std::vector<int>> lifted_candidates;
        append_lifted_candidates(lifted_candidates);
        std::sort(lifted_candidates.begin(), lifted_candidates.end());
        lifted_candidates.erase(
            std::unique(lifted_candidates.begin(), lifted_candidates.end()),
            lifted_candidates.end());

        std::vector<std::uint8_t> covered_by_closed_lifted(
            static_cast<std::size_t>(num_base_facts_), 0);
        for (auto& cand : lifted_candidates) {
            bool is_closed = false;
            if (verify_candidate(cand, is_closed)) {
                if (is_closed) {
                    for (int f : cand) {
                        covered_by_closed_lifted[static_cast<std::size_t>(f)] = 1;
                    }
                }
                verified_groups.push_back(VerifiedGroup{std::move(cand), is_closed, false});
            }
        }
        decltype(lifted_candidates)().swap(lifted_candidates);

        int uncovered_cnt = 0;
        for (int f = 0; f < num_base_facts_; ++f) {
            if (!covered_by_closed_lifted[static_cast<std::size_t>(f)]) {
                ++uncovered_cnt;
            }
        }

        if (uncovered_cnt > 0) {
            std::vector<std::uint8_t> active_pred(pred_to_facts.size(), 0);
            std::vector<std::uint8_t> active_arg0(arg_intern.size(), 0);
            std::vector<std::uint8_t> active_arg1(arg_intern.size(), 0);

            // Pass 1: seed syntactic candidate keys from uncovered facts.
            for (int f = 0; f < num_base_facts_; ++f) {
                if ((f & 4095) == 0) guard.check_periodic();
                if (covered_by_closed_lifted[static_cast<std::size_t>(f)]) continue;
                const int pred_id = fact_pred_id[static_cast<std::size_t>(f)];
                if (pred_id < 0) continue;
                const std::uint32_t abeg = fact_args_offset[static_cast<std::size_t>(f)];
                const std::uint32_t aend = fact_args_offset[static_cast<std::size_t>(f + 1)];
                const int arity = static_cast<int>(aend - abeg);
                if (arity == 0) continue;

                active_pred[static_cast<std::size_t>(pred_id)] = 1;
                for (int omit = 0; omit < arity; ++omit) {
                    key.pred_id = pred_id;
                    key.omit_pos = omit;
                    key.fixed_args.clear();
                    key.fixed_args.reserve(static_cast<std::size_t>(arity - 1));
                    for (int i = 0; i < arity; ++i) {
                        if (i != omit) key.fixed_args.push_back(fact_args_data[abeg + static_cast<std::uint32_t>(i)]);
                    }
                    cand_map[key].push_back(f);
                }
                if (arity == 2) {
                    key.pred_id = pred_id;
                    key.omit_pos = -1;
                    key.fixed_args.clear();
                    cand_map[key].push_back(f);
                }
                const std::size_t a0 = static_cast<std::size_t>(fact_args_data[abeg]);
                active_arg0[a0] = 1;
                if (a0 >= arg0_cands.size()) arg0_cands.resize(a0 + 1);
                arg0_cands[a0].push_back(f);
                if (arity >= 2) {
                    const std::size_t a1 = static_cast<std::size_t>(fact_args_data[abeg + 1]);
                    active_arg1[a1] = 1;
                    if (a1 >= arg1_cands.size()) arg1_cands.resize(a1 + 1);
                    arg1_cands[a1].push_back(f);
                }
            }

            // Pass 2: complete seeded syntactic candidates with covered facts that share those keys.
            if (uncovered_cnt < num_base_facts_) {
                for (int f = 0; f < num_base_facts_; ++f) {
                    if ((f & 4095) == 0) guard.check_periodic();
                    if (!covered_by_closed_lifted[static_cast<std::size_t>(f)]) continue;
                    const int pred_id = fact_pred_id[static_cast<std::size_t>(f)];
                    if (pred_id < 0) continue;
                    const std::uint32_t abeg = fact_args_offset[static_cast<std::size_t>(f)];
                    const std::uint32_t aend = fact_args_offset[static_cast<std::size_t>(f + 1)];
                    const int arity = static_cast<int>(aend - abeg);
                    if (arity == 0) continue;

                    if (active_pred[static_cast<std::size_t>(pred_id)]) {
                        for (int omit = 0; omit < arity; ++omit) {
                            key.pred_id = pred_id;
                            key.omit_pos = omit;
                            key.fixed_args.clear();
                            key.fixed_args.reserve(static_cast<std::size_t>(arity - 1));
                            for (int i = 0; i < arity; ++i) {
                                if (i != omit) key.fixed_args.push_back(fact_args_data[abeg + static_cast<std::uint32_t>(i)]);
                            }
                            auto it = cand_map.find(key);
                            if (it != cand_map.end()) it->second.push_back(f);
                        }
                        if (arity == 2) {
                            key.pred_id = pred_id;
                            key.omit_pos = -1;
                            key.fixed_args.clear();
                            auto it = cand_map.find(key);
                            if (it != cand_map.end()) it->second.push_back(f);
                        }
                    }
                    const std::size_t a0 = static_cast<std::size_t>(fact_args_data[abeg]);
                    if (a0 < active_arg0.size() && active_arg0[a0]) {
                        arg0_cands[a0].push_back(f);
                    }
                    if (arity >= 2) {
                        const std::size_t a1 = static_cast<std::size_t>(fact_args_data[abeg + 1]);
                        if (a1 < active_arg1.size() && active_arg1[a1]) {
                            arg1_cands[a1].push_back(f);
                        }
                    }
                }
            }

            std::vector<std::vector<int>> syn_candidates;
            flush_syntactic_candidates(syn_candidates);
            std::sort(syn_candidates.begin(), syn_candidates.end());
            syn_candidates.erase(
                std::unique(syn_candidates.begin(), syn_candidates.end()),
                syn_candidates.end());

            for (auto& cand : syn_candidates) {
                bool is_closed = false;
                if (verify_candidate(cand, is_closed)) {
                    verified_groups.push_back(VerifiedGroup{std::move(cand), is_closed, false});
                }
            }
        }

        decltype(pred_to_facts)().swap(pred_to_facts);
        decltype(fact_args_offset)().swap(fact_args_offset);
        decltype(fact_args_data)().swap(fact_args_data);
        decltype(fact_pred_id)().swap(fact_pred_id);
    } else {
        std::vector<std::vector<int>> candidates;
        flush_syntactic_candidates(candidates);
        if (has_lifted) {
            append_lifted_candidates(candidates);
            decltype(pred_to_facts)().swap(pred_to_facts);
            decltype(fact_args_offset)().swap(fact_args_offset);
            decltype(fact_args_data)().swap(fact_args_data);
        }
        std::sort(candidates.begin(), candidates.end());
        candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

        for (auto& cand : candidates) {
            bool is_closed = false;
            if (verify_candidate(cand, is_closed)) {
                verified_groups.push_back(VerifiedGroup{std::move(cand), is_closed, false});
            }
        }
    }

    // 4. Greedily select non-overlapping verified groups.
    // When v22_hygiene is enabled, prioritize closed exact-1 invariants and syntactic/lifted
    // invariants ahead of non-closed h^2 cliques so cross-variable cliques do not shatter SAS+ vars.
    // Among pure h^2 groups (e.g. 0-arity grounded domains where no syntactic invariants exist),
    // also prioritize goal-bearing closed groups ahead of non-goal slot groups so backward pruning
    // of dead goal-achieving facts cannot let a non-goal capacity slot shatter a goal variable.
    if (v22_hygiene) {
        std::vector<std::uint8_t> is_goal_base(static_cast<std::size_t>(num_base_facts_), 0);
        for (int gf : task.goal_pos) {
            if (gf >= 0 && gf < num_base_facts_) is_goal_base[static_cast<std::size_t>(gf)] = 1;
        }
        for (int gf : task.goal_neg) {
            if (gf >= 0 && gf < num_base_facts_) is_goal_base[static_cast<std::size_t>(gf)] = 1;
        }
        for (auto& vg : verified_groups) {
            if (!vg.from_h2) continue;
            for (int f : vg.facts) {
                if (f >= 0 && f < num_base_facts_ && is_goal_base[static_cast<std::size_t>(f)]) {
                    vg.has_goal = true;
                    break;
                }
            }
        }
        std::sort(verified_groups.begin(), verified_groups.end(),
                  [](const VerifiedGroup& a, const VerifiedGroup& b) {
                      // Demote ONLY non-closed h^2 cliques below syntactic/lifted and closed
                      // invariants so cross-variable h^2 cliques never shatter SAS+ variables,
                      // without letting tiny closed groups shatter large non-closed invariants.
                      const bool a_h2_open = (a.from_h2 && !a.is_closed);
                      const bool b_h2_open = (b.from_h2 && !b.is_closed);
                      if (a_h2_open != b_h2_open) {
                          return !a_h2_open;
                      }
                      if (a.from_h2 && b.from_h2 && a.is_closed && b.is_closed &&
                          a.has_goal != b.has_goal) {
                          return a.has_goal > b.has_goal;
                      }
                      if (a.facts.size() != b.facts.size()) {
                          return a.facts.size() > b.facts.size();
                      }
                      if (a.is_closed != b.is_closed) {
                          return a.is_closed > b.is_closed;
                      }
                      if (a.from_h2 != b.from_h2) {
                          return a.from_h2 < b.from_h2;
                      }
                      return a.facts < b.facts;
                  });
    } else {
        std::sort(verified_groups.begin(), verified_groups.end(),
                  [](const VerifiedGroup& a, const VerifiedGroup& b) {
                      if (a.facts.size() != b.facts.size()) {
                          return a.facts.size() > b.facts.size();
                      }
                      if (a.is_closed != b.is_closed) {
                          return a.is_closed > b.is_closed;
                      }
                      return a.facts < b.facts;
                  });
    }

    // Retain all unique verified mutex groups (including overlapping invariants!) up to a compact cap
    // so downstream analyses (landmarks, HPS reasonable orderings) see full pairwise mutex structure
    // even when h^2 is skipped on large tasks.
    {
        constexpr std::size_t kMaxMutexEntries = 400000;
        std::size_t total_entries = 0;
        struct VecPtrHash {
            std::size_t operator()(const std::vector<int>* p) const noexcept {
                return VectorIntHash{}(*p);
            }
        };
        struct VecPtrEq {
            bool operator()(const std::vector<int>* a, const std::vector<int>* b) const noexcept {
                return *a == *b;
            }
        };
        std::unordered_set<const std::vector<int>*, VecPtrHash, VecPtrEq> seen_mg;
        seen_mg.reserve(verified_groups.size());
        for (const VerifiedGroup& vg : verified_groups) {
            if (vg.facts.size() < 2) continue;
            if (!seen_mg.insert(&vg.facts).second) continue;
            if (total_entries + vg.facts.size() > kMaxMutexEntries) continue;
            mutex_groups_.push_back(vg.facts);
            total_entries += vg.facts.size();
        }
        if (!mutex_groups_.empty()) {
            fact_mutex_off_.assign(static_cast<std::size_t>(num_base_facts_) + 1, 0);
            for (const auto& mg : mutex_groups_) {
                for (int f : mg) {
                    if (f >= 0 && f < num_base_facts_) {
                        ++fact_mutex_off_[static_cast<std::size_t>(f) + 1];
                    }
                }
            }
            for (int f = 0; f < num_base_facts_; ++f) {
                fact_mutex_off_[static_cast<std::size_t>(f) + 1] +=
                    fact_mutex_off_[static_cast<std::size_t>(f)];
            }
            fact_mutex_dat_.resize(static_cast<std::size_t>(fact_mutex_off_.back()));
            std::vector<int> cur = fact_mutex_off_;
            for (int gid = 0; gid < static_cast<int>(mutex_groups_.size()); ++gid) {
                for (int f : mutex_groups_[static_cast<std::size_t>(gid)]) {
                    if (f >= 0 && f < num_base_facts_) {
                        fact_mutex_dat_[static_cast<std::size_t>(cur[static_cast<std::size_t>(f)]++)] = gid;
                    }
                }
            }
        }
    }

    // 4b. Two-pass shatter-rescue variable assignment:
    //     Pass 1 assigns intact non-overlapping mutex groups in descending (size, is_closed)
    //     order, preserving clean invariant variables and binary separation (e.g., Floortile
    //     tile clear vs painted, Pipesworld tankage).
    //     Pass 2 applies Helmert (2009) choose_groups() subtraction ONLY to large skipped
    //     overlapping groups whose remaining uncovered core has >= 4 facts (marking shrunk
    //     groups non-closed). This rescues genuinely shattered variables (e.g., Blocksworld
    //     where {handempty, holding(*)} overlaps every {holding(b), on(b,*), ontable(b)})
    //     without fragmenting small binary/3-fact variables into non-closed h^2 leftovers.
    fact_to_var_.assign(static_cast<std::size_t>(num_base_facts_), -1);
    fact_to_val_.assign(static_cast<std::size_t>(num_base_facts_), -1);

    std::vector<int> domain_sizes;
    domain_sizes.reserve(static_cast<std::size_t>(num_base_facts_));

    std::vector<std::size_t> skipped_groups;
    for (std::size_t gi = 0; gi < verified_groups.size(); ++gi) {
        const VerifiedGroup& vg = verified_groups[gi];
        bool overlap = false;
        for (int f : vg.facts) {
            if (fact_to_var_[static_cast<std::size_t>(f)] != -1) {
                overlap = true;
                break;
            }
        }
        if (overlap) {
            if (vg.facts.size() >= 4) {
                skipped_groups.push_back(gi);
            }
            continue;
        }

        const int v = num_vars_++;
        const int k = static_cast<int>(vg.facts.size());
        const int none_val = vg.is_closed ? -1 : k;
        const int domain_size = vg.is_closed ? k : (k + 1);

        var_none_val_.push_back(none_val);
        domain_sizes.push_back(domain_size);
        var_fact_offset_.push_back(static_cast<int>(var_val_to_fact_.size()));

        for (int val = 0; val < k; ++val) {
            const int f = vg.facts[static_cast<std::size_t>(val)];
            fact_to_var_[static_cast<std::size_t>(f)] = v;
            fact_to_val_[static_cast<std::size_t>(f)] = val;
            var_val_to_fact_.push_back(f);
        }
        if (!vg.is_closed) {
            var_val_to_fact_.push_back(-1);
        }
    }

    int uncovered_after_pass1 = 0;
    if (!skipped_groups.empty()) {
        for (int f = 0; f < num_base_facts_; ++f) {
            if (fact_to_var_[static_cast<std::size_t>(f)] == -1) {
                ++uncovered_after_pass1;
            }
        }
    }

    if (!skipped_groups.empty() && uncovered_after_pass1 * 4 >= num_base_facts_) {
        struct GroupHeapItem {
            std::size_t rem_size = 0;
            std::size_t idx = 0;
            bool operator<(const GroupHeapItem& o) const noexcept {
                if (rem_size != o.rem_size) return rem_size < o.rem_size;
                return idx > o.idx; // lower index first (deterministic tie-break)
            }
        };
        std::priority_queue<GroupHeapItem> gheap;
        for (std::size_t gi : skipped_groups) {
            gheap.push(GroupHeapItem{verified_groups[gi].facts.size(), gi});
        }

        std::vector<int> rem_facts;
        while (!gheap.empty()) {
            const GroupHeapItem top = gheap.top();
            gheap.pop();
            const VerifiedGroup& vg = verified_groups[top.idx];
            rem_facts.clear();
            for (int f : vg.facts) {
                if (fact_to_var_[static_cast<std::size_t>(f)] == -1) {
                    rem_facts.push_back(f);
                }
            }
            if (rem_facts.size() < 4) continue;
            if (rem_facts.size() < top.rem_size) {
                gheap.push(GroupHeapItem{rem_facts.size(), top.idx});
                continue;
            }

            const int v = num_vars_++;
            const int k = static_cast<int>(rem_facts.size());
            // Stripping any covered fact breaks closedness (the stripped fact might hold instead).
            const int none_val = k;
            const int domain_size = k + 1;

            var_none_val_.push_back(none_val);
            domain_sizes.push_back(domain_size);
            var_fact_offset_.push_back(static_cast<int>(var_val_to_fact_.size()));

            for (int val = 0; val < k; ++val) {
                const int f = rem_facts[static_cast<std::size_t>(val)];
                fact_to_var_[static_cast<std::size_t>(f)] = v;
                fact_to_val_[static_cast<std::size_t>(f)] = val;
                var_val_to_fact_.push_back(f);
            }
            var_val_to_fact_.push_back(-1);
        }
    }

    // Remaining uncovered base facts become binary variables.
    for (int f = 0; f < num_base_facts_; ++f) {
        if (fact_to_var_[static_cast<std::size_t>(f)] != -1) continue;
        const int v = num_vars_++;
        fact_to_var_[static_cast<std::size_t>(f)] = v;
        fact_to_val_[static_cast<std::size_t>(f)] = 1;
        var_none_val_.push_back(0);
        domain_sizes.push_back(2);
        var_fact_offset_.push_back(static_cast<int>(var_val_to_fact_.size()));
        var_val_to_fact_.push_back(-1); // val 0 = false
        var_val_to_fact_.push_back(f);  // val 1 = true
    }

    // 5. Bit-pack variables into 64-bit words without splitting across word boundaries.
    var_word_idx_.resize(static_cast<std::size_t>(num_vars_));
    var_bit_shift_.resize(static_cast<std::size_t>(num_vars_));
    var_mask_.resize(static_cast<std::size_t>(num_vars_));

    int word_idx = 0;
    int bit_offset = 0;
    for (int v = 0; v < num_vars_; ++v) {
        const std::uint64_t ds = static_cast<std::uint64_t>(domain_sizes[static_cast<std::size_t>(v)]);
        const int bw = std::max(1, static_cast<int>(std::bit_width(ds - 1ULL)));
        if (bit_offset + bw > 64) {
            ++word_idx;
            bit_offset = 0;
        }
        const std::size_t uv = static_cast<std::size_t>(v);
        var_word_idx_[uv] = word_idx;
        var_bit_shift_[uv] = static_cast<std::uint8_t>(bit_offset);
        var_mask_[uv] = (bw == 64) ? ~0ULL : ((1ULL << bw) - 1ULL);
        bit_offset += bw;
    }

    words_per_state_ = (num_vars_ == 0) ? 1 : (word_idx + 1);
    default_packed_.assign(static_cast<std::size_t>(words_per_state_), 0ULL);
    for (int v = 0; v < num_vars_; ++v) {
        const int nv = var_none_val_[static_cast<std::size_t>(v)];
        if (nv > 0) {
            write_var(default_packed_.data(), v, nv);
        }
    }

    var_domain_size_ = std::move(domain_sizes);

    // 6. Populate goal_vars_.
    for (int f : task.goal_pos) {
        if (f >= 0 && f < num_base_facts_) {
            goal_vars_.push_back(fact_to_var_[static_cast<std::size_t>(f)]);
        }
    }
    for (int f : task.goal_neg) {
        if (f >= 0 && f < num_base_facts_) {
            goal_vars_.push_back(fact_to_var_[static_cast<std::size_t>(f)]);
        }
    }
    std::sort(goal_vars_.begin(), goal_vars_.end());
    goal_vars_.erase(std::unique(goal_vars_.begin(), goal_vars_.end()), goal_vars_.end());

    // 7. Build Domain Transition Graphs var_dtgs_[v] for every FDR variable v (domain_size >= 2).
    var_dtgs_.resize(static_cast<std::size_t>(num_vars_));
    for (int v = 0; v < num_vars_; ++v) {
        var_dtgs_[static_cast<std::size_t>(v)].resize(
            static_cast<std::size_t>(var_domain_size_[static_cast<std::size_t>(v)]));
    }

    if (num_vars_ > 0 && num_ops > 0) {
        std::vector<int> var_touch_stamp(static_cast<std::size_t>(num_vars_), 0);
        std::vector<int> var_pre_stamp(static_cast<std::size_t>(num_vars_), 0);
        std::vector<int> var_req_val(static_cast<std::size_t>(num_vars_), -1);
        std::vector<int> var_conflict(static_cast<std::size_t>(num_vars_), 0);
        std::vector<std::vector<int>> unconstrained_adds(static_cast<std::size_t>(num_vars_));

        std::vector<int> touched_vars;
        std::vector<std::vector<int>> var_uncond_adds(static_cast<std::size_t>(num_vars_));
        std::vector<std::vector<int>> var_uncond_dels(static_cast<std::size_t>(num_vars_));
        std::vector<std::vector<int>> var_neg_pre_vals(static_cast<std::size_t>(num_vars_));
        std::vector<int> ce_touched_vars;
        std::vector<int> ce_add_vals;
        std::vector<int> ce_del_vals;
        std::vector<int> ce_neg_vals;
        std::vector<int> forbid_val_stamp;

        int dtg_op_stamp = 0;
        int dtg_forbid_stamp = 0;

        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if ((op_idx & 1023) == 0) guard.check_periodic();
            const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
            ++dtg_op_stamp;
            touched_vars.clear();

            auto note_touched_fact = [&](int f) -> int {
                if (f < 0 || f >= num_base_facts_) return -1;
                const int v = fact_to_var_[static_cast<std::size_t>(f)];
                if (var_touch_stamp[static_cast<std::size_t>(v)] != dtg_op_stamp) {
                    var_touch_stamp[static_cast<std::size_t>(v)] = dtg_op_stamp;
                    touched_vars.push_back(v);
                    var_uncond_adds[static_cast<std::size_t>(v)].clear();
                    var_uncond_dels[static_cast<std::size_t>(v)].clear();
                    var_neg_pre_vals[static_cast<std::size_t>(v)].clear();
                }
                return v;
            };

            for (int f : op.add_effects) {
                const int v = note_touched_fact(f);
                if (v >= 0) {
                    var_uncond_adds[static_cast<std::size_t>(v)].push_back(
                        fact_to_val_[static_cast<std::size_t>(f)]);
                }
            }
            for (int f : op.del_effects) {
                const int v = note_touched_fact(f);
                if (v >= 0) {
                    var_uncond_dels[static_cast<std::size_t>(v)].push_back(
                        fact_to_val_[static_cast<std::size_t>(f)]);
                }
            }
            for (const CondEffect& ce : op.cond_effects) {
                for (int f : ce.adds) (void)note_touched_fact(f);
                for (int f : ce.dels) (void)note_touched_fact(f);
            }
            if (touched_vars.empty()) continue;

            // Collect precondition constraints only for touched variables.
            for (int f : op.pos_pre) {
                if (f < 0 || f >= num_base_facts_) continue;
                const int v = fact_to_var_[static_cast<std::size_t>(f)];
                const std::size_t uv = static_cast<std::size_t>(v);
                if (var_touch_stamp[uv] != dtg_op_stamp) continue;
                const int val = fact_to_val_[static_cast<std::size_t>(f)];
                if (var_pre_stamp[uv] != dtg_op_stamp) {
                    var_pre_stamp[uv] = dtg_op_stamp;
                    var_req_val[uv] = val;
                    var_conflict[uv] = 0;
                } else if (var_req_val[uv] != val) {
                    var_conflict[uv] = 1;
                }
            }
            for (int f : op.neg_pre) {
                if (f < 0 || f >= num_base_facts_) continue;
                const int v = fact_to_var_[static_cast<std::size_t>(f)];
                const std::size_t uv = static_cast<std::size_t>(v);
                if (var_touch_stamp[uv] != dtg_op_stamp) continue;
                const int val = fact_to_val_[static_cast<std::size_t>(f)];
                var_neg_pre_vals[uv].push_back(val);
                if (var_pre_stamp[uv] == dtg_op_stamp && var_req_val[uv] == val) {
                    var_conflict[uv] = 1;
                }
            }

            auto emit_transitions = [&](int v,
                                        int req_val,
                                        bool conflict,
                                        const std::vector<int>& neg_vals,
                                        const std::vector<int>& adds,
                                        const std::vector<int>& dels,
                                        bool has_uncond_add) {
                if (conflict) return;
                const std::size_t uv = static_cast<std::size_t>(v);
                const int D = var_domain_size_[uv];
                if (D < 2) return;
                const int nv = var_none_val_[uv];

                auto is_forbidden = [&](int u) -> bool {
                    for (int fb : neg_vals) {
                        if (fb == u) return true;
                    }
                    return false;
                };

                if (!adds.empty()) {
                    for (int w : adds) {
                        if (req_val >= 0) {
                            if (req_val != w && !is_forbidden(req_val)) {
                                var_dtgs_[uv][static_cast<std::size_t>(req_val)].push_back(w);
                            }
                        } else if (neg_vals.empty()) {
                            unconstrained_adds[uv].push_back(w);
                        } else {
                            ++dtg_forbid_stamp;
                            if (static_cast<int>(forbid_val_stamp.size()) < D) {
                                forbid_val_stamp.resize(static_cast<std::size_t>(D), 0);
                            }
                            for (int fb : neg_vals) {
                                if (fb >= 0 && fb < D) {
                                    forbid_val_stamp[static_cast<std::size_t>(fb)] = dtg_forbid_stamp;
                                }
                            }
                            for (int u = 0; u < D; ++u) {
                                if (u != w &&
                                    forbid_val_stamp[static_cast<std::size_t>(u)] != dtg_forbid_stamp) {
                                    var_dtgs_[uv][static_cast<std::size_t>(u)].push_back(w);
                                }
                            }
                        }
                    }
                } else if (!has_uncond_add && nv >= 0 && !dels.empty()) {
                    for (int u : dels) {
                        if (u == nv) continue;
                        if (req_val >= 0 && req_val != u) continue;
                        if (is_forbidden(u)) continue;
                        var_dtgs_[uv][static_cast<std::size_t>(u)].push_back(nv);
                    }
                }
            };

            // Process unconditional effects per touched variable.
            for (int v : touched_vars) {
                const std::size_t uv = static_cast<std::size_t>(v);
                auto& uadds = var_uncond_adds[uv];
                auto& udels = var_uncond_dels[uv];
                if (uadds.empty() && udels.empty()) continue;

                std::sort(uadds.begin(), uadds.end());
                uadds.erase(std::unique(uadds.begin(), uadds.end()), uadds.end());
                std::sort(udels.begin(), udels.end());
                udels.erase(std::unique(udels.begin(), udels.end()), udels.end());

                // Add-after-delete wins: filter out values in udels that are also in uadds.
                if (!uadds.empty() && !udels.empty()) {
                    std::size_t wpos = 0;
                    for (int u : udels) {
                        if (!std::binary_search(uadds.begin(), uadds.end(), u)) {
                            udels[wpos++] = u;
                        }
                    }
                    udels.resize(wpos);
                }

                const int req_val = (var_pre_stamp[uv] == dtg_op_stamp) ? var_req_val[uv] : -1;
                emit_transitions(v, req_val, var_conflict[uv] != 0, var_neg_pre_vals[uv],
                                 uadds, udels, !uadds.empty());
            }

            // Process conditional effects conservatively.
            for (const CondEffect& ce : op.cond_effects) {
                ce_touched_vars.clear();
                for (int f : ce.adds) {
                    if (f >= 0 && f < num_base_facts_) {
                        ce_touched_vars.push_back(fact_to_var_[static_cast<std::size_t>(f)]);
                    }
                }
                for (int f : ce.dels) {
                    if (f >= 0 && f < num_base_facts_) {
                        ce_touched_vars.push_back(fact_to_var_[static_cast<std::size_t>(f)]);
                    }
                }
                if (ce_touched_vars.empty()) continue;
                std::sort(ce_touched_vars.begin(), ce_touched_vars.end());
                ce_touched_vars.erase(std::unique(ce_touched_vars.begin(), ce_touched_vars.end()),
                                      ce_touched_vars.end());

                for (int v : ce_touched_vars) {
                    const std::size_t uv = static_cast<std::size_t>(v);
                    int req_val = (var_pre_stamp[uv] == dtg_op_stamp) ? var_req_val[uv] : -1;
                    bool conflict = (var_pre_stamp[uv] == dtg_op_stamp) ? (var_conflict[uv] != 0) : false;

                    for (int f : ce.pos_cond) {
                        if (f >= 0 && f < num_base_facts_ &&
                            fact_to_var_[static_cast<std::size_t>(f)] == v) {
                            const int val = fact_to_val_[static_cast<std::size_t>(f)];
                            if (req_val < 0) {
                                req_val = val;
                            } else if (req_val != val) {
                                conflict = true;
                            }
                        }
                    }
                    if (conflict) continue;

                    ce_neg_vals = var_neg_pre_vals[uv];
                    for (int f : ce.neg_cond) {
                        if (f >= 0 && f < num_base_facts_ &&
                            fact_to_var_[static_cast<std::size_t>(f)] == v) {
                            const int val = fact_to_val_[static_cast<std::size_t>(f)];
                            ce_neg_vals.push_back(val);
                            if (req_val == val) conflict = true;
                        }
                    }
                    if (conflict) continue;
                    if (req_val >= 0) {
                        for (int fb : ce_neg_vals) {
                            if (fb == req_val) {
                                conflict = true;
                                break;
                            }
                        }
                        if (conflict) continue;
                    }

                    ce_add_vals.clear();
                    for (int f : ce.adds) {
                        if (f >= 0 && f < num_base_facts_ &&
                            fact_to_var_[static_cast<std::size_t>(f)] == v) {
                            ce_add_vals.push_back(fact_to_val_[static_cast<std::size_t>(f)]);
                        }
                    }
                    std::sort(ce_add_vals.begin(), ce_add_vals.end());
                    ce_add_vals.erase(std::unique(ce_add_vals.begin(), ce_add_vals.end()),
                                      ce_add_vals.end());

                    ce_del_vals.clear();
                    for (int f : ce.dels) {
                        if (f >= 0 && f < num_base_facts_ &&
                            fact_to_var_[static_cast<std::size_t>(f)] == v) {
                            const int val = fact_to_val_[static_cast<std::size_t>(f)];
                            if (!std::binary_search(ce_add_vals.begin(), ce_add_vals.end(), val) &&
                                !std::binary_search(var_uncond_adds[uv].begin(),
                                                    var_uncond_adds[uv].end(), val)) {
                                ce_del_vals.push_back(val);
                            }
                        }
                    }
                    std::sort(ce_del_vals.begin(), ce_del_vals.end());
                    ce_del_vals.erase(std::unique(ce_del_vals.begin(), ce_del_vals.end()),
                                      ce_del_vals.end());

                    emit_transitions(v, req_val, false, ce_neg_vals, ce_add_vals, ce_del_vals,
                                     !var_uncond_adds[uv].empty());
                }
            }
        }

        // Expand unconstrained adds and deduplicate DTG adjacency lists.
        for (int v = 0; v < num_vars_; ++v) {
            if ((v & 1023) == 0) guard.check_periodic();
            const std::size_t uv = static_cast<std::size_t>(v);
            const int D = var_domain_size_[uv];
            auto& uadds = unconstrained_adds[uv];
            if (!uadds.empty()) {
                std::sort(uadds.begin(), uadds.end());
                uadds.erase(std::unique(uadds.begin(), uadds.end()), uadds.end());
                for (int w : uadds) {
                    for (int u = 0; u < D; ++u) {
                        if (u != w) {
                            var_dtgs_[uv][static_cast<std::size_t>(u)].push_back(w);
                        }
                    }
                }
            }
            for (int u = 0; u < D; ++u) {
                auto& adj = var_dtgs_[uv][static_cast<std::size_t>(u)];
                if (adj.size() > 1) {
                    std::sort(adj.begin(), adj.end());
                    adj.erase(std::unique(adj.begin(), adj.end()), adj.end());
                }
            }
        }
    }
}

void FDREncoder::pack(const WorkingState& ws, std::uint64_t* dst) const {
    std::memcpy(dst, default_packed_.data(),
                static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t));
    if (num_base_facts_ <= 0 || ws.words.empty()) return;

    const int num_words = std::min<int>(
        static_cast<int>(ws.words.size()),
        (num_base_facts_ + 63) / 64);

    for (int w = 0; w < num_words; ++w) {
        std::uint64_t word = ws.words[static_cast<std::size_t>(w)];
        if (w == num_words - 1) {
            const int rem = num_base_facts_ & 63;
            if (rem != 0) {
                word &= (1ULL << rem) - 1ULL;
            }
        }
        while (word != 0ULL) {
            const int bit = std::countr_zero(word);
            const int f = (w << 6) | bit;
            write_var(dst, fact_to_var_[static_cast<std::size_t>(f)],
                      fact_to_val_[static_cast<std::size_t>(f)]);
            word &= (word - 1ULL);
        }
    }
}

void FDREncoder::unpack(const std::uint64_t* src, WorkingState& ws) const {
    const std::size_t needed_words =
        task_ ? static_cast<std::size_t>((task_->num_facts + 63) / 64) : 0ULL;
    if (ws.words.size() < needed_words) {
        ws.words.resize(needed_words, 0ULL);
    }
    ws.clear_range(0, num_base_facts_);

    for (int v = 0; v < num_vars_; ++v) {
        const std::size_t uv = static_cast<std::size_t>(v);
        const int val = read_var(src, v);
        const int f = var_val_to_fact_[static_cast<std::size_t>(var_fact_offset_[uv] + val)];
        if (f >= 0) {
            ws.set(f);
        }
    }
}

bool FDREncoder::is_goal_packed(const std::uint64_t* packed) const {
    if (!task_) return true;
    for (int f : task_->goal_pos) {
        if (f < 0 || f >= num_base_facts_) return false;
        const std::size_t uf = static_cast<std::size_t>(f);
        if (read_var(packed, fact_to_var_[uf]) != fact_to_val_[uf]) {
            return false;
        }
    }
    for (int f : task_->goal_neg) {
        if (f < 0 || f >= num_base_facts_) continue;
        const std::size_t uf = static_cast<std::size_t>(f);
        if (read_var(packed, fact_to_var_[uf]) == fact_to_val_[uf]) {
            return false;
        }
    }
    return true;
}

int FDREncoder::count_unsatisfied_goals_packed(const std::uint64_t* packed) const {
    if (!task_) return 0;
    int unsat = 0;
    for (int f : task_->goal_pos) {
        if (f < 0 || f >= num_base_facts_) {
            ++unsat;
            continue;
        }
        const std::size_t uf = static_cast<std::size_t>(f);
        if (read_var(packed, fact_to_var_[uf]) != fact_to_val_[uf]) {
            ++unsat;
        }
    }
    for (int f : task_->goal_neg) {
        if (f < 0 || f >= num_base_facts_) continue;
        const std::size_t uf = static_cast<std::size_t>(f);
        if (read_var(packed, fact_to_var_[uf]) == fact_to_val_[uf]) {
            ++unsat;
        }
    }
    return unsat;
}

void FDREncoder::apply_to_packed(const GroundOperator& op,
                                 const WorkingState& pre_ws,
                                 const std::uint64_t* pre_packed,
                                 std::uint64_t* next_packed,
                                 std::vector<int>& scratch_fired) const {
    std::memcpy(next_packed, pre_packed,
                static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t));

    scratch_fired.clear();
    if (!op.cond_effects.empty() && task_) {
        for (std::size_t i = 0; i < op.cond_effects.size(); ++i) {
            const CondEffect& ce = op.cond_effects[i];
            bool ok = true;
            for (int f : ce.pos_cond) {
                if (!pre_ws.test(f)) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            for (int f : ce.neg_cond) {
                if (pre_ws.test(f)) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            if (ce.extra_cond >= 0 && !task_->eval_cond_node(ce.extra_cond, pre_ws)) {
                continue;
            }
            scratch_fired.push_back(static_cast<int>(i));
        }
    }

    auto apply_del = [&](int f) {
        if (f < 0 || f >= num_base_facts_) return;
        const std::size_t uf = static_cast<std::size_t>(f);
        const int v = fact_to_var_[uf];
        const int nv = var_none_val_[static_cast<std::size_t>(v)];
        if (nv >= 0 && read_var(next_packed, v) == fact_to_val_[uf]) {
            write_var(next_packed, v, nv);
        }
    };

    auto apply_add = [&](int f) {
        if (f < 0 || f >= num_base_facts_) return;
        const std::size_t uf = static_cast<std::size_t>(f);
        write_var(next_packed, fact_to_var_[uf], fact_to_val_[uf]);
    };

    // Step 1: deletes
    for (int f : op.del_effects) apply_del(f);
    for (int idx : scratch_fired) {
        for (int f : op.cond_effects[static_cast<std::size_t>(idx)].dels) {
            apply_del(f);
        }
    }

    // Step 2: adds (add-after-delete wins)
    for (int f : op.add_effects) apply_add(f);
    for (int idx : scratch_fired) {
        for (int f : op.cond_effects[static_cast<std::size_t>(idx)].adds) {
            apply_add(f);
        }
    }
}

void FDREncoder::apply_to_packed_strips(const GroundOperator& op,
                                        const std::uint64_t* cur_packed,
                                        std::uint64_t* out_packed) const {
    if (out_packed != cur_packed) {
        std::memcpy(out_packed, cur_packed,
                    static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t));
    }

    // Step 1: unconditional deletes
    for (int f : op.del_effects) {
        if (f < 0 || f >= num_base_facts_) continue;
        const std::size_t uf = static_cast<std::size_t>(f);
        const int v = fact_to_var_[uf];
        const int nv = var_none_val_[static_cast<std::size_t>(v)];
        if (nv >= 0 && read_var(out_packed, v) == fact_to_val_[uf]) {
            write_var(out_packed, v, nv);
        }
    }

    // Step 2: unconditional adds (add-after-delete wins)
    for (int f : op.add_effects) {
        if (f < 0 || f >= num_base_facts_) continue;
        const std::size_t uf = static_cast<std::size_t>(f);
        write_var(out_packed, fact_to_var_[uf], fact_to_val_[uf]);
    }
}

} // namespace autoplan
