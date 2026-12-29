#include "orbit_symmetry.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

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

inline std::size_t next_pow2(std::size_t n) noexcept {
    std::size_t p = 16;
    while (p < n) p <<= 1;
    return p;
}

inline std::uint64_t hash_fact_key(int pred_id, const int* args, std::size_t arity) noexcept {
    std::uint64_t h = splitmix64(static_cast<std::uint64_t>(static_cast<std::uint32_t>(pred_id)));
    h = mix64(h, static_cast<std::uint64_t>(arity));
    for (std::size_t i = 0; i < arity; ++i) {
        h = mix64(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(args[i])));
    }
    return h;
}

inline bool equal_fact_key(int f,
                           int pred_id,
                           const int* args,
                           std::size_t arity,
                           const std::vector<int>& fact_pred,
                           const std::vector<std::uint32_t>& fact_args_offsets,
                           const std::vector<int>& fact_args_data) noexcept {
    const std::size_t uf = static_cast<std::size_t>(f);
    if (fact_pred[uf] != pred_id) return false;
    const std::uint32_t beg = fact_args_offsets[uf];
    const std::uint32_t end = fact_args_offsets[uf + 1];
    if (static_cast<std::size_t>(end - beg) != arity) return false;
    if (arity == 0) return true;
    return std::memcmp(fact_args_data.data() + beg, args, arity * sizeof(int)) == 0;
}

constexpr std::uint64_t kSelfToken = 0xFFFFFFFF00000001ULL;
constexpr std::uint64_t kColTagBit = 0x8000000000000000ULL;
constexpr std::uint64_t kHash2Salt = 0x9e3779b97f4a7c15ULL;

} // namespace

int OrbitSymmetry::lookup_multi_fact(int pred_id,
                                     const int* args,
                                     std::size_t arity) const noexcept {
    if (multi_hash_table_.empty()) return -1;
    const std::uint64_t h = hash_fact_key(pred_id, args, arity);
    const std::size_t mask = multi_hash_table_.size() - 1ULL;
    std::size_t slot = static_cast<std::size_t>(h) & mask;
    while (multi_hash_table_[slot] != 0) {
        const int cand = multi_hash_table_[slot] - 1;
        if (fact_hashes_[static_cast<std::size_t>(cand)] == h &&
            equal_fact_key(cand, pred_id, args, arity,
                           fact_pred_, fact_args_offsets_, fact_args_data_)) {
            return cand;
        }
        slot = (slot + 1ULL) & mask;
    }
    return -1;
}

void OrbitSymmetry::release_storage() noexcept {
    active_ = false;
    num_base_facts_ = 0;
    num_objs_ = 0;
    num_sym_objs_ = 0;
    num_classes_ = 0;
    decltype(var_word_idx_)().swap(var_word_idx_);
    decltype(var_bit_shift_)().swap(var_bit_shift_);
    decltype(var_mask_)().swap(var_mask_);
    decltype(word_var_offsets_)().swap(word_var_offsets_);
    decltype(word_vars_)().swap(word_vars_);
    decltype(word_all_1bit_)().swap(word_all_1bit_);
    decltype(word_used_mask_)().swap(word_used_mask_);
    decltype(sym_dirty_words_)().swap(sym_dirty_words_);
    decltype(sym_bin_words_)().swap(sym_bin_words_);
    decltype(sym_mv_vars_)().swap(sym_mv_vars_);
    decltype(mv_var_facts_)().swap(mv_var_facts_);
    decltype(fact_writes_)().swap(fact_writes_);
    decltype(class_offsets_)().swap(class_offsets_);
    decltype(sym_to_obj_)().swap(sym_to_obj_);
    decltype(sym_class_)().swap(sym_class_);
    decltype(obj_to_sym_idx_)().swap(obj_to_sym_idx_);
    decltype(fact_kind_)().swap(fact_kind_);
    decltype(fact_single_sym_)().swap(fact_single_sym_);
    decltype(fact_tmpl_base_)().swap(fact_tmpl_base_);
    decltype(tmpl_facts_)().swap(tmpl_facts_);
    decltype(fact_h1_)().swap(fact_h1_);
    decltype(fact_h2_)().swap(fact_h2_);
    decltype(fact_pred_)().swap(fact_pred_);
    decltype(fact_base_ph_)().swap(fact_base_ph_);
    decltype(fact_args_offsets_)().swap(fact_args_offsets_);
    decltype(fact_args_data_)().swap(fact_args_data_);
    decltype(fact_hashes_)().swap(fact_hashes_);
    decltype(multi_hash_table_)().swap(multi_hash_table_);
    decltype(active_sym_facts_)().swap(active_sym_facts_);
    decltype(active_multi_facts_)().swap(active_multi_facts_);
    decltype(base_sum_)().swap(base_sum_);
    decltype(base_xor_)().swap(base_xor_);
    decltype(sig_sum_)().swap(sig_sum_);
    decltype(sig_xor_)().swap(sig_xor_);
    decltype(sym_col_)().swap(sym_col_);
    decltype(sym_next_col_)().swap(sym_next_col_);
    decltype(class_order_)().swap(class_order_);
    decltype(sym_pi_local_)().swap(sym_pi_local_);
    decltype(obj_pi_)().swap(obj_pi_);
    decltype(multi_touched_stamp_)().swap(multi_touched_stamp_);
    decltype(scratch_args_)().swap(scratch_args_);
}

OrbitSymmetry::OrbitSymmetry(const Task& task,
                             const FDREncoder& fdr,
                             const TaskSymmetry& sym,
                             ResourceGuard& guard)
    : fdr_(&fdr), words_per_state_(std::max(1, fdr.words_per_state())) {
    // Cost-benefit gate (power-of-2 / single-cache-line complexity bounds): orbit canonicalization
    // duplicates the state arena and scans packed words on every novel child, so only activate on
    // compact states fitting in one 64-byte cache line (<= 8 words, <= 256 FDR vars).
    if (task.has_axioms() || task.has_extra_conds() ||
        task.num_base_facts <= 0 || task.num_base_facts > 50000 ||
        fdr.num_vars() <= 0 || fdr.num_vars() > 256 ||
        fdr.words_per_state() <= 0 || fdr.words_per_state() > 8 ||
        fdr.num_base_facts() != task.num_base_facts ||
        task.fact_names.size() < static_cast<std::size_t>(task.num_base_facts)) {
        return;
    }

    const double start_elapsed = guard.elapsed_sec();
    const double ctor_budget_sec = 0.15;
    auto exceeded_budget = [&]() -> bool {
        return (guard.elapsed_sec() - start_elapsed) > ctor_budget_sec;
    };

    // 1. Obtain verified object symmetry classes (reuse `sym` if active; otherwise discover
    //    size >= 2 symmetry classes via TaskSymmetry within a strict budget).
    std::optional<TaskSymmetry> local_sym;
    const TaskSymmetry* use_sym = &sym;
    if (!sym.is_active() || sym.classes().empty()) {
        if (task.num_base_facts <= 20000 && task.operators.size() <= 150000) {
            local_sym.emplace(task, guard, 0.08, 2);
            if (local_sym->is_active() && !local_sym->classes().empty()) {
                use_sym = &(*local_sym);
            }
        }
    }
    if (!use_sym->is_active() || use_sym->classes().empty() || exceeded_budget()) {
        return;
    }

    const auto& raw_classes = use_sym->classes();
    num_base_facts_ = task.num_base_facts;
    const std::size_t n_base_u = static_cast<std::size_t>(num_base_facts_);
    const int num_vars = fdr.num_vars();

    // 2. Parse base fact names using the EXACT deterministic tokenization & interning order
    //    of TaskSymmetry so object IDs match `use_sym->classes()` 1-to-1.
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> pred_intern;
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> arg_intern;
    auto intern = [](auto& tbl, std::string_view sv) -> int {
        auto it = tbl.find(sv);
        if (it != tbl.end()) return it->second;
        const int id = static_cast<int>(tbl.size());
        tbl.emplace(std::string(sv), id);
        return id;
    };

    fact_pred_.assign(n_base_u, -1);
    fact_args_offsets_.assign(n_base_u + 1ULL, 0U);
    fact_args_data_.reserve(n_base_u * 2ULL);
    fact_hashes_.assign(n_base_u, 0ULL);
    std::vector<int> all_fact_hash_table(next_pow2(n_base_u * 2ULL), 0);
    const std::size_t all_fmask = all_fact_hash_table.size() - 1ULL;

    std::vector<std::vector<int>> obj_to_facts;
    std::vector<int> arg_ids;
    std::size_t max_arity = 0;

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
        if (arg_ids.size() > max_arity) max_arity = arg_ids.size();

        const std::uint64_t fh = hash_fact_key(pred_id, arg_ids.data(), arg_ids.size());
        std::size_t slot = static_cast<std::size_t>(fh) & all_fmask;
        while (all_fact_hash_table[slot] != 0) {
            const int prev_f = all_fact_hash_table[slot] - 1;
            if (fact_hashes_[static_cast<std::size_t>(prev_f)] == fh &&
                equal_fact_key(prev_f, pred_id, arg_ids.data(), arg_ids.size(),
                               fact_pred_, fact_args_offsets_, fact_args_data_)) {
                release_storage();
                return;
            }
            slot = (slot + 1ULL) & all_fmask;
        }

        fact_pred_[uf] = pred_id;
        fact_args_data_.insert(fact_args_data_.end(), arg_ids.begin(), arg_ids.end());
        fact_args_offsets_[uf + 1ULL] = static_cast<std::uint32_t>(fact_args_data_.size());
        fact_hashes_[uf] = fh;
        all_fact_hash_table[slot] = f + 1;

        for (int obj : arg_ids) {
            const std::size_t uo = static_cast<std::size_t>(obj);
            if (uo >= obj_to_facts.size()) {
                obj_to_facts.resize(uo + 1ULL);
            }
            if (obj_to_facts[uo].empty() || obj_to_facts[uo].back() != f) {
                obj_to_facts[uo].push_back(f);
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
    decltype(pred_intern)().swap(pred_intern);
    decltype(arg_intern)().swap(arg_intern);

    auto lookup_all_fact = [&](int pred_id, const int* args, std::size_t arity) noexcept -> int {
        const std::uint64_t h = hash_fact_key(pred_id, args, arity);
        std::size_t slot = static_cast<std::size_t>(h) & all_fmask;
        while (all_fact_hash_table[slot] != 0) {
            const int cand = all_fact_hash_table[slot] - 1;
            if (fact_hashes_[static_cast<std::size_t>(cand)] == h &&
                equal_fact_key(cand, pred_id, args, arity,
                               fact_pred_, fact_args_offsets_, fact_args_data_)) {
                return cand;
            }
            slot = (slot + 1ULL) & all_fmask;
        }
        return -1;
    };

    // 3. Verify FDREncoder basic consistency: every base fact maps cleanly to a valid (var, val)
    //    and every var has exact non-negative fact count == (none_val >= 0 ? ds - 1 : ds).
    for (int f = 0; f < num_base_facts_; ++f) {
        const int v = fdr.fact_to_var(f);
        const int val = fdr.fact_to_val(f);
        if (v < 0 || v >= num_vars || val < 0 || val >= fdr.var_domain_size(v) ||
            fdr.var_fact(v, val) != f) {
            release_storage();
            return;
        }
    }
    for (int v = 0; v < num_vars; ++v) {
        const int ds = fdr.var_domain_size(v);
        const int nv = fdr.var_none_val(v);
        if (ds < 1) {
            release_storage();
            return;
        }
        int non_neg = 0;
        for (int d = 0; d < ds; ++d) {
            const int f = fdr.var_fact(v, d);
            if (f >= 0) {
                if (f >= num_base_facts_ || d == nv) {
                    release_storage();
                    return;
                }
                ++non_neg;
            } else if (d != nv) {
                release_storage();
                return;
            }
        }
        const int expected = (nv >= 0) ? (ds - 1) : ds;
        if (non_neg != expected) {
            release_storage();
            return;
        }
    }

    // 4. Verify exact FDR Variable Equivariance for every generator transposition (o_0 <-> o_i)
    //    within each verified symmetry class from TaskSymmetry.
    //    Because the stabilizer of the FDR variable partition + open/closed labels is a subgroup,
    //    verifying (o_0 <-> o_i) for all i proves EVERY pi in prod_k Sym(C_k) maps every FDR var
    //    bijectively onto an FDR var of identical domain size and open/closed status.
    std::vector<int> var_seen_stamp(static_cast<std::size_t>(num_vars), 0);
    int cur_var_stamp = 0;
    std::vector<int> touched_vars;
    std::vector<int> swap_args;
    swap_args.reserve(max_arity);

    auto swap_fact = [&](int f, int o0, int oi) noexcept -> int {
        const std::size_t uf = static_cast<std::size_t>(f);
        const std::uint32_t beg = fact_args_offsets_[uf];
        const std::uint32_t end = fact_args_offsets_[uf + 1ULL];
        swap_args.clear();
        bool changed = false;
        for (std::uint32_t p = beg; p < end; ++p) {
            const int a = fact_args_data_[p];
            if (a == o0) {
                swap_args.push_back(oi);
                changed = true;
            } else if (a == oi) {
                swap_args.push_back(o0);
                changed = true;
            } else {
                swap_args.push_back(a);
            }
        }
        if (!changed) return f;
        return lookup_all_fact(fact_pred_[uf], swap_args.data(), swap_args.size());
    };

    auto verify_fdr_transposition = [&](int o0, int oi) noexcept -> bool {
        if (cur_var_stamp >= std::numeric_limits<int>::max() - 4) {
            std::fill(var_seen_stamp.begin(), var_seen_stamp.end(), 0);
            cur_var_stamp = 1;
        } else {
            ++cur_var_stamp;
        }
        touched_vars.clear();

        auto collect_obj_vars = [&](const std::vector<int>& flist) {
            for (int f : flist) {
                const int v = fdr.fact_to_var(f);
                const std::size_t uv = static_cast<std::size_t>(v);
                if (var_seen_stamp[uv] != cur_var_stamp) {
                    var_seen_stamp[uv] = cur_var_stamp;
                    touched_vars.push_back(v);
                }
            }
        };
        collect_obj_vars(obj_to_facts[static_cast<std::size_t>(o0)]);
        collect_obj_vars(obj_to_facts[static_cast<std::size_t>(oi)]);

        for (int v : touched_vars) {
            const int ds = fdr.var_domain_size(v);
            const int nv = fdr.var_none_val(v);
            int target_v = -1;
            for (int d = 0; d < ds; ++d) {
                const int f = fdr.var_fact(v, d);
                if (f < 0) continue;
                const int sf = swap_fact(f, o0, oi);
                if (sf < 0) return false;
                const int sv = fdr.fact_to_var(sf);
                if (target_v < 0) {
                    target_v = sv;
                } else if (target_v != sv) {
                    return false;
                }
            }
            if (target_v < 0) return false;
            if (fdr.var_domain_size(target_v) != ds) return false;
            if ((fdr.var_none_val(target_v) >= 0) != (nv >= 0)) return false;
        }
        return true;
    };

    std::vector<std::uint8_t> obj_claimed(static_cast<std::size_t>(num_objs_), 0U);
    std::vector<std::vector<int>> fdr_classes;
    std::vector<int> remaining;
    std::vector<int> verified;
    std::vector<int> failed;

    for (const auto& cls : raw_classes) {
        if (exceeded_budget()) break;
        remaining.clear();
        for (int o : cls) {
            if (o < 0 || o >= num_objs_) {
                release_storage();
                return;
            }
            if (obj_claimed[static_cast<std::size_t>(o)] != 0U) {
                release_storage();
                return;
            }
            obj_claimed[static_cast<std::size_t>(o)] = 1U;
            remaining.push_back(o);
        }
        while (remaining.size() >= 2 && !exceeded_budget()) {
            const int o0 = remaining[0];
            verified.clear();
            failed.clear();
            verified.push_back(o0);
            for (std::size_t i = 1; i < remaining.size(); ++i) {
                guard.check_periodic();
                if (exceeded_budget()) break;
                const int oi = remaining[i];
                if (verify_fdr_transposition(o0, oi)) {
                    verified.push_back(oi);
                } else {
                    failed.push_back(oi);
                }
            }
            if (verified.size() >= 2) {
                std::sort(verified.begin(), verified.end());
                fdr_classes.push_back(verified);
            }
            remaining.swap(failed);
        }
    }

    if (fdr_classes.empty() || exceeded_budget()) {
        release_storage();
        return;
    }

    // 5. Reconstruct and self-verify FDREncoder's exact bit-packing layout.
    var_word_idx_.resize(static_cast<std::size_t>(num_vars));
    var_bit_shift_.resize(static_cast<std::size_t>(num_vars));
    var_mask_.resize(static_cast<std::size_t>(num_vars));

    int word_idx = 0;
    int bit_offset = 0;
    for (int v = 0; v < num_vars; ++v) {
        const std::uint64_t ds = static_cast<std::uint64_t>(fdr.var_domain_size(v));
        const int bw = std::max(1, static_cast<int>(std::bit_width(ds - 1ULL)));
        if (bw > 64) {
            release_storage();
            return;
        }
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
    const int computed_words = (num_vars == 0) ? 1 : (word_idx + 1);
    if (computed_words != words_per_state_) {
        release_storage();
        return;
    }

    std::vector<std::uint64_t> test_buf(static_cast<std::size_t>(words_per_state_), 0ULL);
    for (int v = 0; v < num_vars; ++v) {
        const std::size_t uv = static_cast<std::size_t>(v);
        const std::size_t w = static_cast<std::size_t>(var_word_idx_[uv]);
        const std::uint8_t sh = var_bit_shift_[uv];
        const std::uint64_t m = var_mask_[uv];
        const int test_val = std::max(1, fdr.var_domain_size(v) - 1);
        if (static_cast<std::uint64_t>(test_val) > m) {
            release_storage();
            return;
        }
        test_buf[w] = (static_cast<std::uint64_t>(test_val) & m) << sh;
        if (fdr.read_var_packed(test_buf.data(), v) != test_val) {
            release_storage();
            return;
        }
        if (sh > 0U) {
            test_buf[w] = 1ULL << (sh - 1U);
            if (fdr.read_var_packed(test_buf.data(), v) != 0) {
                release_storage();
                return;
            }
        }
        test_buf[w] = 0ULL;
    }
    fdr.pack(task.initial_state, test_buf.data());
    for (int v = 0; v < num_vars; ++v) {
        if (read_var_local(test_buf.data(), v) != fdr.read_var_packed(test_buf.data(), v)) {
            release_storage();
            return;
        }
    }

    // 6. Finalize dense class indices, classify facts (Invariant / SingleSym / MultiSym),
    //    and precompute O(1) orbit lookup tables & symmetric bit masks.
    num_classes_ = static_cast<int>(fdr_classes.size());
    obj_to_sym_idx_.assign(static_cast<std::size_t>(num_objs_), -1);
    class_offsets_.assign(static_cast<std::size_t>(num_classes_) + 1ULL, 0U);
    for (int k = 0; k < num_classes_; ++k) {
        class_offsets_[static_cast<std::size_t>(k)] = static_cast<std::uint32_t>(sym_to_obj_.size());
        for (int obj : fdr_classes[static_cast<std::size_t>(k)]) {
            const int sidx = static_cast<int>(sym_to_obj_.size());
            sym_to_obj_.push_back(obj);
            sym_class_.push_back(k);
            obj_to_sym_idx_[static_cast<std::size_t>(obj)] = sidx;
        }
    }
    class_offsets_[static_cast<std::size_t>(num_classes_)] =
        static_cast<std::uint32_t>(sym_to_obj_.size());
    num_sym_objs_ = static_cast<int>(sym_to_obj_.size());

    fact_kind_.assign(n_base_u, 0U);
    fact_single_sym_.assign(n_base_u, -1);
    fact_tmpl_base_.assign(n_base_u, -1);
    fact_h1_.assign(n_base_u, 0ULL);
    fact_h2_.assign(n_base_u, 0ULL);

    std::size_t num_single_facts = 0;
    std::size_t num_multi_facts = 0;

    for (int f = 0; f < num_base_facts_; ++f) {
        const std::size_t uf = static_cast<std::size_t>(f);
        const std::uint32_t beg = fact_args_offsets_[uf];
        const std::uint32_t end = fact_args_offsets_[uf + 1ULL];
        int first_sym = -1;
        bool multi = false;
        for (std::uint32_t p = beg; p < end; ++p) {
            const int su = obj_to_sym_idx_[static_cast<std::size_t>(fact_args_data_[p])];
            if (su < 0) continue;
            if (first_sym < 0) {
                first_sym = su;
            } else if (first_sym != su) {
                multi = true;
                break;
            }
        }
        if (multi) {
            fact_kind_[uf] = 2U;
            ++num_multi_facts;
        } else if (first_sym >= 0) {
            fact_kind_[uf] = 1U;
            fact_single_sym_[uf] = first_sym;
            ++num_single_facts;

            // Precompute permutation-equivariant commutative occurrence hash pair for this
            // SingleSym fact (sum/xor over all positions where `sym_obj` appears).
            const int sym_obj = sym_to_obj_[static_cast<std::size_t>(first_sym)];
            const int pred_id = fact_pred_[uf];
            const std::uint32_t arity = end - beg;
            std::uint64_t sum_h = 0ULL;
            std::uint64_t xor_h = 0ULL;
            for (std::uint32_t pos = 0; pos < arity; ++pos) {
                if (fact_args_data_[beg + pos] != sym_obj) continue;
                std::uint64_t oh =
                    splitmix64(static_cast<std::uint64_t>(static_cast<std::uint32_t>(pred_id)));
                oh = mix64(oh, static_cast<std::uint64_t>(arity));
                oh = mix64(oh, static_cast<std::uint64_t>(pos));
                for (std::uint32_t j = 0; j < arity; ++j) {
                    const int a = fact_args_data_[beg + j];
                    const std::uint64_t tok =
                        (a == sym_obj)
                            ? kSelfToken
                            : static_cast<std::uint64_t>(static_cast<std::uint32_t>(a));
                    oh = mix64(oh, tok);
                }
                sum_h += splitmix64(oh);
                xor_h ^= splitmix64(oh ^ kHash2Salt);
            }
            fact_h1_[uf] = sum_h;
            fact_h2_[uf] = xor_h;
        }
    }

    // Build flat O(1) orbit lookup table for SingleSym facts.
    tmpl_facts_.reserve(num_single_facts);
    for (int f = 0; f < num_base_facts_; ++f) {
        const std::size_t uf = static_cast<std::size_t>(f);
        if (fact_kind_[uf] != 1U || fact_tmpl_base_[uf] >= 0) continue;

        const int u = fact_single_sym_[uf];
        const int u_obj = sym_to_obj_[static_cast<std::size_t>(u)];
        const int k = sym_class_[static_cast<std::size_t>(u)];
        const std::uint32_t cbeg = class_offsets_[static_cast<std::size_t>(k)];
        const std::uint32_t cend = class_offsets_[static_cast<std::size_t>(k) + 1ULL];
        const int base_off = static_cast<int>(tmpl_facts_.size());
        const std::uint32_t beg = fact_args_offsets_[uf];
        const std::uint32_t end = fact_args_offsets_[uf + 1ULL];

        for (std::uint32_t s = cbeg; s < cend; ++s) {
            const int target_obj = sym_to_obj_[s];
            swap_args.clear();
            for (std::uint32_t p = beg; p < end; ++p) {
                const int a = fact_args_data_[p];
                swap_args.push_back((a == u_obj) ? target_obj : a);
            }
            const int fr = lookup_all_fact(fact_pred_[uf], swap_args.data(), swap_args.size());
            if (fr < 0 || fact_kind_[static_cast<std::size_t>(fr)] != 1U ||
                fact_single_sym_[static_cast<std::size_t>(fr)] != static_cast<int>(s) ||
                fact_tmpl_base_[static_cast<std::size_t>(fr)] >= 0) {
                release_storage();
                return;
            }
            tmpl_facts_.push_back(fr);
            fact_tmpl_base_[static_cast<std::size_t>(fr)] = base_off;
        }
    }

    // Build compact hash table for MultiSym facts only (free full fact tables if none exist).
    // Reject dense MultiSym instances where per-state 1-WL refinement outweighs orbit collapse.
    if (num_multi_facts > 256ULL) {
        release_storage();
        return;
    }
    if (num_multi_facts > 0) {
        multi_hash_table_.assign(next_pow2(std::max<std::size_t>(8ULL, num_multi_facts * 2ULL)), 0);
        fact_base_ph_.assign(n_base_u, 0ULL);
        const std::size_t mmask = multi_hash_table_.size() - 1ULL;
        for (int f = 0; f < num_base_facts_; ++f) {
            const std::size_t uf = static_cast<std::size_t>(f);
            if (fact_kind_[uf] != 2U) continue;
            const std::uint32_t arity = fact_args_offsets_[uf + 1ULL] - fact_args_offsets_[uf];
            fact_base_ph_[uf] = mix64(
                splitmix64(static_cast<std::uint64_t>(static_cast<std::uint32_t>(fact_pred_[uf]))),
                static_cast<std::uint64_t>(arity));
            std::size_t slot = static_cast<std::size_t>(fact_hashes_[uf]) & mmask;
            while (multi_hash_table_[slot] != 0) {
                slot = (slot + 1ULL) & mmask;
            }
            multi_hash_table_[slot] = f + 1;
        }
    } else {
        decltype(fact_pred_)().swap(fact_pred_);
        decltype(fact_args_offsets_)().swap(fact_args_offsets_);
        decltype(fact_args_data_)().swap(fact_args_data_);
        decltype(fact_hashes_)().swap(fact_hashes_);
    }

    // Identify symmetric FDR variables and precompute hot-path scan/reset/write tables.
    std::vector<std::uint8_t> var_is_sym(static_cast<std::size_t>(num_vars), 0U);
    for (int f = 0; f < num_base_facts_; ++f) {
        if (fact_kind_[static_cast<std::size_t>(f)] != 0U) {
            var_is_sym[static_cast<std::size_t>(fdr.fact_to_var(f))] = 1U;
        }
    }
    std::vector<int> sym_vars;
    sym_vars.reserve(static_cast<std::size_t>(num_vars));
    for (int v = 0; v < num_vars; ++v) {
        if (var_is_sym[static_cast<std::size_t>(v)] != 0U) {
            sym_vars.push_back(v);
        }
    }
    if (sym_vars.empty() ||
        (num_vars > 64 && sym_vars.size() * 8ULL < static_cast<std::size_t>(num_vars))) {
        release_storage();
        return;
    }

    // Build word-indexed FDR variable table for O(words + |diff|) bit-exact diffing.
    const std::size_t wps_u = static_cast<std::size_t>(words_per_state_);
    word_var_offsets_.assign(wps_u + 1ULL, 0U);
    word_vars_.clear();
    word_vars_.reserve(static_cast<std::size_t>(num_vars));
    word_all_1bit_.assign(wps_u, 0U);
    word_used_mask_.assign(wps_u, 0ULL);
    int cur_w = 0;
    for (int v = 0; v < num_vars; ++v) {
        const std::size_t uv = static_cast<std::size_t>(v);
        const int vw = var_word_idx_[uv];
        if (vw < cur_w || vw >= words_per_state_) {
            release_storage();
            return;
        }
        while (cur_w < vw) {
            ++cur_w;
            word_var_offsets_[static_cast<std::size_t>(cur_w)] =
                static_cast<std::uint32_t>(word_vars_.size());
        }
        const std::uint8_t sh = var_bit_shift_[uv];
        const std::uint64_t m = var_mask_[uv];
        word_vars_.push_back(WordVar{v, sh, m, m << sh});
    }
    while (cur_w < words_per_state_) {
        ++cur_w;
        word_var_offsets_[static_cast<std::size_t>(cur_w)] =
            static_cast<std::uint32_t>(word_vars_.size());
    }
    for (int w = 0; w < words_per_state_; ++w) {
        const std::size_t uw = static_cast<std::size_t>(w);
        const std::uint32_t beg = word_var_offsets_[uw];
        const std::uint32_t end = word_var_offsets_[uw + 1ULL];
        const std::uint32_t cnt = end - beg;
        if (cnt > 0U && cnt <= 64U) {
            bool all1 = true;
            const int base_v = word_vars_[beg].var;
            for (std::uint32_t i = 0; i < cnt; ++i) {
                const WordVar& wv = word_vars_[beg + i];
                if (wv.var != base_v + static_cast<int>(i) ||
                    wv.shift != static_cast<std::uint8_t>(i) ||
                    wv.mask != 1ULL) {
                    all1 = false;
                    break;
                }
            }
            if (all1) {
                word_all_1bit_[uw] = 1U;
                word_used_mask_[uw] = (cnt == 64U) ? ~0ULL : ((1ULL << cnt) - 1ULL);
            }
        }
    }

    // Compact dirty-word reset masks (only words containing >= 1 symmetric FDR variable).
    std::vector<std::uint64_t> tmp_clear(wps_u, ~0ULL);
    std::vector<std::uint64_t> tmp_default(wps_u, 0ULL);
    std::vector<int> bin_word_slot(wps_u, -1);
    for (int v : sym_vars) {
        const std::size_t uv = static_cast<std::size_t>(v);
        const int w = var_word_idx_[uv];
        const std::size_t uw = static_cast<std::size_t>(w);
        const std::uint8_t sh = var_bit_shift_[uv];
        const std::uint64_t m = var_mask_[uv];
        const int ds = fdr.var_domain_size(v);
        const int nv = fdr.var_none_val(v);
        tmp_clear[uw] &= ~(m << sh);
        if (nv > 0) {
            tmp_default[uw] |= (static_cast<std::uint64_t>(nv) & m) << sh;
        }

        const bool is_1bit_open = (ds == 2 && m == 1ULL && (nv == 0 || nv == 1));
        if (is_1bit_open && (bin_word_slot[uw] >= 0 || sym_bin_words_.size() < 64ULL)) {
            int slot = bin_word_slot[uw];
            if (slot < 0) {
                slot = static_cast<int>(sym_bin_words_.size());
                bin_word_slot[uw] = slot;
                SymBinWord sbw;
                sbw.word_idx = w;
                sbw.bit_fact.fill(-1);
                sym_bin_words_.push_back(sbw);
            }
            SymBinWord& sbw = sym_bin_words_[static_cast<std::size_t>(slot)];
            const std::uint64_t bbit = 1ULL << sh;
            sbw.bit_mask |= bbit;
            if (nv == 1) {
                sbw.none_bits |= bbit;
            }
            sbw.bit_fact[sh] = fdr.var_fact(v, 1 - nv);
        } else {
            const std::uint32_t foff = static_cast<std::uint32_t>(mv_var_facts_.size());
            for (int d = 0; d < ds; ++d) {
                mv_var_facts_.push_back(fdr.var_fact(v, d));
            }
            sym_mv_vars_.push_back(SymMvVar{
                w, sh, m, nv, static_cast<std::uint32_t>(ds), foff});
        }
    }
    for (int w = 0; w < words_per_state_; ++w) {
        const std::size_t uw = static_cast<std::size_t>(w);
        if (tmp_clear[uw] != ~0ULL) {
            sym_dirty_words_.push_back(SymDirtyWord{w, tmp_clear[uw], tmp_default[uw]});
        }
    }

    // Flat O(1) bit-write descriptors per base fact (eliminates cross-TU fdr_ calls in Step 4).
    fact_writes_.assign(n_base_u, FactWrite{});
    for (int f = 0; f < num_base_facts_; ++f) {
        const int v = fdr.fact_to_var(f);
        const int val = fdr.fact_to_val(f);
        const std::size_t uv = static_cast<std::size_t>(v);
        const std::uint8_t sh = var_bit_shift_[uv];
        const std::uint64_t m = var_mask_[uv];
        fact_writes_[static_cast<std::size_t>(f)] = FactWrite{
            var_word_idx_[uv],
            ~(m << sh),
            (static_cast<std::uint64_t>(val) & m) << sh};
    }

    // Pre-allocate zero-allocation runtime scratch buffers.
    const std::size_t n_sym_u = static_cast<std::size_t>(num_sym_objs_);
    active_sym_facts_.reserve(sym_vars.size());
    active_multi_facts_.reserve(sym_vars.size());
    base_sum_.assign(n_sym_u, 0ULL);
    base_xor_.assign(n_sym_u, 0ULL);
    sig_sum_.assign(n_sym_u, 0ULL);
    sig_xor_.assign(n_sym_u, 0ULL);
    sym_col_.assign(n_sym_u, 0);
    sym_next_col_.assign(n_sym_u, 0);
    class_order_.assign(n_sym_u, 0);
    sym_pi_local_.assign(n_sym_u, 0);
    multi_touched_stamp_.assign(n_sym_u, 0);
    obj_pi_.resize(static_cast<std::size_t>(num_objs_));
    for (int o = 0; o < num_objs_; ++o) {
        obj_pi_[static_cast<std::size_t>(o)] = o;
    }
    scratch_args_.reserve(max_arity);

    // 7. Activate and run a fast constructor self-test on task.initial_state.
    active_ = true;
    std::vector<std::uint64_t> canon_buf(static_cast<std::size_t>(words_per_state_), 0ULL);
    canonicalize_packed(test_buf.data(), canon_buf.data());

    int orig_true_facts = 0;
    int canon_true_facts = 0;
    std::vector<std::pair<int, int>> expected_diffs;
    for (int v = 0; v < num_vars; ++v) {
        const int vo = fdr.read_var_packed(test_buf.data(), v);
        const int vc = fdr.read_var_packed(canon_buf.data(), v);
        if (vc < 0 || vc >= fdr.var_domain_size(v)) {
            release_storage();
            return;
        }
        if (vo != vc) expected_diffs.emplace_back(v, vc);
        if (fdr.var_fact(v, vo) >= 0) ++orig_true_facts;
        if (fdr.var_fact(v, vc) >= 0) ++canon_true_facts;
    }
    if (orig_true_facts != canon_true_facts) {
        release_storage();
        return;
    }
    std::vector<std::pair<int, int>> actual_diffs;
    for_each_diff_var(test_buf.data(), canon_buf.data(), [&](int v, int nv) {
        actual_diffs.emplace_back(v, nv);
    });
    if (actual_diffs != expected_diffs) {
        release_storage();
        return;
    }
}

void OrbitSymmetry::canonicalize_packed(const std::uint64_t* packed,
                                        std::uint64_t* out_canon) const noexcept {
    if (packed == nullptr || out_canon == nullptr) return;
    if (!active_) {
        if (out_canon != packed) {
            std::memcpy(out_canon, packed,
                        static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t));
        }
        return;
    }

    // Step 1: Read all currently true facts of symmetric FDR variables and accumulate
    //         precomputed permutation-equivariant hashes for SingleSym facts.
    active_sym_facts_.clear();
    active_multi_facts_.clear();
    std::fill(base_sum_.begin(), base_sum_.end(), 0ULL);
    std::fill(base_xor_.begin(), base_xor_.end(), 0ULL);

    auto process_active_fact = [&](int f) noexcept {
        active_sym_facts_.push_back(f);
        const std::size_t uf = static_cast<std::size_t>(f);
        const std::uint8_t kind = fact_kind_[uf];
        if (kind == 1U) {
            const std::size_t u = static_cast<std::size_t>(fact_single_sym_[uf]);
            base_sum_[u] += fact_h1_[uf];
            base_xor_[u] ^= fact_h2_[uf];
        } else if (kind == 2U) {
            active_multi_facts_.push_back(f);
        }
    };

    for (const SymBinWord& bw : sym_bin_words_) {
        std::uint64_t active = (packed[bw.word_idx] ^ bw.none_bits) & bw.bit_mask;
        while (active != 0ULL) {
            const int bit = std::countr_zero(active);
            active &= (active - 1ULL);
            const int f = bw.bit_fact[static_cast<std::size_t>(bit)];
            if (f >= 0) process_active_fact(f);
        }
    }
    for (const SymMvVar& sv : sym_mv_vars_) {
        const int val = static_cast<int>((packed[sv.word_idx] >> sv.shift) & sv.mask);
        if (val == sv.none_val || static_cast<std::uint32_t>(val) >= sv.ds) continue;
        const int f = mv_var_facts_[sv.fact_off + static_cast<std::uint32_t>(val)];
        if (f >= 0) process_active_fact(f);
    }

    // Step 2: Compute permutation pi = (pi_0, ..., pi_{m-1}) in prod_k Sym(C_k) by sorting each
    //         class by permutation-equivariant signatures (with 1-WL color refinement + 1-step
    //         tie-break individualization when active MultiSym facts exist).
    bool is_identity = true;

    if (active_multi_facts_.empty()) {
        struct SortItem {
            std::uint64_t sum;
            std::uint64_t xh;
            int sym;
        };
        SortItem small_buf[32];

        for (int k = 0; k < num_classes_; ++k) {
            const std::uint32_t cbeg = class_offsets_[static_cast<std::size_t>(k)];
            const std::uint32_t cend = class_offsets_[static_cast<std::size_t>(k) + 1ULL];
            const std::uint32_t csz = cend - cbeg;
            if (csz == 2U) {
                const std::size_t s0 = cbeg;
                const std::size_t s1 = cbeg + 1U;
                const bool swap01 =
                    (base_sum_[s1] < base_sum_[s0]) ||
                    (base_sum_[s1] == base_sum_[s0] && base_xor_[s1] < base_xor_[s0]);
                if (swap01) {
                    sym_pi_local_[s0] = 1;
                    sym_pi_local_[s1] = 0;
                    is_identity = false;
                } else {
                    sym_pi_local_[s0] = 0;
                    sym_pi_local_[s1] = 1;
                }
            } else if (csz <= 32U) {
                for (std::uint32_t r = 0; r < csz; ++r) {
                    const std::size_t s = cbeg + r;
                    small_buf[r] = SortItem{base_sum_[s], base_xor_[s], static_cast<int>(s)};
                }
                for (std::uint32_t i = 1; i < csz; ++i) {
                    const SortItem key = small_buf[i];
                    std::uint32_t j = i;
                    while (j > 0 &&
                           (key.sum < small_buf[j - 1].sum ||
                            (key.sum == small_buf[j - 1].sum &&
                             (key.xh < small_buf[j - 1].xh ||
                              (key.xh == small_buf[j - 1].xh && key.sym < small_buf[j - 1].sym))))) {
                        small_buf[j] = small_buf[j - 1];
                        --j;
                    }
                    small_buf[j] = key;
                }
                for (std::uint32_t r = 0; r < csz; ++r) {
                    const int s = small_buf[r].sym;
                    sym_pi_local_[static_cast<std::size_t>(s)] = static_cast<int>(r);
                    if (s != static_cast<int>(cbeg + r)) {
                        is_identity = false;
                    }
                }
            } else {
                for (std::uint32_t i = cbeg; i < cend; ++i) {
                    class_order_[i] = static_cast<int>(i);
                }
                std::sort(class_order_.begin() + static_cast<std::ptrdiff_t>(cbeg),
                          class_order_.begin() + static_cast<std::ptrdiff_t>(cend),
                          [&](int a, int b) noexcept {
                              const std::size_t ua = static_cast<std::size_t>(a);
                              const std::size_t ub = static_cast<std::size_t>(b);
                              if (base_sum_[ua] != base_sum_[ub]) return base_sum_[ua] < base_sum_[ub];
                              if (base_xor_[ua] != base_xor_[ub]) return base_xor_[ua] < base_xor_[ub];
                              return a < b;
                          });
                for (std::uint32_t r = 0; r < csz; ++r) {
                    const int s = class_order_[cbeg + r];
                    sym_pi_local_[static_cast<std::size_t>(s)] = static_cast<int>(r);
                    if (s != static_cast<int>(cbeg + r)) {
                        is_identity = false;
                    }
                }
            }
        }
    } else {
        // Initialize equivariant colors to class IDs and mark objects appearing in active MultiSym facts.
        for (int s = 0; s < num_sym_objs_; ++s) {
            sym_col_[static_cast<std::size_t>(s)] = sym_class_[static_cast<std::size_t>(s)];
        }
        if (multi_touch_cur_stamp_ >= std::numeric_limits<int>::max() - 4) {
            std::fill(multi_touched_stamp_.begin(), multi_touched_stamp_.end(), 0);
            multi_touch_cur_stamp_ = 1;
        } else {
            ++multi_touch_cur_stamp_;
        }
        const int mstamp = multi_touch_cur_stamp_;
        for (int f : active_multi_facts_) {
            const std::size_t uf = static_cast<std::size_t>(f);
            const std::uint32_t abeg = fact_args_offsets_[uf];
            const std::uint32_t aend = fact_args_offsets_[uf + 1ULL];
            for (std::uint32_t p = abeg; p < aend; ++p) {
                const int su = obj_to_sym_idx_[static_cast<std::size_t>(fact_args_data_[p])];
                if (su >= 0) multi_touched_stamp_[static_cast<std::size_t>(su)] = mstamp;
            }
        }

        auto fold_multi_facts = [&]() noexcept {
            std::memcpy(sig_sum_.data(), base_sum_.data(),
                        static_cast<std::size_t>(num_sym_objs_) * sizeof(std::uint64_t));
            std::memcpy(sig_xor_.data(), base_xor_.data(),
                        static_cast<std::size_t>(num_sym_objs_) * sizeof(std::uint64_t));
            for (int f : active_multi_facts_) {
                const std::size_t uf = static_cast<std::size_t>(f);
                const std::uint32_t abeg = fact_args_offsets_[uf];
                const std::uint32_t aend = fact_args_offsets_[uf + 1ULL];
                const std::uint32_t arity = aend - abeg;
                const std::uint64_t base_ph = fact_base_ph_[uf];
                for (std::uint32_t pos = 0; pos < arity; ++pos) {
                    const int obj = fact_args_data_[abeg + pos];
                    const int u = obj_to_sym_idx_[static_cast<std::size_t>(obj)];
                    if (u < 0) continue;
                    std::uint64_t oh = mix64(base_ph, static_cast<std::uint64_t>(pos));
                    for (std::uint32_t j = 0; j < arity; ++j) {
                        const int a = fact_args_data_[abeg + j];
                        std::uint64_t tok = 0ULL;
                        if (a == obj) {
                            tok = kSelfToken;
                        } else {
                            const int su = obj_to_sym_idx_[static_cast<std::size_t>(a)];
                            if (su >= 0) {
                                tok = kColTagBit |
                                      static_cast<std::uint64_t>(
                                          static_cast<std::uint32_t>(
                                              sym_col_[static_cast<std::size_t>(su)]));
                            } else {
                                tok = static_cast<std::uint64_t>(static_cast<std::uint32_t>(a));
                            }
                        }
                        oh = mix64(oh, tok);
                    }
                    const std::size_t uu = static_cast<std::size_t>(u);
                    sig_sum_[uu] += splitmix64(oh);
                    sig_xor_[uu] ^= splitmix64(oh ^ kHash2Salt);
                }
            }
        };

        struct MultiSortItem {
            int col;
            std::uint64_t sum;
            std::uint64_t xh;
            int sym;
        };
        MultiSortItem m_buf[32];

        auto sort_and_recolor = [&](int& out_num_colors, int& out_first_tied) noexcept {
            int next_color = 0;
            out_first_tied = -1;
            for (int k = 0; k < num_classes_; ++k) {
                const std::uint32_t cbeg = class_offsets_[static_cast<std::size_t>(k)];
                const std::uint32_t cend = class_offsets_[static_cast<std::size_t>(k) + 1ULL];
                const std::uint32_t csz = cend - cbeg;
                if (csz <= 32U) {
                    for (std::uint32_t r = 0; r < csz; ++r) {
                        const std::size_t s = cbeg + r;
                        m_buf[r] = MultiSortItem{
                            sym_col_[s], sig_sum_[s], sig_xor_[s], static_cast<int>(s)};
                    }
                    for (std::uint32_t i = 1; i < csz; ++i) {
                        const MultiSortItem key = m_buf[i];
                        std::uint32_t j = i;
                        while (j > 0 &&
                               (key.col < m_buf[j - 1].col ||
                                (key.col == m_buf[j - 1].col &&
                                 (key.sum < m_buf[j - 1].sum ||
                                  (key.sum == m_buf[j - 1].sum &&
                                   (key.xh < m_buf[j - 1].xh ||
                                    (key.xh == m_buf[j - 1].xh && key.sym < m_buf[j - 1].sym))))))) {
                            m_buf[j] = m_buf[j - 1];
                            --j;
                        }
                        m_buf[j] = key;
                    }
                    for (std::uint32_t r = 0; r < csz; ++r) {
                        const int cur = m_buf[r].sym;
                        class_order_[cbeg + r] = cur;
                        const std::size_t uc = static_cast<std::size_t>(cur);
                        if (r == 0U) {
                            sym_next_col_[uc] = next_color++;
                        } else {
                            const bool same = (m_buf[r - 1U].col == m_buf[r].col &&
                                               m_buf[r - 1U].sum == m_buf[r].sum &&
                                               m_buf[r - 1U].xh == m_buf[r].xh);
                            if (same) {
                                const int prev = m_buf[r - 1U].sym;
                                const std::size_t up = static_cast<std::size_t>(prev);
                                sym_next_col_[uc] = sym_next_col_[up];
                                if (out_first_tied < 0 &&
                                    (multi_touched_stamp_[up] == mstamp ||
                                     multi_touched_stamp_[uc] == mstamp)) {
                                    out_first_tied = prev;
                                }
                            } else {
                                sym_next_col_[uc] = next_color++;
                            }
                        }
                    }
                } else {
                    for (std::uint32_t i = cbeg; i < cend; ++i) {
                        class_order_[i] = static_cast<int>(i);
                    }
                    std::sort(class_order_.begin() + static_cast<std::ptrdiff_t>(cbeg),
                              class_order_.begin() + static_cast<std::ptrdiff_t>(cend),
                              [&](int a, int b) noexcept {
                                  const std::size_t ua = static_cast<std::size_t>(a);
                                  const std::size_t ub = static_cast<std::size_t>(b);
                                  if (sym_col_[ua] != sym_col_[ub]) return sym_col_[ua] < sym_col_[ub];
                                  if (sig_sum_[ua] != sig_sum_[ub]) return sig_sum_[ua] < sig_sum_[ub];
                                  if (sig_xor_[ua] != sig_xor_[ub]) return sig_xor_[ua] < sig_xor_[ub];
                                  return a < b;
                              });

                    for (std::uint32_t i = cbeg; i < cend; ++i) {
                        const int cur = class_order_[i];
                        const std::size_t uc = static_cast<std::size_t>(cur);
                        if (i == cbeg) {
                            sym_next_col_[uc] = next_color++;
                        } else {
                            const int prev = class_order_[i - 1U];
                            const std::size_t up = static_cast<std::size_t>(prev);
                            const bool same = (sym_col_[up] == sym_col_[uc] &&
                                               sig_sum_[up] == sig_sum_[uc] &&
                                               sig_xor_[up] == sig_xor_[uc]);
                            if (same) {
                                sym_next_col_[uc] = sym_next_col_[up];
                                if (out_first_tied < 0 &&
                                    (multi_touched_stamp_[up] == mstamp ||
                                     multi_touched_stamp_[uc] == mstamp)) {
                                    out_first_tied = prev;
                                }
                            } else {
                                sym_next_col_[uc] = next_color++;
                            }
                        }
                    }
                }
            }
            std::memcpy(sym_col_.data(), sym_next_col_.data(),
                        static_cast<std::size_t>(num_sym_objs_) * sizeof(int));
            out_num_colors = next_color;
        };

        int num_colors = num_classes_;
        int first_tied = -1;
        fold_multi_facts();
        sort_and_recolor(num_colors, first_tied);

        // 1-WL color refinement (2 extra passes for compact MultiSym sets, 1 pass otherwise)
        const int max_wl_passes = (active_multi_facts_.size() <= 16ULL) ? 2 : 1;
        int prev_colors = num_classes_;
        for (int pass = 0; pass < max_wl_passes && first_tied >= 0 && num_colors > prev_colors;
             ++pass) {
            prev_colors = num_colors;
            fold_multi_facts();
            sort_and_recolor(num_colors, first_tied);
        }

        // 1-step individualization for symmetric twin components touching active MultiSym facts
        if (first_tied >= 0 && active_multi_facts_.size() <= 32ULL) {
            sym_col_[static_cast<std::size_t>(first_tied)] = num_colors;
            fold_multi_facts();
            int after_colors = 0;
            int after_tied = -1;
            sort_and_recolor(after_colors, after_tied);
            if (after_tied >= 0 && after_colors > num_colors + 1 &&
                active_multi_facts_.size() <= 16ULL) {
                fold_multi_facts();
                sort_and_recolor(after_colors, after_tied);
            }
        }

        // Materialize explicit bijection pi in BOTH sym_pi_local_ and obj_pi_
        for (int k = 0; k < num_classes_; ++k) {
            const std::uint32_t cbeg = class_offsets_[static_cast<std::size_t>(k)];
            const std::uint32_t cend = class_offsets_[static_cast<std::size_t>(k) + 1ULL];
            const std::uint32_t csz = cend - cbeg;
            for (std::uint32_t r = 0; r < csz; ++r) {
                const int s = class_order_[cbeg + r];
                const std::size_t us = static_cast<std::size_t>(s);
                sym_pi_local_[us] = static_cast<int>(r);
                obj_pi_[static_cast<std::size_t>(sym_to_obj_[us])] = sym_to_obj_[cbeg + r];
                if (s != static_cast<int>(cbeg + r)) {
                    is_identity = false;
                }
            }
        }
    }

    // Fast path: if pi is the identity permutation across all classes, pi(packed) == packed!
    if (is_identity) {
        if (out_canon != packed) {
            std::memcpy(out_canon, packed,
                        static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t));
        }
        return;
    }

    // Step 3: Copy non-symmetric FDR variables verbatim and reset ONLY dirty symmetric words
    //         to their default (none_val) values. Supports in-place aliasing packed == out_canon!
    if (out_canon != packed) {
        std::memcpy(out_canon, packed,
                    static_cast<std::size_t>(words_per_state_) * sizeof(std::uint64_t));
    }
    for (const SymDirtyWord& dw : sym_dirty_words_) {
        out_canon[dw.word_idx] = (out_canon[dw.word_idx] & dw.clear_mask) | dw.default_or;
    }

    // Step 4: Write exact image f' = pi(f) for every true fact of every symmetric FDR variable
    //         using precomputed flat bit-write descriptors (zero cross-TU fdr_ calls!).
    for (int f : active_sym_facts_) {
        const std::size_t uf = static_cast<std::size_t>(f);
        const std::uint8_t kind = fact_kind_[uf];
        int f_prime = f;
        if (kind == 1U) {
            const int u = fact_single_sym_[uf];
            const int r = sym_pi_local_[static_cast<std::size_t>(u)];
            f_prime = tmpl_facts_[static_cast<std::size_t>(fact_tmpl_base_[uf] + r)];
        } else if (kind == 2U) {
            const std::uint32_t abeg = fact_args_offsets_[uf];
            const std::uint32_t aend = fact_args_offsets_[uf + 1ULL];
            scratch_args_.clear();
            for (std::uint32_t p = abeg; p < aend; ++p) {
                scratch_args_.push_back(obj_pi_[static_cast<std::size_t>(fact_args_data_[p])]);
            }
            f_prime = lookup_multi_fact(fact_pred_[uf], scratch_args_.data(), scratch_args_.size());
            if (f_prime < 0) {
                // Defensive guard (mathematically unreachable for verified classes)
                continue;
            }
        }
        const FactWrite& fw = fact_writes_[static_cast<std::size_t>(f_prime)];
        out_canon[fw.word_idx] = (out_canon[fw.word_idx] & fw.clear_mask) | fw.set_bits;
    }
}

} // namespace autoplan
