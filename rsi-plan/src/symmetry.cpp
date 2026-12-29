#include "symmetry.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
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

inline std::uint64_t splitmix64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline std::uint64_t mix64(std::uint64_t h, std::uint64_t v) noexcept {
    return splitmix64(h ^ (v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2)));
}

inline std::uint64_t hash_int_span(const int* data, std::size_t len) noexcept {
    std::uint64_t h = splitmix64(static_cast<std::uint64_t>(len));
    for (std::size_t i = 0; i < len; ++i) {
        h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(data[i])));
    }
    return h;
}

inline std::uint64_t normalize_cost_bits(double cost) noexcept {
    const double c = (cost == 0.0) ? 0.0 : cost;
    return std::bit_cast<std::uint64_t>(c);
}

inline std::size_t next_pow2(std::size_t n) noexcept {
    std::size_t p = 16;
    while (p < n) p <<= 1;
    return p;
}

struct UncondEntry {
    int obj = 0;
    int role = 0;
    int pred = 0;
    int pos = 0;

    bool operator<(const UncondEntry& other) const noexcept {
        return std::tie(obj, role, pred, pos) <
               std::tie(other.obj, other.role, other.pred, other.pos);
    }
};

struct CeEntry {
    int obj = 0;
    int ce_idx = 0;
    int role = 0;
    int pred = 0;
    int pos = 0;

    bool operator<(const CeEntry& other) const noexcept {
        return std::tie(obj, ce_idx, role, pred, pos) <
               std::tie(other.obj, other.ce_idx, other.role, other.pred, other.pos);
    }
};

struct GoalSig {
    int is_neg = 0;
    int pred = 0;
    int pos = 0;

    bool operator==(const GoalSig& other) const noexcept = default;
    bool operator<(const GoalSig& other) const noexcept {
        return std::tie(is_neg, pred, pos) < std::tie(other.is_neg, other.pred, other.pos);
    }
};

template <typename MapFn>
void append_sorted_unique_facts(const std::vector<int>& src,
                                MapFn&& map_fact,
                                std::vector<int>& scratch,
                                std::vector<int>& out) {
    scratch.clear();
    scratch.reserve(src.size());
    for (int f : src) {
        scratch.push_back(map_fact(f));
    }
    std::sort(scratch.begin(), scratch.end());
    scratch.erase(std::unique(scratch.begin(), scratch.end()), scratch.end());
    out.push_back(static_cast<int>(scratch.size()));
    out.insert(out.end(), scratch.begin(), scratch.end());
}

void append_sorted_unique_vec(const std::vector<int>& vec, std::vector<int>& out) {
    out.push_back(static_cast<int>(vec.size()));
    out.insert(out.end(), vec.begin(), vec.end());
}

} // namespace

std::uint64_t TaskSymmetry::FactKeyHash::hash_key(
    int pred_id, const int* args, std::size_t arity) const noexcept {
    std::uint64_t h = splitmix64(static_cast<std::uint64_t>(static_cast<std::uint32_t>(pred_id)));
    h = mix64(h, static_cast<std::uint64_t>(arity));
    for (std::size_t i = 0; i < arity; ++i) {
        h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(args[i])));
    }
    return h;
}

bool TaskSymmetry::FactKeyHash::equal_fact(
    int f, int pred_id, const int* args, std::size_t arity) const noexcept {
    if ((*fact_pred)[static_cast<std::size_t>(f)] != pred_id) return false;
    const std::uint32_t beg = (*fact_args_offsets)[static_cast<std::size_t>(f)];
    const std::uint32_t end = (*fact_args_offsets)[static_cast<std::size_t>(f + 1)];
    if (static_cast<std::size_t>(end - beg) != arity) return false;
    if (arity == 0) return true;
    return std::memcmp((*fact_args_data).data() + beg, args, arity * sizeof(int)) == 0;
}

int TaskSymmetry::lookup_fact(int pred_id, const int* args, std::size_t arity) const noexcept {
    if (fact_hash_table_.empty()) return -1;
    FactKeyHash fkh{&fact_pred_, &fact_args_offsets_, &fact_args_data_};
    const std::uint64_t h = fkh.hash_key(pred_id, args, arity);
    const std::size_t mask = fact_hash_table_.size() - 1;
    std::size_t slot = static_cast<std::size_t>(h) & mask;
    while (fact_hash_table_[slot] != 0) {
        const int cand = fact_hash_table_[slot] - 1;
        if (fact_hashes_[static_cast<std::size_t>(cand)] == h &&
            fkh.equal_fact(cand, pred_id, args, arity)) {
            return cand;
        }
        slot = (slot + 1) & mask;
    }
    return -1;
}

int TaskSymmetry::lookup_canonical_op(const std::vector<int>& norm_op_buf,
                                      std::uint64_t h) const noexcept {
    if (op_hash_table_.empty()) return -1;
    const std::size_t mask = op_hash_table_.size() - 1;
    std::size_t slot = static_cast<std::size_t>(h) & mask;
    const std::size_t len = norm_op_buf.size();
    while (op_hash_table_[slot] != 0) {
        const int rep_id = op_hash_table_[slot] - 1;
        const std::size_t ridx = static_cast<std::size_t>(rep_id);
        if (norm_op_hashes_[ridx] == h &&
            static_cast<std::size_t>(norm_op_lens_[ridx]) == len &&
            std::memcmp(norm_op_pool_.data() + norm_op_offsets_[ridx],
                        norm_op_buf.data(),
                        len * sizeof(int)) == 0) {
            return rep_id;
        }
        slot = (slot + 1) & mask;
    }
    return -1;
}

void TaskSymmetry::release_storage() noexcept {
    active_ = false;
    num_base_facts_ = 0;
    num_objs_ = 0;
    num_sym_objs_ = 0;
    decltype(fact_pred_)().swap(fact_pred_);
    decltype(fact_args_offsets_)().swap(fact_args_offsets_);
    decltype(fact_args_data_)().swap(fact_args_data_);
    decltype(fact_has_sym_obj_)().swap(fact_has_sym_obj_);
    decltype(fact_hash_table_)().swap(fact_hash_table_);
    decltype(fact_hashes_)().swap(fact_hashes_);
    decltype(norm_op_pool_)().swap(norm_op_pool_);
    decltype(norm_op_offsets_)().swap(norm_op_offsets_);
    decltype(norm_op_lens_)().swap(norm_op_lens_);
    decltype(norm_op_hashes_)().swap(norm_op_hashes_);
    decltype(op_hash_table_)().swap(op_hash_table_);
    decltype(classes_)().swap(classes_);
    decltype(class_offsets_)().swap(class_offsets_);
    decltype(sym_to_obj_)().swap(sym_to_obj_);
    decltype(obj_to_sym_idx_)().swap(obj_to_sym_idx_);
    decltype(op_sym_objs_offsets_)().swap(op_sym_objs_offsets_);
    decltype(op_sym_objs_data_)().swap(op_sym_objs_data_);
    decltype(sig_arena_)().swap(sig_arena_);
    decltype(sym_entries_)().swap(sym_entries_);
    decltype(sym_sig_hashes_)().swap(sym_sig_hashes_);
    decltype(class_order_)().swap(class_order_);
    decltype(sym_bucket_id_)().swap(sym_bucket_id_);
    decltype(sym_bucket_rank_)().swap(sym_bucket_rank_);
    decltype(bucket_offsets_)().swap(bucket_offsets_);
    decltype(bucket_objs_)().swap(bucket_objs_);
    decltype(bucket_seen_stamp_)().swap(bucket_seen_stamp_);
    decltype(bucket_next_rank_)().swap(bucket_next_rank_);
    decltype(obj_map_)().swap(obj_map_);
    decltype(obj_map_stamp_)().swap(obj_map_stamp_);
    decltype(scratch_args_)().swap(scratch_args_);
    decltype(scratch_vec_)().swap(scratch_vec_);
    decltype(scratch_norm_op_)().swap(scratch_norm_op_);
    decltype(scratch_ces_)().swap(scratch_ces_);
}

TaskSymmetry::TaskSymmetry(const Task& task,
                           ResourceGuard& guard,
                           double budget_sec,
                           std::size_t min_class_size) {
    if (task.has_axioms() || task.has_extra_conds() ||
        task.num_base_facts <= 0 || task.num_base_facts > 50000 ||
        task.operators.size() > 200000 ||
        task.fact_names.size() < static_cast<std::size_t>(task.num_base_facts)) {
        return;
    }

    const double start_elapsed = guard.elapsed_sec();
    auto exceeded_budget = [&]() -> bool {
        if (budget_sec <= 0.0) return true;
        return (guard.elapsed_sec() - start_elapsed) > budget_sec;
    };

    num_base_facts_ = task.num_base_facts;
    const std::size_t n_base_u = static_cast<std::size_t>(num_base_facts_);
    const int num_ops = static_cast<int>(task.operators.size());

    // 1. Parse base fact names using the exact tokenization convention of fdr.cpp.
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> pred_intern;
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> arg_intern;
    auto intern = [](auto& tbl, std::string_view sv) -> int {
        auto it = tbl.find(sv);
        if (it != tbl.end()) return it->second;
        int id = static_cast<int>(tbl.size());
        tbl.emplace(std::string(sv), id);
        return id;
    };

    fact_pred_.assign(n_base_u, -1);
    fact_args_offsets_.assign(n_base_u + 1, 0U);
    fact_args_data_.reserve(n_base_u * 2ULL);
    fact_hashes_.assign(n_base_u, 0ULL);
    fact_hash_table_.assign(next_pow2(n_base_u * 2ULL), 0);
    FactKeyHash fkh{&fact_pred_, &fact_args_offsets_, &fact_args_data_};

    std::vector<std::vector<int>> obj_to_facts;
    std::vector<int> arg_ids;

    for (int f = 0; f < num_base_facts_; ++f) {
        if ((f & 4095) == 0) {
            guard.check_periodic();
            if (exceeded_budget()) {
                release_storage();
                return;
            }
        }
        const std::size_t uf = static_cast<std::size_t>(f);
        fact_args_offsets_[uf] = static_cast<std::uint32_t>(fact_args_data_.size());

        std::string_view sv(task.fact_names[uf]);
        while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '(')) {
            sv.remove_prefix(1);
        }
        while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == ')')) {
            sv.remove_suffix(1);
        }
        if (sv.empty()) {
            release_storage();
            return;
        }

        auto skip_ws = [&](std::size_t& pos) {
            while (pos < sv.size() && (sv[pos] == ' ' || sv[pos] == '\t')) ++pos;
        };
        auto next_tok = [&](std::size_t& pos) -> std::string_view {
            skip_ws(pos);
            const std::size_t start = pos;
            while (pos < sv.size() && sv[pos] != ' ' && sv[pos] != '\t') ++pos;
            return sv.substr(start, pos - start);
        };

        std::size_t pos = 0;
        const std::string_view pred_tok = next_tok(pos);
        if (pred_tok.empty()) {
            release_storage();
            return;
        }
        const int pred_id = intern(pred_intern, pred_tok);

        arg_ids.clear();
        while (pos < sv.size()) {
            const std::string_view arg_tok = next_tok(pos);
            if (arg_tok.empty()) break;
            arg_ids.push_back(intern(arg_intern, arg_tok));
        }

        const std::uint64_t fh = fkh.hash_key(pred_id, arg_ids.data(), arg_ids.size());
        const std::size_t mask = fact_hash_table_.size() - 1;
        std::size_t slot = static_cast<std::size_t>(fh) & mask;
        while (fact_hash_table_[slot] != 0) {
            const int prev_f = fact_hash_table_[slot] - 1;
            if (fact_hashes_[static_cast<std::size_t>(prev_f)] == fh &&
                fkh.equal_fact(prev_f, pred_id, arg_ids.data(), arg_ids.size())) {
                // Duplicate (pred_id, args[]) key: disable symmetry cleanly.
                release_storage();
                return;
            }
            slot = (slot + 1) & mask;
        }

        fact_pred_[uf] = pred_id;
        fact_args_data_.insert(fact_args_data_.end(), arg_ids.begin(), arg_ids.end());
        fact_args_offsets_[uf + 1] = static_cast<std::uint32_t>(fact_args_data_.size());
        fact_hashes_[uf] = fh;
        fact_hash_table_[slot] = f + 1;

        if (!arg_ids.empty()) {
            for (int obj : arg_ids) {
                const std::size_t uo = static_cast<std::size_t>(obj);
                if (uo >= obj_to_facts.size()) {
                    obj_to_facts.resize(uo + 1);
                }
                if (obj_to_facts[uo].empty() || obj_to_facts[uo].back() != f) {
                    obj_to_facts[uo].push_back(f);
                }
            }
        }
    }

    num_objs_ = static_cast<int>(arg_intern.size());
    if (num_objs_ < 2) {
        release_storage();
        return;
    }
    if (obj_to_facts.size() < static_cast<std::size_t>(num_objs_)) {
        obj_to_facts.resize(static_cast<std::size_t>(num_objs_));
    }

    // Free string intern tables now that parsing is complete.
    decltype(pred_intern)().swap(pred_intern);
    decltype(arg_intern)().swap(arg_intern);

    // 2. Collect goal occurrences & operator incidence across all 4 unconditional vectors
    //    and all 4 vectors of every CondEffect.
    const std::size_t n_objs_u = static_cast<std::size_t>(num_objs_);
    std::vector<std::uint8_t> is_goal_pos(n_base_u, 0U);
    std::vector<std::uint8_t> is_goal_neg(n_base_u, 0U);
    std::vector<std::vector<GoalSig>> obj_goal_sigs(n_objs_u);
    std::vector<std::vector<int>> obj_to_goal_pos_facts(n_objs_u);
    std::vector<std::vector<int>> obj_to_goal_neg_facts(n_objs_u);

    for (int f : task.goal_pos) {
        if (f < 0 || f >= num_base_facts_) {
            release_storage();
            return;
        }
        const std::size_t uf = static_cast<std::size_t>(f);
        if (is_goal_pos[uf]) continue;
        is_goal_pos[uf] = 1U;
        const int pred_id = fact_pred_[uf];
        const std::uint32_t beg = fact_args_offsets_[uf];
        const std::uint32_t end = fact_args_offsets_[uf + 1];
        for (std::uint32_t p = beg; p < end; ++p) {
            const int obj = fact_args_data_[p];
            const std::size_t uo = static_cast<std::size_t>(obj);
            obj_goal_sigs[uo].push_back(GoalSig{0, pred_id, static_cast<int>(p - beg)});
            if (obj_to_goal_pos_facts[uo].empty() || obj_to_goal_pos_facts[uo].back() != f) {
                obj_to_goal_pos_facts[uo].push_back(f);
            }
        }
    }
    for (int f : task.goal_neg) {
        if (f < 0 || f >= num_base_facts_) {
            release_storage();
            return;
        }
        const std::size_t uf = static_cast<std::size_t>(f);
        if (is_goal_neg[uf]) continue;
        is_goal_neg[uf] = 1U;
        const int pred_id = fact_pred_[uf];
        const std::uint32_t beg = fact_args_offsets_[uf];
        const std::uint32_t end = fact_args_offsets_[uf + 1];
        for (std::uint32_t p = beg; p < end; ++p) {
            const int obj = fact_args_data_[p];
            const std::size_t uo = static_cast<std::size_t>(obj);
            obj_goal_sigs[uo].push_back(GoalSig{1, pred_id, static_cast<int>(p - beg)});
            if (obj_to_goal_neg_facts[uo].empty() || obj_to_goal_neg_facts[uo].back() != f) {
                obj_to_goal_neg_facts[uo].push_back(f);
            }
        }
    }

    std::vector<std::vector<int>> obj_to_ops(n_objs_u);
    std::vector<std::vector<std::uint64_t>> obj_op_sigs(n_objs_u);
    std::vector<UncondEntry> uncond_entries;
    std::vector<CeEntry> ce_entries;
    std::vector<std::uint64_t> ce_hashes;

    for (int op_id = 0; op_id < num_ops; ++op_id) {
        if ((op_id & 2047) == 0) {
            guard.check_periodic();
            if (exceeded_budget()) {
                release_storage();
                return;
            }
        }

        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        if (!std::isfinite(op.cost)) {
            release_storage();
            return;
        }

        uncond_entries.clear();
        ce_entries.clear();

        auto scan_uncond = [&](const std::vector<int>& vec, int role) -> bool {
            for (int f : vec) {
                if (f < 0 || f >= num_base_facts_) return false;
                const std::size_t uf = static_cast<std::size_t>(f);
                const int pred_id = fact_pred_[uf];
                const std::uint32_t beg = fact_args_offsets_[uf];
                const std::uint32_t end = fact_args_offsets_[uf + 1];
                for (std::uint32_t p = beg; p < end; ++p) {
                    uncond_entries.push_back(
                        UncondEntry{fact_args_data_[p], role, pred_id, static_cast<int>(p - beg)});
                }
            }
            return true;
        };

        if (!scan_uncond(op.pos_pre, 0) ||
            !scan_uncond(op.neg_pre, 1) ||
            !scan_uncond(op.add_effects, 2) ||
            !scan_uncond(op.del_effects, 3)) {
            release_storage();
            return;
        }

        for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
            const CondEffect& ce = op.cond_effects[ci];
            auto scan_ce = [&](const std::vector<int>& vec, int role) -> bool {
                for (int f : vec) {
                    if (f < 0 || f >= num_base_facts_) return false;
                    const std::size_t uf = static_cast<std::size_t>(f);
                    const int pred_id = fact_pred_[uf];
                    const std::uint32_t beg = fact_args_offsets_[uf];
                    const std::uint32_t end = fact_args_offsets_[uf + 1];
                    for (std::uint32_t p = beg; p < end; ++p) {
                        ce_entries.push_back(CeEntry{fact_args_data_[p],
                                                     static_cast<int>(ci),
                                                     role,
                                                     pred_id,
                                                     static_cast<int>(p - beg)});
                    }
                }
                return true;
            };
            if (!scan_ce(ce.pos_cond, 4) ||
                !scan_ce(ce.neg_cond, 5) ||
                !scan_ce(ce.adds, 6) ||
                !scan_ce(ce.dels, 7)) {
                release_storage();
                return;
            }
        }

        std::sort(uncond_entries.begin(), uncond_entries.end());
        std::sort(ce_entries.begin(), ce_entries.end());

        const std::uint64_t cbits = normalize_cost_bits(op.cost);
        const std::uint64_t op_base_h =
            mix64(splitmix64(cbits), static_cast<std::uint64_t>(op.cond_effects.size()));

        std::size_t ui = 0;
        std::size_t ci = 0;
        while (ui < uncond_entries.size() || ci < ce_entries.size()) {
            int cur_obj = 0;
            if (ui < uncond_entries.size() && ci < ce_entries.size()) {
                cur_obj = std::min(uncond_entries[ui].obj, ce_entries[ci].obj);
            } else if (ui < uncond_entries.size()) {
                cur_obj = uncond_entries[ui].obj;
            } else {
                cur_obj = ce_entries[ci].obj;
            }

            std::uint64_t sig_h = op_base_h;
            while (ui < uncond_entries.size() && uncond_entries[ui].obj == cur_obj) {
                const UncondEntry& e = uncond_entries[ui++];
                sig_h = mix64(sig_h, static_cast<std::uint64_t>(e.role));
                sig_h = mix64(sig_h, static_cast<std::uint64_t>(e.pred));
                sig_h = mix64(sig_h, static_cast<std::uint64_t>(e.pos));
            }

            ce_hashes.clear();
            while (ci < ce_entries.size() && ce_entries[ci].obj == cur_obj) {
                const int cur_ce = ce_entries[ci].ce_idx;
                std::uint64_t ch = 0x9e3779b97f4a7c15ULL;
                while (ci < ce_entries.size() &&
                       ce_entries[ci].obj == cur_obj &&
                       ce_entries[ci].ce_idx == cur_ce) {
                    const CeEntry& e = ce_entries[ci++];
                    ch = mix64(ch, static_cast<std::uint64_t>(e.role));
                    ch = mix64(ch, static_cast<std::uint64_t>(e.pred));
                    ch = mix64(ch, static_cast<std::uint64_t>(e.pos));
                }
                ce_hashes.push_back(ch);
            }
            if (!ce_hashes.empty()) {
                std::sort(ce_hashes.begin(), ce_hashes.end());
                sig_h = mix64(sig_h, static_cast<std::uint64_t>(ce_hashes.size()));
                for (std::uint64_t ch : ce_hashes) {
                    sig_h = mix64(sig_h, ch);
                }
            }

            const std::size_t uo = static_cast<std::size_t>(cur_obj);
            obj_to_ops[uo].push_back(op_id);
            obj_op_sigs[uo].push_back(sig_h);
        }
    }

    // 3. Partition objects by initial color and early-exit BEFORE allocating canonical op map
    //    if all color classes have size < 2.
    std::vector<std::uint64_t> obj_color_hash(n_objs_u, 0ULL);
    std::vector<int> obj_order(n_objs_u);
    for (int o = 0; o < num_objs_; ++o) {
        const std::size_t uo = static_cast<std::size_t>(o);
        obj_order[uo] = o;
        std::sort(obj_goal_sigs[uo].begin(), obj_goal_sigs[uo].end());
        std::sort(obj_op_sigs[uo].begin(), obj_op_sigs[uo].end());
        std::uint64_t ch = splitmix64(obj_goal_sigs[uo].size());
        for (const GoalSig& gs : obj_goal_sigs[uo]) {
            ch = mix64(ch, static_cast<std::uint64_t>(gs.is_neg));
            ch = mix64(ch, static_cast<std::uint64_t>(gs.pred));
            ch = mix64(ch, static_cast<std::uint64_t>(gs.pos));
        }
        ch = mix64(ch, obj_op_sigs[uo].size());
        for (std::uint64_t osig : obj_op_sigs[uo]) {
            ch = mix64(ch, osig);
        }
        obj_color_hash[uo] = ch;
    }

    auto same_color = [&](int a, int b) -> bool {
        const std::size_t ua = static_cast<std::size_t>(a);
        const std::size_t ub = static_cast<std::size_t>(b);
        return obj_color_hash[ua] == obj_color_hash[ub] &&
               obj_goal_sigs[ua] == obj_goal_sigs[ub] &&
               obj_op_sigs[ua] == obj_op_sigs[ub];
    };

    std::sort(obj_order.begin(), obj_order.end(), [&](int a, int b) {
        const std::size_t ua = static_cast<std::size_t>(a);
        const std::size_t ub = static_cast<std::size_t>(b);
        if (obj_color_hash[ua] != obj_color_hash[ub]) {
            return obj_color_hash[ua] < obj_color_hash[ub];
        }
        if (obj_goal_sigs[ua] != obj_goal_sigs[ub]) {
            return obj_goal_sigs[ua] < obj_goal_sigs[ub];
        }
        if (obj_op_sigs[ua] != obj_op_sigs[ub]) {
            return obj_op_sigs[ua] < obj_op_sigs[ub];
        }
        return a < b;
    });

    std::vector<std::vector<int>> cand_classes;
    for (std::size_t i = 0; i < obj_order.size();) {
        std::size_t j = i + 1;
        while (j < obj_order.size() && same_color(obj_order[i], obj_order[j])) {
            ++j;
        }
        if (j - i >= 2) {
            cand_classes.emplace_back(obj_order.begin() + static_cast<std::ptrdiff_t>(i),
                                      obj_order.begin() + static_cast<std::ptrdiff_t>(j));
            std::sort(cand_classes.back().begin(), cand_classes.back().end());
        }
        i = j;
    }

    if (cand_classes.empty()) {
        release_storage();
        return;
    }

    // Free color construction vectors before building canonical normalized operator map.
    decltype(obj_goal_sigs)().swap(obj_goal_sigs);
    decltype(obj_op_sigs)().swap(obj_op_sigs);
    decltype(obj_color_hash)().swap(obj_color_hash);
    decltype(obj_order)().swap(obj_order);
    decltype(uncond_entries)().swap(uncond_entries);
    decltype(ce_entries)().swap(ce_entries);
    decltype(ce_hashes)().swap(ce_hashes);

    // 4. Build canonical normalized operator hash map (normalized_op -> rep_op_id).
    const std::size_t n_ops_u = static_cast<std::size_t>(num_ops);
    norm_op_offsets_.assign(n_ops_u, 0U);
    norm_op_lens_.assign(n_ops_u, 0U);
    norm_op_hashes_.assign(n_ops_u, 0ULL);
    op_hash_table_.assign(next_pow2(std::max<std::size_t>(8, n_ops_u) * 2ULL), 0);
    norm_op_pool_.reserve(n_ops_u * 12ULL);

    auto encode_op = [&](const GroundOperator& op, auto&& map_fact) {
        scratch_norm_op_.clear();
        const std::uint64_t cbits = normalize_cost_bits(op.cost);
        scratch_norm_op_.push_back(static_cast<int>(cbits & 0xFFFFFFFFULL));
        scratch_norm_op_.push_back(static_cast<int>(cbits >> 32));

        append_sorted_unique_facts(op.pos_pre, map_fact, scratch_vec_, scratch_norm_op_);
        append_sorted_unique_facts(op.neg_pre, map_fact, scratch_vec_, scratch_norm_op_);
        append_sorted_unique_facts(op.add_effects, map_fact, scratch_vec_, scratch_norm_op_);
        append_sorted_unique_facts(op.del_effects, map_fact, scratch_vec_, scratch_norm_op_);

        scratch_norm_op_.push_back(static_cast<int>(op.cond_effects.size()));
        if (!op.cond_effects.empty()) {
            scratch_ces_.resize(op.cond_effects.size());
            for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                const CondEffect& ce = op.cond_effects[ci];
                ScratchCE& dst = scratch_ces_[ci];
                auto fill_vec = [&](const std::vector<int>& src, std::vector<int>& out_v) {
                    out_v.clear();
                    out_v.reserve(src.size());
                    for (int f : src) out_v.push_back(map_fact(f));
                    std::sort(out_v.begin(), out_v.end());
                    out_v.erase(std::unique(out_v.begin(), out_v.end()), out_v.end());
                };
                fill_vec(ce.pos_cond, dst.pos_cond);
                fill_vec(ce.neg_cond, dst.neg_cond);
                fill_vec(ce.adds, dst.adds);
                fill_vec(ce.dels, dst.dels);
            }
            std::sort(scratch_ces_.begin(), scratch_ces_.end());
            for (const ScratchCE& sce : scratch_ces_) {
                append_sorted_unique_vec(sce.pos_cond, scratch_norm_op_);
                append_sorted_unique_vec(sce.neg_cond, scratch_norm_op_);
                append_sorted_unique_vec(sce.adds, scratch_norm_op_);
                append_sorted_unique_vec(sce.dels, scratch_norm_op_);
            }
        }
    };

    const std::size_t op_mask = op_hash_table_.size() - 1;
    for (int op_id = 0; op_id < num_ops; ++op_id) {
        if ((op_id & 1023) == 0) {
            guard.check_periodic();
            if (exceeded_budget()) {
                release_storage();
                return;
            }
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        encode_op(op, [](int f) noexcept { return f; });
        const std::uint64_t h =
            hash_int_span(scratch_norm_op_.data(), scratch_norm_op_.size());
        const std::size_t len = scratch_norm_op_.size();

        std::size_t slot = static_cast<std::size_t>(h) & op_mask;
        int existing = -1;
        while (op_hash_table_[slot] != 0) {
            const int rep_id = op_hash_table_[slot] - 1;
            const std::size_t ridx = static_cast<std::size_t>(rep_id);
            if (norm_op_hashes_[ridx] == h &&
                static_cast<std::size_t>(norm_op_lens_[ridx]) == len &&
                std::memcmp(norm_op_pool_.data() + norm_op_offsets_[ridx],
                            scratch_norm_op_.data(),
                            len * sizeof(int)) == 0) {
                existing = rep_id;
                break;
            }
            slot = (slot + 1) & op_mask;
        }

        const std::size_t oidx = static_cast<std::size_t>(op_id);
        if (existing >= 0) {
            const std::size_t ridx = static_cast<std::size_t>(existing);
            norm_op_offsets_[oidx] = norm_op_offsets_[ridx];
            norm_op_lens_[oidx] = norm_op_lens_[ridx];
            norm_op_hashes_[oidx] = h;
        } else {
            norm_op_offsets_[oidx] = static_cast<std::uint32_t>(norm_op_pool_.size());
            norm_op_lens_[oidx] = static_cast<std::uint32_t>(len);
            norm_op_hashes_[oidx] = h;
            norm_op_pool_.insert(norm_op_pool_.end(),
                                 scratch_norm_op_.begin(),
                                 scratch_norm_op_.end());
            op_hash_table_[slot] = op_id + 1;
        }
    }

    // 5. Restricted pairwise involution verification o_0 <-> o_i.
    std::vector<int> fact_swap_map(n_base_u, -1);
    std::vector<int> fact_swap_stamp(n_base_u, 0);
    int cur_swap_stamp = 0;

    auto apply_sigma_fact = [&](int f) noexcept -> int {
        const std::size_t uf = static_cast<std::size_t>(f);
        return (fact_swap_stamp[uf] == cur_swap_stamp) ? fact_swap_map[uf] : f;
    };

    bool budget_hit = exceeded_budget();
    std::vector<int> remaining;
    std::vector<int> verified;
    std::vector<int> failed;

    for (auto& cand : cand_classes) {
        if (budget_hit) break;
        remaining.swap(cand);
        while (remaining.size() >= 2 && !budget_hit) {
            const int o0 = remaining[0];
            const std::size_t uo0 = static_cast<std::size_t>(o0);
            verified.clear();
            failed.clear();
            verified.push_back(o0);

            for (std::size_t idx = 1; idx < remaining.size(); ++idx) {
                guard.check_periodic();
                if (exceeded_budget()) {
                    budget_hit = true;
                    break;
                }

                const int oi = remaining[idx];
                const std::size_t uoi = static_cast<std::size_t>(oi);
                ++cur_swap_stamp;

                bool ok = true;
                auto map_facts_for_obj = [&](const std::vector<int>& flist) -> bool {
                    for (int f : flist) {
                        const std::size_t uf = static_cast<std::size_t>(f);
                        if (fact_swap_stamp[uf] == cur_swap_stamp) continue;
                        const std::uint32_t beg = fact_args_offsets_[uf];
                        const std::uint32_t end = fact_args_offsets_[uf + 1];
                        scratch_args_.clear();
                        scratch_args_.reserve(end - beg);
                        for (std::uint32_t p = beg; p < end; ++p) {
                            const int a = fact_args_data_[p];
                            if (a == o0) scratch_args_.push_back(oi);
                            else if (a == oi) scratch_args_.push_back(o0);
                            else scratch_args_.push_back(a);
                        }
                        const int sf = lookup_fact(
                            fact_pred_[uf], scratch_args_.data(), scratch_args_.size());
                        if (sf < 0) return false;
                        fact_swap_map[uf] = sf;
                        fact_swap_stamp[uf] = cur_swap_stamp;
                    }
                    return true;
                };

                if (!map_facts_for_obj(obj_to_facts[uo0]) ||
                    !map_facts_for_obj(obj_to_facts[uoi])) {
                    ok = false;
                }

                if (ok) {
                    for (int f : obj_to_goal_pos_facts[uo0]) {
                        if (!is_goal_pos[static_cast<std::size_t>(apply_sigma_fact(f))]) {
                            ok = false;
                            break;
                        }
                    }
                }
                if (ok) {
                    for (int f : obj_to_goal_pos_facts[uoi]) {
                        if (!is_goal_pos[static_cast<std::size_t>(apply_sigma_fact(f))]) {
                            ok = false;
                            break;
                        }
                    }
                }
                if (ok) {
                    for (int f : obj_to_goal_neg_facts[uo0]) {
                        if (!is_goal_neg[static_cast<std::size_t>(apply_sigma_fact(f))]) {
                            ok = false;
                            break;
                        }
                    }
                }
                if (ok) {
                    for (int f : obj_to_goal_neg_facts[uoi]) {
                        if (!is_goal_neg[static_cast<std::size_t>(apply_sigma_fact(f))]) {
                            ok = false;
                            break;
                        }
                    }
                }

                if (ok) {
                    const auto& ops0 = obj_to_ops[uo0];
                    const auto& opsi = obj_to_ops[uoi];
                    std::size_t p0 = 0;
                    std::size_t pi = 0;
                    std::size_t op_checks = 0;
                    while (p0 < ops0.size() || pi < opsi.size()) {
                        if ((++op_checks & 511U) == 0U) {
                            guard.check_periodic();
                            if (exceeded_budget()) {
                                budget_hit = true;
                                break;
                            }
                        }
                        int op_id = 0;
                        if (p0 < ops0.size() && pi < opsi.size()) {
                            if (ops0[p0] == opsi[pi]) {
                                op_id = ops0[p0];
                                ++p0;
                                ++pi;
                            } else if (ops0[p0] < opsi[pi]) {
                                op_id = ops0[p0++];
                            } else {
                                op_id = opsi[pi++];
                            }
                        } else if (p0 < ops0.size()) {
                            op_id = ops0[p0++];
                        } else {
                            op_id = opsi[pi++];
                        }

                        const GroundOperator& op =
                            task.operators[static_cast<std::size_t>(op_id)];
                        encode_op(op, apply_sigma_fact);
                        const std::uint64_t h =
                            hash_int_span(scratch_norm_op_.data(), scratch_norm_op_.size());
                        if (lookup_canonical_op(scratch_norm_op_, h) < 0) {
                            ok = false;
                            break;
                        }
                    }
                }

                if (budget_hit) {
                    break;
                }
                if (ok) {
                    verified.push_back(oi);
                } else {
                    failed.push_back(oi);
                }
            }

            if (verified.size() >= 2) {
                std::sort(verified.begin(), verified.end());
                classes_.push_back(verified);
            }
            if (budget_hit) break;
            remaining.swap(failed);
        }
    }

    std::size_t max_cls = 0;
    for (const auto& cls : classes_) {
        max_cls = std::max(max_cls, cls.size());
    }
    if (classes_.empty() || max_cls < min_class_size) {
        release_storage();
        return;
    }

    // Release construction-only tables.
    decltype(obj_to_facts)().swap(obj_to_facts);
    decltype(obj_to_ops)().swap(obj_to_ops);
    decltype(obj_to_goal_pos_facts)().swap(obj_to_goal_pos_facts);
    decltype(obj_to_goal_neg_facts)().swap(obj_to_goal_neg_facts);
    decltype(is_goal_pos)().swap(is_goal_pos);
    decltype(is_goal_neg)().swap(is_goal_neg);
    decltype(fact_swap_map)().swap(fact_swap_map);
    decltype(fact_swap_stamp)().swap(fact_swap_stamp);

    // 6. Finalize disjoint class indices, fact_has_sym_obj_, and CSR op_sym_objs_.
    obj_to_sym_idx_.assign(n_objs_u, -1);
    class_offsets_.resize(classes_.size() + 1, 0U);
    for (std::size_t k = 0; k < classes_.size(); ++k) {
        class_offsets_[k] = static_cast<std::uint32_t>(sym_to_obj_.size());
        for (int obj : classes_[k]) {
            const int sidx = static_cast<int>(sym_to_obj_.size());
            sym_to_obj_.push_back(obj);
            obj_to_sym_idx_[static_cast<std::size_t>(obj)] = sidx;
        }
    }
    class_offsets_[classes_.size()] = static_cast<std::uint32_t>(sym_to_obj_.size());
    num_sym_objs_ = static_cast<int>(sym_to_obj_.size());

    fact_has_sym_obj_.assign(n_base_u, 0U);
    for (int f = 0; f < num_base_facts_; ++f) {
        const std::size_t uf = static_cast<std::size_t>(f);
        const std::uint32_t beg = fact_args_offsets_[uf];
        const std::uint32_t end = fact_args_offsets_[uf + 1];
        for (std::uint32_t p = beg; p < end; ++p) {
            if (obj_to_sym_idx_[static_cast<std::size_t>(fact_args_data_[p])] >= 0) {
                fact_has_sym_obj_[uf] = 1U;
                break;
            }
        }
    }

    op_sym_objs_offsets_.resize(n_ops_u + 1, 0U);
    for (int op_id = 0; op_id < num_ops; ++op_id) {
        const std::size_t oidx = static_cast<std::size_t>(op_id);
        op_sym_objs_offsets_[oidx] = static_cast<std::uint32_t>(op_sym_objs_data_.size());
        const GroundOperator& op = task.operators[oidx];
        scratch_vec_.clear();

        auto collect_vec = [&](const std::vector<int>& vec) {
            for (int f : vec) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (!fact_has_sym_obj_[uf]) continue;
                const std::uint32_t beg = fact_args_offsets_[uf];
                const std::uint32_t end = fact_args_offsets_[uf + 1];
                for (std::uint32_t p = beg; p < end; ++p) {
                    const int sidx = obj_to_sym_idx_[static_cast<std::size_t>(fact_args_data_[p])];
                    if (sidx >= 0) scratch_vec_.push_back(sidx);
                }
            }
        };

        collect_vec(op.pos_pre);
        collect_vec(op.neg_pre);
        collect_vec(op.add_effects);
        collect_vec(op.del_effects);
        for (const CondEffect& ce : op.cond_effects) {
            collect_vec(ce.pos_cond);
            collect_vec(ce.neg_cond);
            collect_vec(ce.adds);
            collect_vec(ce.dels);
        }

        if (!scratch_vec_.empty()) {
            // Sort ascending by obj_id (sym_to_obj_[sidx]) and deduplicate per op_id.
            std::sort(scratch_vec_.begin(), scratch_vec_.end(), [&](int a, int b) {
                return sym_to_obj_[static_cast<std::size_t>(a)] <
                       sym_to_obj_[static_cast<std::size_t>(b)];
            });
            scratch_vec_.erase(std::unique(scratch_vec_.begin(), scratch_vec_.end()),
                               scratch_vec_.end());
            op_sym_objs_data_.insert(op_sym_objs_data_.end(),
                                     scratch_vec_.begin(),
                                     scratch_vec_.end());
        }
    }
    op_sym_objs_offsets_[n_ops_u] = static_cast<std::uint32_t>(op_sym_objs_data_.size());

    // Pre-allocate runtime scratch buffers.
    const std::size_t n_sym_u = static_cast<std::size_t>(num_sym_objs_);
    sym_entries_.resize(n_sym_u);
    sym_sig_hashes_.assign(n_sym_u, 0ULL);
    class_order_.resize(n_sym_u, 0);
    sym_bucket_id_.assign(n_sym_u, 0);
    sym_bucket_rank_.assign(n_sym_u, 0);
    bucket_offsets_.reserve(n_sym_u + 1);
    bucket_objs_.reserve(n_sym_u);
    bucket_seen_stamp_.assign(n_sym_u, 0);
    bucket_next_rank_.assign(n_sym_u, 0);
    obj_map_.assign(n_objs_u, -1);
    obj_map_stamp_.assign(n_objs_u, 0);
    sig_arena_.reserve(n_sym_u * 8ULL);

    active_ = true;
}

void TaskSymmetry::prune_applicable_ops(const WorkingState& ws,
                                        std::vector<int>& candidate_ops,
                                        std::vector<std::uint64_t>& op_pref_ff_tag,
                                        std::vector<std::uint64_t>& op_pref_lm_tag,
                                        std::vector<std::uint64_t>& op_pref_cea_tag,
                                        std::uint64_t expand_id) {
    if (!active_ || candidate_ops.size() <= 1) return;

    // 1. Scan currently true base facts in ws via std::countr_zero.
    sig_arena_.clear();
    for (int s = 0; s < num_sym_objs_; ++s) {
        sym_entries_[static_cast<std::size_t>(s)].clear();
    }

    const int num_base_words = (num_base_facts_ + 63) / 64;
    const int word_lim = std::min(num_base_words, static_cast<int>(ws.words.size()));
    for (int w = 0; w < word_lim; ++w) {
        std::uint64_t word = ws.words[static_cast<std::size_t>(w)];
        if (w == num_base_words - 1 && (num_base_facts_ & 63) != 0) {
            word &= (1ULL << (num_base_facts_ & 63)) - 1ULL;
        }
        while (word != 0ULL) {
            const int bit = std::countr_zero(word);
            word &= (word - 1ULL);
            const int f = (w << 6) | bit;
            const std::size_t uf = static_cast<std::size_t>(f);
            if (!fact_has_sym_obj_[uf]) continue;

            const int pred_id = fact_pred_[uf];
            const std::uint32_t abeg = fact_args_offsets_[uf];
            const std::uint32_t aend = fact_args_offsets_[uf + 1];
            const std::uint32_t arity = aend - abeg;
            const std::uint32_t entry_len = 2U + arity;

            for (std::uint32_t pos = 0; pos < arity; ++pos) {
                const int obj = fact_args_data_[abeg + pos];
                const int sidx = obj_to_sym_idx_[static_cast<std::size_t>(obj)];
                if (sidx < 0) continue;

                const std::uint32_t off = static_cast<std::uint32_t>(sig_arena_.size());
                sig_arena_.push_back(pred_id);
                sig_arena_.push_back(static_cast<int>(pos));
                for (std::uint32_t j = 0; j < arity; ++j) {
                    const int arg = fact_args_data_[abeg + j];
                    sig_arena_.push_back((arg == obj) ? -1 : arg);
                }
                sym_entries_[static_cast<std::size_t>(sidx)].push_back(SigSlice{off, entry_len});
            }
        }
    }

    // 2. Sort each object's incident true-fact signature vector and hash it.
    auto slice_less = [&](const SigSlice& a, const SigSlice& b) noexcept {
        const std::uint32_t min_len = std::min(a.len, b.len);
        for (std::uint32_t i = 0; i < min_len; ++i) {
            const int va = sig_arena_[a.offset + i];
            const int vb = sig_arena_[b.offset + i];
            if (va != vb) return va < vb;
        }
        return a.len < b.len;
    };

    auto slice_equal = [&](const SigSlice& a, const SigSlice& b) noexcept {
        if (a.len != b.len) return false;
        return std::memcmp(sig_arena_.data() + a.offset,
                           sig_arena_.data() + b.offset,
                           static_cast<std::size_t>(a.len) * sizeof(int)) == 0;
    };

    for (int s = 0; s < num_sym_objs_; ++s) {
        const std::size_t us = static_cast<std::size_t>(s);
        auto& entries = sym_entries_[us];
        if (entries.empty()) {
            sym_sig_hashes_[us] = 0ULL;
            continue;
        }
        if (entries.size() > 1) {
            std::sort(entries.begin(), entries.end(), slice_less);
        }
        std::uint64_t h = splitmix64(entries.size());
        for (const SigSlice& sl : entries) {
            h = mix64(h, sl.len);
            for (std::uint32_t i = 0; i < sl.len; ++i) {
                h = mix64(h, static_cast<std::uint64_t>(
                                 static_cast<std::uint32_t>(sig_arena_[sl.offset + i])));
            }
        }
        sym_sig_hashes_[us] = h;
    }

    // 3. Assign dense state_bucket_id per (class_k, exact_sorted_sig),
    //    including zero-incident-fact objects, sorted ascending by obj_id within each bucket.
    auto sig_equal = [&](int sa, int sb) noexcept {
        const std::size_t usa = static_cast<std::size_t>(sa);
        const std::size_t usb = static_cast<std::size_t>(sb);
        if (sym_sig_hashes_[usa] != sym_sig_hashes_[usb]) return false;
        const auto& ea = sym_entries_[usa];
        const auto& eb = sym_entries_[usb];
        if (ea.size() != eb.size()) return false;
        for (std::size_t i = 0; i < ea.size(); ++i) {
            if (!slice_equal(ea[i], eb[i])) return false;
        }
        return true;
    };

    auto sig_less_order = [&](int sa, int sb) noexcept {
        const std::size_t usa = static_cast<std::size_t>(sa);
        const std::size_t usb = static_cast<std::size_t>(sb);
        if (sym_sig_hashes_[usa] != sym_sig_hashes_[usb]) {
            return sym_sig_hashes_[usa] < sym_sig_hashes_[usb];
        }
        const auto& ea = sym_entries_[usa];
        const auto& eb = sym_entries_[usb];
        if (ea.size() != eb.size()) {
            return ea.size() < eb.size();
        }
        for (std::size_t i = 0; i < ea.size(); ++i) {
            if (!slice_equal(ea[i], eb[i])) {
                return slice_less(ea[i], eb[i]);
            }
        }
        return sym_to_obj_[usa] < sym_to_obj_[usb];
    };

    bucket_offsets_.clear();
    bucket_objs_.clear();
    int num_buckets = 0;
    const std::size_t n_classes = classes_.size();
    for (std::size_t k = 0; k < n_classes; ++k) {
        const std::uint32_t cbeg = class_offsets_[k];
        const std::uint32_t cend = class_offsets_[k + 1];
        for (std::uint32_t i = cbeg; i < cend; ++i) {
            class_order_[i] = static_cast<int>(i);
        }
        std::sort(class_order_.begin() + static_cast<std::ptrdiff_t>(cbeg),
                  class_order_.begin() + static_cast<std::ptrdiff_t>(cend),
                  sig_less_order);

        int rank = 0;
        for (std::uint32_t i = cbeg; i < cend; ++i) {
            const int sidx = class_order_[i];
            if (i == cbeg || !sig_equal(class_order_[i - 1], sidx)) {
                bucket_offsets_.push_back(static_cast<std::uint32_t>(bucket_objs_.size()));
                ++num_buckets;
                rank = 0;
            }
            const std::size_t us = static_cast<std::size_t>(sidx);
            sym_bucket_id_[us] = num_buckets - 1;
            sym_bucket_rank_[us] = rank++;
            bucket_objs_.push_back(sym_to_obj_[us]);
        }
    }
    bucket_offsets_.push_back(static_cast<std::uint32_t>(bucket_objs_.size()));

    // 4. Filter candidate_ops: keep canonical reps; transfer preferred tags from discarded ops.
    auto next_op_stamp = [&]() noexcept {
        if (op_stamp_ == std::numeric_limits<int>::max()) {
            std::fill(bucket_seen_stamp_.begin(), bucket_seen_stamp_.end(), 0);
            op_stamp_ = 1;
        } else {
            ++op_stamp_;
        }
    };
    auto next_remap_stamp = [&]() noexcept {
        if (remap_stamp_ == std::numeric_limits<int>::max()) {
            std::fill(obj_map_stamp_.begin(), obj_map_stamp_.end(), 0);
            remap_stamp_ = 1;
        } else {
            ++remap_stamp_;
        }
    };

    auto map_fact_runtime = [&](int f) noexcept -> int {
        const std::size_t uf = static_cast<std::size_t>(f);
        if (!fact_has_sym_obj_[uf]) return f;
        const std::uint32_t abeg = fact_args_offsets_[uf];
        const std::uint32_t aend = fact_args_offsets_[uf + 1];
        bool changed = false;
        scratch_args_.clear();
        scratch_args_.reserve(aend - abeg);
        for (std::uint32_t p = abeg; p < aend; ++p) {
            const int orig = fact_args_data_[p];
            if (obj_map_stamp_[static_cast<std::size_t>(orig)] == remap_stamp_) {
                const int mapped = obj_map_[static_cast<std::size_t>(orig)];
                if (mapped != orig) changed = true;
                scratch_args_.push_back(mapped);
            } else {
                scratch_args_.push_back(orig);
            }
        }
        if (!changed) return f;
        return lookup_fact(fact_pred_[uf], scratch_args_.data(), scratch_args_.size());
    };

    std::size_t write_idx = 0;
    for (std::size_t ci = 0; ci < candidate_ops.size(); ++ci) {
        const int op_id = candidate_ops[ci];
        const std::size_t oidx = static_cast<std::size_t>(op_id);
        const std::uint32_t sbeg = op_sym_objs_offsets_[oidx];
        const std::uint32_t send = op_sym_objs_offsets_[oidx + 1];

        bool is_canonical = true;
        if (sbeg < send) {
            next_op_stamp();
            for (std::uint32_t i = sbeg; i < send; ++i) {
                const std::size_t us = static_cast<std::size_t>(op_sym_objs_data_[i]);
                const std::size_t b = static_cast<std::size_t>(sym_bucket_id_[us]);
                const int exp_rank =
                    (bucket_seen_stamp_[b] == op_stamp_) ? bucket_next_rank_[b] : 0;
                bucket_seen_stamp_[b] = op_stamp_;
                if (sym_bucket_rank_[us] != exp_rank) {
                    is_canonical = false;
                    break;
                }
                bucket_next_rank_[b] = exp_rank + 1;
            }
        }

        if (is_canonical) {
            candidate_ops[write_idx++] = op_id;
            continue;
        }

        // Non-canonical operator: only perform mapping if it holds a preferred mark.
        const bool is_pref_ff =
            (oidx < op_pref_ff_tag.size() && op_pref_ff_tag[oidx] == expand_id);
        const bool is_pref_lm =
            (oidx < op_pref_lm_tag.size() && op_pref_lm_tag[oidx] == expand_id);
        const bool is_pref_cea =
            (oidx < op_pref_cea_tag.size() && op_pref_cea_tag[oidx] == expand_id);
        if (!is_pref_ff && !is_pref_lm && !is_pref_cea) {
            continue;
        }

        next_op_stamp();
        next_remap_stamp();
        for (std::uint32_t i = sbeg; i < send; ++i) {
            const std::size_t us = static_cast<std::size_t>(op_sym_objs_data_[i]);
            const std::size_t b = static_cast<std::size_t>(sym_bucket_id_[us]);
            const int r_idx =
                (bucket_seen_stamp_[b] == op_stamp_) ? bucket_next_rank_[b] : 0;
            bucket_seen_stamp_[b] = op_stamp_;
            bucket_next_rank_[b] = r_idx + 1;
            const int orig_obj = sym_to_obj_[us];
            const int target_obj =
                bucket_objs_[bucket_offsets_[b] + static_cast<std::uint32_t>(r_idx)];
            obj_map_[static_cast<std::size_t>(orig_obj)] = target_obj;
            obj_map_stamp_[static_cast<std::size_t>(orig_obj)] = remap_stamp_;
        }

        // Decode op from norm_op_pool_, remap facts, re-normalize, and look up canonical rep_op_id.
        const int* src = norm_op_pool_.data() + norm_op_offsets_[oidx];
        std::size_t pos = 0;
        scratch_norm_op_.clear();
        scratch_norm_op_.push_back(src[pos++]); // cost_lo
        scratch_norm_op_.push_back(src[pos++]); // cost_hi

        bool map_ok = true;
        auto remap_vec = [&](std::vector<int>& dst) -> bool {
            const int len = src[pos++];
            dst.clear();
            dst.reserve(static_cast<std::size_t>(len));
            for (int j = 0; j < len; ++j) {
                const int mf = map_fact_runtime(src[pos++]);
                if (mf < 0) return false;
                dst.push_back(mf);
            }
            std::sort(dst.begin(), dst.end());
            dst.erase(std::unique(dst.begin(), dst.end()), dst.end());
            return true;
        };

        for (int v = 0; v < 4; ++v) {
            if (!remap_vec(scratch_vec_)) {
                map_ok = false;
                break;
            }
            append_sorted_unique_vec(scratch_vec_, scratch_norm_op_);
        }
        if (!map_ok) continue;

        const int ce_count = src[pos++];
        scratch_norm_op_.push_back(ce_count);
        if (ce_count > 0) {
            scratch_ces_.resize(static_cast<std::size_t>(ce_count));
            for (int c = 0; c < ce_count; ++c) {
                ScratchCE& dst = scratch_ces_[static_cast<std::size_t>(c)];
                if (!remap_vec(dst.pos_cond) ||
                    !remap_vec(dst.neg_cond) ||
                    !remap_vec(dst.adds) ||
                    !remap_vec(dst.dels)) {
                    map_ok = false;
                    break;
                }
            }
            if (!map_ok) continue;
            std::sort(scratch_ces_.begin(), scratch_ces_.end());
            for (const ScratchCE& sce : scratch_ces_) {
                append_sorted_unique_vec(sce.pos_cond, scratch_norm_op_);
                append_sorted_unique_vec(sce.neg_cond, scratch_norm_op_);
                append_sorted_unique_vec(sce.adds, scratch_norm_op_);
                append_sorted_unique_vec(sce.dels, scratch_norm_op_);
            }
        }

        const std::uint64_t h =
            hash_int_span(scratch_norm_op_.data(), scratch_norm_op_.size());
        const int rep_op_id = lookup_canonical_op(scratch_norm_op_, h);
        if (rep_op_id >= 0) {
            const std::size_t ridx = static_cast<std::size_t>(rep_op_id);
            if (is_pref_ff && ridx < op_pref_ff_tag.size()) {
                op_pref_ff_tag[ridx] = expand_id;
            }
            if (is_pref_lm && ridx < op_pref_lm_tag.size()) {
                op_pref_lm_tag[ridx] = expand_id;
            }
            if (is_pref_cea && ridx < op_pref_cea_tag.size()) {
                op_pref_cea_tag[ridx] = expand_id;
            }
        }
    }

    candidate_ops.resize(write_idx);
}

} // namespace autoplan
