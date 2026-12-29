#include "h2_mutexes.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

class BitMatrix {
public:
    BitMatrix() = default;
    BitMatrix(int rows, int words_per_row)
        : rows_(rows),
          words_(words_per_row),
          data_(static_cast<std::size_t>(rows) * static_cast<std::size_t>(words_per_row), 0ULL) {}

    int rows() const noexcept { return rows_; }
    int words() const noexcept { return words_; }

    std::uint64_t* row(int r) noexcept {
        return data_.data() + static_cast<std::size_t>(r) * static_cast<std::size_t>(words_);
    }

    const std::uint64_t* row(int r) const noexcept {
        return data_.data() + static_cast<std::size_t>(r) * static_cast<std::size_t>(words_);
    }

    bool test(int r, int c) const noexcept {
        const std::uint64_t* rp = row(r);
        return ((rp[static_cast<std::size_t>(c >> 6)] >> (c & 63)) & 1ULL) != 0ULL;
    }

    void set_symmetric(int a, int b) noexcept {
        row(a)[static_cast<std::size_t>(b >> 6)] |= (1ULL << (b & 63));
        row(b)[static_cast<std::size_t>(a >> 6)] |= (1ULL << (a & 63));
    }

    bool is_clique(const int* lits, std::size_t k) const noexcept {
        for (std::size_t i = 0; i < k; ++i) {
            const int a = lits[i];
            const std::uint64_t* ra = row(a);
            for (std::size_t j = i; j < k; ++j) {
                const int b = lits[j];
                if (((ra[static_cast<std::size_t>(b >> 6)] >> (b & 63)) & 1ULL) == 0ULL) {
                    return false;
                }
            }
        }
        return true;
    }

    bool is_clique(const std::vector<int>& lits) const noexcept {
        return is_clique(lits.data(), lits.size());
    }

    bool is_clique_with_mask(const std::vector<int>& lits,
                             const std::vector<std::uint64_t>& mask) const noexcept {
        for (int l : lits) {
            const std::uint64_t* rl = row(l);
            for (int w = 0; w < words_; ++w) {
                const std::uint64_t m = mask[static_cast<std::size_t>(w)];
                if ((rl[w] & m) != m) {
                    return false;
                }
            }
        }
        return true;
    }

    bool is_bipartite_complete(const int* a_lits,
                               std::size_t na,
                               const int* b_lits,
                               std::size_t nb) const noexcept {
        for (std::size_t ia = 0; ia < na; ++ia) {
            const std::uint64_t* ra = row(a_lits[ia]);
            for (std::size_t ib = 0; ib < nb; ++ib) {
                const int b = b_lits[ib];
                if (((ra[static_cast<std::size_t>(b >> 6)] >> (b & 63)) & 1ULL) == 0ULL) {
                    return false;
                }
            }
        }
        return true;
    }

    bool is_bipartite_complete(const std::vector<int>& a_lits,
                               const std::vector<int>& b_lits) const noexcept {
        return is_bipartite_complete(a_lits.data(), a_lits.size(), b_lits.data(), b_lits.size());
    }

private:
    int rows_ = 0;
    int words_ = 0;
    std::vector<std::uint64_t> data_;
};

inline int comp_lit(int l, int n) noexcept {
    return (l < n) ? (l + n) : (l - n);
}

bool normalize_lits_check_consistent(std::vector<int>& lits, int n) {
    if (lits.empty()) return true;
    std::sort(lits.begin(), lits.end());
    lits.erase(std::unique(lits.begin(), lits.end()), lits.end());
    for (int l : lits) {
        if (l < n) {
            if (std::binary_search(lits.begin(), lits.end(), l + n)) {
                return false;
            }
        } else {
            break;
        }
    }
    return true;
}

struct CompiledCE {
    bool inconsistent = false;
    std::vector<int> cond;        // op.pre U ce.cond (2N lits, sorted unique)
    std::vector<int> cond_only;   // ce.cond \ op.pre (2N lits, sorted unique; for v28 forced-CE)
    std::vector<int> adds;        // op.add_effects U ce.adds (base fact IDs, sorted unique)
    std::vector<int> effs;        // pos(adds) U neg(dels \ adds) (2N lits, sorted unique)
    std::vector<int> dels_lit;    // comp_lit(e, N) for e in effs (literals falsified by CE)
    std::vector<int> forced_dels; // v28: literals unconditionally killed whenever this CE fires
};

struct CompiledOp {
    bool inconsistent = false;
    std::vector<int> pre;         // 2N lits, sorted unique
    std::vector<int> uncond_adds; // base fact IDs, sorted unique
    std::vector<int> uncond_effs; // pos(uncond_adds) U neg(uncond_dels \ uncond_adds)
    std::vector<int> uncond_dels; // comp_lit(e, N) for e in uncond_effs

    // For backward h2 (both STRIPS and CE-safe over-approximating regression):
    std::vector<int> touched;     // comp_lit(l, N) for all l in uncond_effs U active_ces(o).effs
    std::vector<int> post_req;    // safe_post_req(o)

    std::vector<CompiledCE> ces;
};

struct DirtyTracker {
    int L = 0;
    int W = 0;
    int WW = 0;
    std::vector<std::uint8_t> cur_d;
    std::vector<std::uint8_t> nxt_d;
    std::vector<std::uint64_t> cur_dw;
    std::vector<std::uint64_t> nxt_dw;
    std::vector<int> cur_lits;
    std::vector<int> nxt_lits;
    std::vector<std::uint64_t> cur_diag_dw;
    std::vector<std::uint64_t> nxt_diag_dw;
    bool cur_diag_dirty = false;
    bool nxt_diag_dirty = false;
    bool cur_dw_used = false;
    bool nxt_dw_used = false;

    void init(int num_lits, int num_words) {
        L = num_lits;
        W = num_words;
        WW = (W + 63) / 64;
        cur_d.assign(static_cast<std::size_t>(L), 0);
        nxt_d.assign(static_cast<std::size_t>(L), 0);
        cur_dw.assign(static_cast<std::size_t>(L) * static_cast<std::size_t>(WW), 0ULL);
        nxt_dw.assign(static_cast<std::size_t>(L) * static_cast<std::size_t>(WW), 0ULL);
        cur_lits.clear();
        nxt_lits.clear();
        cur_diag_dw.assign(static_cast<std::size_t>(WW), 0ULL);
        nxt_diag_dw.assign(static_cast<std::size_t>(WW), 0ULL);
        cur_diag_dirty = false;
        nxt_diag_dirty = false;
        cur_dw_used = false;
        nxt_dw_used = false;
    }

    inline void mark_cur_lit_only(int lit) noexcept {
        if (!cur_d[static_cast<std::size_t>(lit)]) {
            cur_d[static_cast<std::size_t>(lit)] = 1;
            cur_lits.push_back(lit);
        }
    }

    inline void mark_cur_word(int lit, int w) noexcept {
        cur_dw_used = true;
        if (!cur_d[static_cast<std::size_t>(lit)]) {
            cur_d[static_cast<std::size_t>(lit)] = 1;
            cur_lits.push_back(lit);
        }
        cur_dw[static_cast<std::size_t>(lit) * static_cast<std::size_t>(WW) +
               static_cast<std::size_t>(w >> 6)] |= (1ULL << (w & 63));
    }

    inline void mark_nxt_word(int lit, int w) noexcept {
        nxt_dw_used = true;
        if (!nxt_d[static_cast<std::size_t>(lit)]) {
            nxt_d[static_cast<std::size_t>(lit)] = 1;
            nxt_lits.push_back(lit);
        }
        nxt_dw[static_cast<std::size_t>(lit) * static_cast<std::size_t>(WW) +
               static_cast<std::size_t>(w >> 6)] |= (1ULL << (w & 63));
    }

    inline void mark_nxt_diag_word(int w) noexcept {
        nxt_diag_dirty = true;
        nxt_diag_dw[static_cast<std::size_t>(w >> 6)] |= (1ULL << (w & 63));
    }

    void advance_round() {
        if (cur_dw_used) {
            for (int l : cur_lits) {
                cur_d[static_cast<std::size_t>(l)] = 0;
                std::memset(cur_dw.data() + static_cast<std::size_t>(l) * static_cast<std::size_t>(WW),
                            0, static_cast<std::size_t>(WW) * sizeof(std::uint64_t));
            }
        } else {
            for (int l : cur_lits) {
                cur_d[static_cast<std::size_t>(l)] = 0;
            }
        }
        cur_lits.clear();
        if (cur_diag_dirty) {
            std::fill(cur_diag_dw.begin(), cur_diag_dw.end(), 0ULL);
        }
        cur_d.swap(nxt_d);
        cur_dw.swap(nxt_dw);
        cur_lits.swap(nxt_lits);
        cur_diag_dw.swap(nxt_diag_dw);
        cur_diag_dirty = nxt_diag_dirty;
        nxt_diag_dirty = false;
        cur_dw_used = nxt_dw_used;
        nxt_dw_used = false;
    }
};

// In-place 6-stage SWAR 64x64 bit-matrix transpose:
// After transpose_64x64(a), bit r of a[c] equals the original bit c of a[r].
inline void transpose_64x64(std::uint64_t a[64]) noexcept {
    constexpr std::uint64_t kM32 = 0x00000000FFFFFFFFULL;
    constexpr std::uint64_t kM16 = 0x0000FFFF0000FFFFULL;
    constexpr std::uint64_t kM8  = 0x00FF00FF00FF00FFULL;
    constexpr std::uint64_t kM4  = 0x0F0F0F0F0F0F0F0FULL;
    constexpr std::uint64_t kM2  = 0x3333333333333333ULL;
    constexpr std::uint64_t kM1  = 0x5555555555555555ULL;

    for (int k = 0; k < 32; ++k) {
        std::uint64_t t = ((a[k] >> 32) ^ a[k + 32]) & kM32;
        a[k + 32] ^= t;
        a[k] ^= (t << 32);
    }
    for (int j = 0; j < 64; j += 32) {
        for (int k = 0; k < 16; ++k) {
            std::uint64_t t = ((a[j + k] >> 16) ^ a[j + k + 16]) & kM16;
            a[j + k + 16] ^= t;
            a[j + k] ^= (t << 16);
        }
    }
    for (int j = 0; j < 64; j += 16) {
        for (int k = 0; k < 8; ++k) {
            std::uint64_t t = ((a[j + k] >> 8) ^ a[j + k + 8]) & kM8;
            a[j + k + 8] ^= t;
            a[j + k] ^= (t << 8);
        }
    }
    for (int j = 0; j < 64; j += 8) {
        for (int k = 0; k < 4; ++k) {
            std::uint64_t t = ((a[j + k] >> 4) ^ a[j + k + 4]) & kM4;
            a[j + k + 4] ^= t;
            a[j + k] ^= (t << 4);
        }
    }
    for (int j = 0; j < 64; j += 4) {
        for (int k = 0; k < 2; ++k) {
            std::uint64_t t = ((a[j + k] >> 2) ^ a[j + k + 2]) & kM2;
            a[j + k + 2] ^= t;
            a[j + k] ^= (t << 2);
        }
    }
    for (int j = 0; j < 64; j += 2) {
        std::uint64_t t = ((a[j] >> 1) ^ a[j + 1]) & kM1;
        a[j + 1] ^= t;
        a[j] ^= (t << 1);
    }
}

struct DirtyTileEntry {
    std::uint16_t ti = 0;
    std::uint16_t tj = 0;
    std::uint32_t head = ~0U;
    std::uint32_t new_bits = 0;
    std::uint64_t row_mask = 0ULL;
};

struct DeltaNode {
    std::uint64_t add = 0ULL;
    std::uint32_t next = ~0U;
    std::uint8_t k = 0;
};

struct DirtyTileTracker {
    int L = 0;
    int T = 0;
    std::vector<std::int32_t> tile_slot;
    std::vector<DirtyTileEntry> dirty_tiles;
    std::vector<DeltaNode> delta_nodes;

    void init(int num_lits, int num_words) {
        L = num_lits;
        T = num_words;
        tile_slot.assign(static_cast<std::size_t>(T) * static_cast<std::size_t>(T), -1);
        dirty_tiles.clear();
        delta_nodes.clear();
        dirty_tiles.reserve(1024);
        delta_nodes.reserve(4096);
    }

    bool needs_flush() const noexcept {
        return delta_nodes.size() >= (1U << 19);
    }

    inline void mark(int e, int w, std::uint64_t non_diag_add) {
        const int ti = e >> 6;
        const int tj = w;
        const std::size_t idx =
            static_cast<std::size_t>(ti) * static_cast<std::size_t>(T) + static_cast<std::size_t>(tj);
        const std::uint32_t node_idx = static_cast<std::uint32_t>(delta_nodes.size());
        const std::uint8_t k = static_cast<std::uint8_t>(e & 63);
        const std::uint32_t nb = static_cast<std::uint32_t>(std::popcount(non_diag_add));
        std::int32_t slot = tile_slot[idx];
        if (slot < 0) {
            slot = static_cast<std::int32_t>(dirty_tiles.size());
            tile_slot[idx] = slot;
            delta_nodes.push_back(DeltaNode{non_diag_add, ~0U, k});
            dirty_tiles.push_back(DirtyTileEntry{
                static_cast<std::uint16_t>(ti),
                static_cast<std::uint16_t>(tj),
                node_idx,
                nb,
                1ULL << k
            });
        } else {
            DirtyTileEntry& ent = dirty_tiles[static_cast<std::size_t>(slot)];
            delta_nodes.push_back(DeltaNode{non_diag_add, ent.head, k});
            ent.head = node_idx;
            ent.new_bits += nb;
            ent.row_mask |= (1ULL << k);
        }
    }

    void symmetrize_and_clear(BitMatrix& reach, DirtyTracker& dt) noexcept {
        std::uint64_t tile[64];
        for (const DirtyTileEntry& ent : dirty_tiles) {
            const int ti = static_cast<int>(ent.ti);
            const int tj = static_cast<int>(ent.tj);
            const int r0_j = tj << 6;
            const int h_j = std::min(64, L - r0_j);
            const int rc = std::popcount(ent.row_mask);

            if (ent.new_bits < 16U || rc <= 2) {
                // Sparse fast path: scatter ONLY the exact newly added delta bits.
                for (std::uint32_t ni = ent.head; ni != ~0U; ni = delta_nodes[ni].next) {
                    const DeltaNode& dn = delta_nodes[ni];
                    const std::uint64_t ebit = 1ULL << dn.k;
                    std::uint64_t bits = dn.add;
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        if (b >= h_j) break;
                        const int m = r0_j + b;
                        std::uint64_t& dst = reach.row(m)[ti];
                        if ((dst & ebit) == 0ULL) {
                            dst |= ebit;
                            dt.mark_nxt_word(m, ti);
                        }
                    }
                }
            } else {
                // Dense SWAR 64x64 bit-transpose path over ONLY newly added delta bits.
                std::memset(tile, 0, sizeof(tile));
                for (std::uint32_t ni = ent.head; ni != ~0U; ni = delta_nodes[ni].next) {
                    const DeltaNode& dn = delta_nodes[ni];
                    tile[dn.k] |= dn.add;
                }
                transpose_64x64(tile);
                for (int b = 0; b < h_j; ++b) {
                    const std::uint64_t col = tile[b];
                    if (col == 0ULL) continue;
                    const int m = r0_j + b;
                    std::uint64_t* rm_row = reach.row(m);
                    const std::uint64_t add = col & ~rm_row[ti];
                    if (add != 0ULL) {
                        rm_row[ti] |= add;
                        dt.mark_nxt_word(m, ti);
                    }
                }
            }

            tile_slot[static_cast<std::size_t>(ti) * static_cast<std::size_t>(T) +
                      static_cast<std::size_t>(tj)] = -1;
        }
        dirty_tiles.clear();
        delta_nodes.clear();
    }
};

inline void or_word_deferred(BitMatrix& reach,
                             int e,
                             int w,
                             std::uint64_t val,
                             std::vector<std::uint64_t>& diag_bits,
                             DirtyTracker& dt,
                             DirtyTileTracker& tiles) {
    std::uint64_t* re = reach.row(e);
    const std::uint64_t add = val & ~re[w];
    if (add == 0ULL) return;
    re[w] |= add;
    dt.mark_nxt_word(e, w);
    std::uint64_t non_diag_add = add;
    if (w == (e >> 6)) {
        const std::uint64_t ebit = 1ULL << (e & 63);
        if ((add & ebit) != 0ULL) {
            diag_bits[static_cast<std::size_t>(w)] |= ebit;
            dt.mark_nxt_diag_word(w);
            non_diag_add &= ~ebit;
        }
    }
    if (non_diag_add == 0ULL) return;
    // Hybrid symmetrization:
    // - Sparse words (<= 4 newly set bits): symmetrize immediately in-place for zero
    //   delta-buffer overhead and immediate Gauss-Seidel round convergence.
    // - Dense words (> 4 newly set bits): defer to round-end 64x64 SWAR bit-transpose
    //   to coalesce random-row writes into sequential tile transposes.
    if (std::popcount(non_diag_add) <= 4) {
        const int ew = e >> 6;
        const std::uint64_t ebit = 1ULL << (e & 63);
        const int base = w << 6;
        std::uint64_t bits = non_diag_add;
        while (bits != 0ULL) {
            const int b = std::countr_zero(bits);
            bits &= (bits - 1ULL);
            const int m = base + b;
            std::uint64_t& dst = reach.row(m)[ew];
            if ((dst & ebit) == 0ULL) {
                dst |= ebit;
                dt.mark_nxt_word(m, ew);
            }
        }
        return;
    }
    tiles.mark(e, w, non_diag_add);
}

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

struct VectorIntHash {
    std::size_t operator()(const std::vector<int>& v) const noexcept {
        std::uint64_t h = static_cast<std::size_t>(v.size()) * 0x9e3779b97f4a7c15ULL;
        for (int a : v) {
            std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(a));
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return static_cast<std::size_t>(h);
    }
};

struct SmallOmitKey {
    int pred_id = -1;
    int omit_pos = -1;
    int a0 = -1;
    int a1 = -1;

    bool operator==(const SmallOmitKey& o) const noexcept {
        return pred_id == o.pred_id && omit_pos == o.omit_pos && a0 == o.a0 && a1 == o.a1;
    }
};

struct SmallOmitKeyHash {
    std::size_t operator()(const SmallOmitKey& k) const noexcept {
        std::uint64_t h = static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.pred_id));
        h = (h * 0x9e3779b97f4a7c15ULL) ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.omit_pos));
        h = (h * 0xbf58476d1ce4e5b9ULL) ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.a0));
        h = (h * 0x94d049bb133111ebULL) ^ static_cast<std::uint64_t>(static_cast<std::uint32_t>(k.a1));
        h ^= h >> 31;
        return static_cast<std::size_t>(h);
    }
};

struct ExactOneCompression {
    int N = 0;
    int L = 0;
    std::vector<int> fact_group;      // [0..N): exact_one group id, or -1
    std::vector<int> neg_lit;         // [0..N): compressed neg literal in [N, L), or -1 if dropped
    std::vector<int> neg_lit_to_fact; // [0..L-N): base fact f for compressed neg literal N + idx

    inline int comp_lit(int l) const noexcept {
        return (l < N) ? neg_lit[static_cast<std::size_t>(l)]
                       : neg_lit_to_fact[static_cast<std::size_t>(l - N)];
    }
};

ExactOneCompression compute_exact_one_compression(
    const Task& task,
    ResourceGuard& guard,
    const std::chrono::steady_clock::time_point& start_tp,
    double verify_budget_sec) {
    const int N = task.num_base_facts;
    ExactOneCompression out;
    out.N = N;
    out.fact_group.assign(static_cast<std::size_t>(N), -1);
    out.neg_lit.resize(static_cast<std::size_t>(N));

    auto finalize_uncompressed = [&]() -> ExactOneCompression {
        out.L = 2 * N;
        out.neg_lit_to_fact.resize(static_cast<std::size_t>(N));
        for (int f = 0; f < N; ++f) {
            out.neg_lit[static_cast<std::size_t>(f)] = N + f;
            out.neg_lit_to_fact[static_cast<std::size_t>(f)] = f;
        }
        return out;
    };

    // When 2*N <= 64 (1 single uint64 word), compression cannot reduce W below 1 and
    // keeping all 2N literals avoids parsing overhead while preserving exact v19/v20 parity.
    if (2 * N <= 64 || task.fact_names.size() < static_cast<std::size_t>(N)) {
        return finalize_uncompressed();
    }

    auto verify_elapsed = [&]() -> double {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - start_tp).count();
    };

    // 1. Mark facts forbidden from entering any exact_one group:
    //    any fact in task.goal_neg, op.neg_pre, ce.neg_cond, ce.adds, or ce.dels.
    std::vector<std::uint8_t> forbidden(static_cast<std::size_t>(N), 0);
    for (int f : task.goal_neg) {
        if (f >= 0 && f < N) forbidden[static_cast<std::size_t>(f)] = 1;
    }
    const int num_ops = static_cast<int>(task.operators.size());
    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        if ((op_idx & 4095) == 0) {
            guard.check_periodic();
            if (verify_elapsed() >= verify_budget_sec) return finalize_uncompressed();
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
        for (int f : op.neg_pre) {
            if (f >= 0 && f < N) forbidden[static_cast<std::size_t>(f)] = 1;
        }
        for (const CondEffect& ce : op.cond_effects) {
            for (int f : ce.neg_cond) {
                if (f >= 0 && f < N) forbidden[static_cast<std::size_t>(f)] = 1;
            }
            for (int f : ce.adds) {
                if (f >= 0 && f < N) forbidden[static_cast<std::size_t>(f)] = 1;
            }
            for (int f : ce.dels) {
                if (f >= 0 && f < N) forbidden[static_cast<std::size_t>(f)] = 1;
            }
        }
    }

    // 2. Parse base fact names and instantiate lifted_invariants (+ syntactic omit-1 fallback).
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> pred_intern;
    std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> arg_intern;
    auto intern = [](auto& tbl, std::string_view sv) -> int {
        auto it = tbl.find(sv);
        if (it != tbl.end()) return it->second;
        int id = static_cast<int>(tbl.size());
        tbl.emplace(std::string(sv), id);
        return id;
    };

    const bool has_lifted = !task.lifted_invariants.empty();
    std::vector<std::vector<int>> pred_to_facts;
    std::vector<std::uint32_t> fact_args_off(static_cast<std::size_t>(N) + 1, 0);
    std::vector<int> fact_args_data;
    fact_args_data.reserve(static_cast<std::size_t>(N) * 2ULL);
    std::vector<int> fact_pred(static_cast<std::size_t>(N), -1);
    std::vector<int> arg_ids;

    for (int f = 0; f < N; ++f) {
        if ((f & 4095) == 0) {
            guard.check_periodic();
            if (verify_elapsed() >= verify_budget_sec) return finalize_uncompressed();
        }
        fact_args_off[static_cast<std::size_t>(f)] = static_cast<std::uint32_t>(fact_args_data.size());
        fact_args_off[static_cast<std::size_t>(f + 1)] = static_cast<std::uint32_t>(fact_args_data.size());

        std::string_view sv(task.fact_names[static_cast<std::size_t>(f)]);
        while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '(')) {
            sv.remove_prefix(1);
        }
        while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == ')')) {
            sv.remove_suffix(1);
        }
        if (sv.empty()) continue;

        auto next_tok = [&](std::size_t& pos) -> std::string_view {
            while (pos < sv.size() && (sv[pos] == ' ' || sv[pos] == '\t')) ++pos;
            std::size_t start = pos;
            while (pos < sv.size() && sv[pos] != ' ' && sv[pos] != '\t') ++pos;
            return sv.substr(start, pos - start);
        };

        std::size_t pos = 0;
        std::string_view pred_tok = next_tok(pos);
        if (pred_tok.empty()) continue;
        const int pred_id = intern(pred_intern, pred_tok);
        fact_pred[static_cast<std::size_t>(f)] = pred_id;

        arg_ids.clear();
        while (pos < sv.size()) {
            std::string_view arg_tok = next_tok(pos);
            if (arg_tok.empty()) break;
            arg_ids.push_back(intern(arg_intern, arg_tok));
        }

        if (static_cast<std::size_t>(pred_id) >= pred_to_facts.size()) {
            pred_to_facts.resize(static_cast<std::size_t>(pred_id) + 1);
        }
        pred_to_facts[static_cast<std::size_t>(pred_id)].push_back(f);
        fact_args_data.insert(fact_args_data.end(), arg_ids.begin(), arg_ids.end());
        fact_args_off[static_cast<std::size_t>(f + 1)] =
            static_cast<std::uint32_t>(fact_args_data.size());
    }

    std::vector<std::vector<int>> candidates;
    std::vector<std::uint8_t> cand_covered(static_cast<std::size_t>(N), 0);
    int cand_covered_cnt = 0;

    if (has_lifted) {
        std::unordered_map<std::vector<int>, std::vector<int>, VectorIntHash> lifted_groups;
        std::vector<int> fixed_key;
        std::vector<int> expected_consts;
        for (const LiftedInvariant& inv : task.lifted_invariants) {
            guard.check_periodic();
            if (verify_elapsed() >= verify_budget_sec) break;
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
                for (std::size_t p = 0; p < part_arity; ++p) {
                    if (part.args[p].kind == LiftedInvariantArg::Kind::Const) {
                        auto ait = arg_intern.find(part.args[p].const_name);
                        if (ait == arg_intern.end()) {
                            const_missing = true;
                            break;
                        }
                        expected_consts[p] = ait->second;
                    }
                }
                if (const_missing) continue;

                for (int f : pred_to_facts[pid]) {
                    const std::uint32_t abeg = fact_args_off[static_cast<std::size_t>(f)];
                    const std::uint32_t aend = fact_args_off[static_cast<std::size_t>(f + 1)];
                    if (static_cast<std::size_t>(aend - abeg) != part_arity) continue;

                    fixed_key.assign(static_cast<std::size_t>(inv.arity), -1);
                    bool ok = true;
                    for (std::size_t p = 0; p < part_arity; ++p) {
                        const int aid = fact_args_data[abeg + p];
                        const LiftedInvariantArg& la = part.args[p];
                        if (la.kind == LiftedInvariantArg::Kind::Counted) {
                            continue;
                        } else if (la.kind == LiftedInvariantArg::Kind::Const) {
                            if (aid != expected_consts[p]) {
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
                    for (int f : vec) {
                        if (!cand_covered[static_cast<std::size_t>(f)]) {
                            cand_covered[static_cast<std::size_t>(f)] = 1;
                            ++cand_covered_cnt;
                        }
                    }
                    candidates.push_back(std::move(vec));
                }
            }
        }
    }

    // Fast syntactic omit-1 candidates (arity 1..3) when lifted invariants are absent or sparse.
    if ((!has_lifted || cand_covered_cnt * 2 < N) && verify_elapsed() < verify_budget_sec * 0.6) {
        std::unordered_map<SmallOmitKey, std::vector<int>, SmallOmitKeyHash> omit_map;
        omit_map.reserve(static_cast<std::size_t>(N));
        for (int f = 0; f < N; ++f) {
            if ((f & 4095) == 0) {
                guard.check_periodic();
                if (verify_elapsed() >= verify_budget_sec * 0.6) break;
            }
            const int pid = fact_pred[static_cast<std::size_t>(f)];
            if (pid < 0) continue;
            const std::uint32_t abeg = fact_args_off[static_cast<std::size_t>(f)];
            const std::uint32_t aend = fact_args_off[static_cast<std::size_t>(f + 1)];
            const int arity = static_cast<int>(aend - abeg);
            if (arity == 1) {
                omit_map[SmallOmitKey{pid, 0, -1, -1}].push_back(f);
            } else if (arity == 2) {
                const int a0 = fact_args_data[abeg];
                const int a1 = fact_args_data[abeg + 1];
                omit_map[SmallOmitKey{pid, 0, a1, -1}].push_back(f);
                omit_map[SmallOmitKey{pid, 1, a0, -1}].push_back(f);
            } else if (arity == 3) {
                const int a0 = fact_args_data[abeg];
                const int a1 = fact_args_data[abeg + 1];
                const int a2 = fact_args_data[abeg + 2];
                omit_map[SmallOmitKey{pid, 0, a1, a2}].push_back(f);
                omit_map[SmallOmitKey{pid, 1, a0, a2}].push_back(f);
                omit_map[SmallOmitKey{pid, 2, a0, a1}].push_back(f);
            }
        }
        for (auto& kv : omit_map) {
            auto& vec = kv.second;
            if (vec.size() < 2) continue;
            std::sort(vec.begin(), vec.end());
            vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
            if (vec.size() >= 2) {
                candidates.push_back(std::move(vec));
            }
        }
    }

    // Free parsing temporaries before building operator touch CSR.
    decltype(pred_intern)().swap(pred_intern);
    decltype(arg_intern)().swap(arg_intern);
    decltype(pred_to_facts)().swap(pred_to_facts);
    decltype(fact_args_off)().swap(fact_args_off);
    decltype(fact_args_data)().swap(fact_args_data);
    decltype(fact_pred)().swap(fact_pred);
    decltype(cand_covered)().swap(cand_covered);

    if (candidates.empty()) {
        return finalize_uncompressed();
    }

    // Filter candidates up-front by init_count == 1 and no forbidden facts, then sort largest first.
    {
        std::size_t w = 0;
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            const auto& g = candidates[i];
            if (g.size() < 2) continue;
            int init_cnt = 0;
            bool ok = true;
            for (int f : g) {
                if (f < 0 || f >= N || forbidden[static_cast<std::size_t>(f)]) {
                    ok = false;
                    break;
                }
                if (task.initial_state.test(f)) {
                    ++init_cnt;
                    if (init_cnt > 1) {
                        ok = false;
                        break;
                    }
                }
            }
            if (ok && init_cnt == 1) {
                if (w != i) candidates[w] = std::move(candidates[i]);
                ++w;
            }
        }
        candidates.resize(w);
    }

    if (candidates.empty()) {
        return finalize_uncompressed();
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const std::vector<int>& a, const std::vector<int>& b) {
                  if (a.size() != b.size()) return a.size() > b.size();
                  return a < b;
              });
    candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

    // 3. Build CSR reverse index fact -> touching ops (add_effects U del_effects only;
    //    CE-touched facts are already marked forbidden).
    std::vector<int> fact_op_stamp(static_cast<std::size_t>(N), 0);
    std::vector<std::uint32_t> degree(static_cast<std::size_t>(N), 0);
    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        if ((op_idx & 4095) == 0) {
            guard.check_periodic();
            if (verify_elapsed() >= verify_budget_sec) return finalize_uncompressed();
        }
        const int st = op_idx + 1;
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
        auto cnt_f = [&](int f) {
            if (f >= 0 && f < N && !forbidden[static_cast<std::size_t>(f)]) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (fact_op_stamp[uf] != st) {
                    fact_op_stamp[uf] = st;
                    ++degree[uf];
                }
            }
        };
        for (int f : op.add_effects) cnt_f(f);
        for (int f : op.del_effects) cnt_f(f);
    }

    std::vector<std::uint32_t> touch_off(static_cast<std::size_t>(N) + 1, 0);
    for (int f = 0; f < N; ++f) {
        touch_off[static_cast<std::size_t>(f + 1)] =
            touch_off[static_cast<std::size_t>(f)] + degree[static_cast<std::size_t>(f)];
    }
    std::vector<int> touch_ops(touch_off.back(), 0);
    std::vector<std::uint32_t> write_pos = touch_off;
    std::fill(fact_op_stamp.begin(), fact_op_stamp.end(), 0);
    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        if ((op_idx & 4095) == 0) {
            guard.check_periodic();
            if (verify_elapsed() >= verify_budget_sec) return finalize_uncompressed();
        }
        const int st = op_idx + 1;
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
        auto fill_f = [&](int f) {
            if (f >= 0 && f < N && !forbidden[static_cast<std::size_t>(f)]) {
                const std::size_t uf = static_cast<std::size_t>(f);
                if (fact_op_stamp[uf] != st) {
                    fact_op_stamp[uf] = st;
                    touch_ops[write_pos[uf]++] = op_idx;
                }
            }
        };
        for (int f : op.add_effects) fill_f(f);
        for (int f : op.del_effects) fill_f(f);
    }

    // 4. Greedily verify candidate exact-1 groups (disjoint, largest first).
    std::vector<int> in_g_stamp(static_cast<std::size_t>(N), 0);
    std::vector<int> op_seen_stamp(static_cast<std::size_t>(num_ops), 0);
    std::vector<int> add_stamp(static_cast<std::size_t>(N), 0);
    std::vector<int> pre_stamp(static_cast<std::size_t>(N), 0);
    std::vector<int> del_stamp(static_cast<std::size_t>(N), 0);
    int g_stamp = 0;
    int op_stamp = 0;
    int num_groups = 0;

    for (std::size_t ci = 0; ci < candidates.size(); ++ci) {
        if ((ci & 63U) == 0U) {
            guard.check_periodic();
            if (verify_elapsed() >= verify_budget_sec) break;
        }
        const std::vector<int>& g = candidates[ci];
        bool disjoint = true;
        for (int f : g) {
            if (out.fact_group[static_cast<std::size_t>(f)] >= 0) {
                disjoint = false;
                break;
            }
        }
        if (!disjoint) continue;

        ++g_stamp;
        for (int f : g) {
            in_g_stamp[static_cast<std::size_t>(f)] = g_stamp;
        }

        bool valid_exact_one = true;
        const int g_size = static_cast<int>(g.size());
        for (int f : g) {
            const std::uint32_t tb = touch_off[static_cast<std::size_t>(f)];
            const std::uint32_t te = touch_off[static_cast<std::size_t>(f + 1)];
            for (std::uint32_t ti = tb; ti < te; ++ti) {
                const int op_idx = touch_ops[ti];
                if (op_seen_stamp[static_cast<std::size_t>(op_idx)] == g_stamp) continue;
                op_seen_stamp[static_cast<std::size_t>(op_idx)] = g_stamp;

                const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
                ++op_stamp;

                // Check pos_pre intersection with G (and out-of-range pos_pre -> dead op).
                int p_cnt = 0;
                int f_pre = -1;
                bool op_dead = false;
                for (int pf : op.pos_pre) {
                    if (pf < 0 || pf >= N) {
                        op_dead = true;
                        break;
                    }
                    const std::size_t upf = static_cast<std::size_t>(pf);
                    if (in_g_stamp[upf] == g_stamp && pre_stamp[upf] != op_stamp) {
                        pre_stamp[upf] = op_stamp;
                        ++p_cnt;
                        if (p_cnt == 1) {
                            f_pre = pf;
                        } else {
                            // Requires >= 2 distinct facts of G -> never applicable under |s cap G| == 1.
                            op_dead = true;
                            break;
                        }
                    }
                }
                if (op_dead) continue;

                // Unique unconditional adds in G.
                int a_cnt = 0;
                int f_add = -1;
                for (int af : op.add_effects) {
                    if (af < 0 || af >= N) continue;
                    const std::size_t uaf = static_cast<std::size_t>(af);
                    if (in_g_stamp[uaf] == g_stamp && add_stamp[uaf] != op_stamp) {
                        add_stamp[uaf] = op_stamp;
                        ++a_cnt;
                        if (a_cnt == 1) {
                            f_add = af;
                        } else {
                            valid_exact_one = false;
                            break;
                        }
                    }
                }
                if (!valid_exact_one) break;

                // Unique effective deletes in G (del \ add, under add-after-delete semantics).
                int d_eff_cnt = 0;
                bool pre_deleted = false;
                for (int df : op.del_effects) {
                    if (df < 0 || df >= N) continue;
                    const std::size_t udf = static_cast<std::size_t>(df);
                    if (in_g_stamp[udf] == g_stamp &&
                        add_stamp[udf] != op_stamp &&
                        del_stamp[udf] != op_stamp) {
                        del_stamp[udf] = op_stamp;
                        ++d_eff_cnt;
                        if (df == f_pre) pre_deleted = true;
                    }
                }

                if (a_cnt == 0) {
                    // Never delete a fact in G without unconditionally adding a fact in G.
                    if (d_eff_cnt > 0) {
                        valid_exact_one = false;
                        break;
                    }
                } else {
                    // a_cnt == 1 (adds f_add in G):
                    if (p_cnt == 1) {
                        // Either f_pre == f_add (net-unchanged) or f_pre != f_add and f_pre deleted.
                        if (f_pre != f_add && !pre_deleted) {
                            valid_exact_one = false;
                            break;
                        }
                    } else {
                        // No precondition in G: must effectively delete ALL facts in G \ {f_add}.
                        if (d_eff_cnt != g_size - 1) {
                            valid_exact_one = false;
                            break;
                        }
                    }
                }
            }
            if (!valid_exact_one) break;
        }

        if (valid_exact_one) {
            const int gid = num_groups++;
            for (int f : g) {
                out.fact_group[static_cast<std::size_t>(f)] = gid;
            }
        }
    }

    // Assign compressed negative literal IDs: facts in exact_one groups drop neg_lit (-1).
    int next_lit = N;
    out.neg_lit_to_fact.reserve(static_cast<std::size_t>(N));
    for (int f = 0; f < N; ++f) {
        if (out.fact_group[static_cast<std::size_t>(f)] >= 0) {
            out.neg_lit[static_cast<std::size_t>(f)] = -1;
        } else {
            out.neg_lit[static_cast<std::size_t>(f)] = next_lit++;
            out.neg_lit_to_fact.push_back(f);
        }
    }
    out.L = next_lit;
    return out;
}

bool normalize_compressed_lits_check_consistent(std::vector<int>& lits,
                                                const ExactOneCompression& comp) {
    if (lits.empty()) return true;
    std::sort(lits.begin(), lits.end());
    lits.erase(std::unique(lits.begin(), lits.end()), lits.end());
    const int n = comp.N;
    const std::size_t k = lits.size();
    for (std::size_t i = 0; i < k; ++i) {
        const int l = lits[i];
        if (l >= n) break;
        const int nl = comp.neg_lit[static_cast<std::size_t>(l)];
        if (nl >= 0 && std::binary_search(lits.begin(), lits.end(), nl)) {
            return false;
        }
        const int gi = comp.fact_group[static_cast<std::size_t>(l)];
        if (gi >= 0) {
            for (std::size_t j = i + 1; j < k && lits[j] < n; ++j) {
                if (comp.fact_group[static_cast<std::size_t>(lits[j])] == gi) {
                    return false;
                }
            }
        }
    }
    return true;
}

inline void or_word_and_symmetrize(BitMatrix& reach,
                                   int e,
                                   int w,
                                   std::uint64_t val,
                                   std::vector<std::uint64_t>& diag_bits,
                                   DirtyTracker& dt) noexcept {
    std::uint64_t* re = reach.row(e);
    const std::uint64_t add = val & ~re[w];
    if (add == 0ULL) return;
    re[w] |= add;
    dt.mark_nxt_word(e, w);
    const int ew = e >> 6;
    const std::uint64_t ebit = 1ULL << (e & 63);
    const int base = w << 6;
    std::uint64_t bits = add;
    while (bits != 0ULL) {
        const int b = std::countr_zero(bits);
        bits &= (bits - 1ULL);
        const int m = base + b;
        reach.row(m)[ew] |= ebit;
        dt.mark_nxt_word(m, ew);
        if (m == e) {
            diag_bits[static_cast<std::size_t>(w)] |= (1ULL << b);
            dt.mark_nxt_diag_word(w);
        }
    }
}

inline void mark_pair_reachable(BitMatrix& reach,
                                int a,
                                int b,
                                std::vector<std::uint64_t>& diag_bits,
                                DirtyTracker& dt) noexcept {
    if (!reach.test(a, b)) {
        reach.set_symmetric(a, b);
        dt.mark_nxt_word(a, b >> 6);
        dt.mark_nxt_word(b, a >> 6);
        if (a == b) {
            const int aw = a >> 6;
            diag_bits[static_cast<std::size_t>(aw)] |= (1ULL << (a & 63));
            dt.mark_nxt_diag_word(aw);
        }
    }
}

H2Result run_h2_pruning_v20(Task& task,
                            ResourceGuard& guard,
                            double time_budget_sec,
                            bool allow_ce_backward,
                            bool fast_v19,
                            bool scale_v20,
                            bool use_v22_hygiene,
                            bool use_v24_ce_bailout,
                            bool use_v28_h2) {
    guard.check_periodic();
    H2Result res;

    const bool use_scale = fast_v19 && scale_v20;
    const int max_facts = use_scale ? 20000 : (fast_v19 ? 12500 : 3200);
    const std::size_t max_ops = use_scale ? 140000ULL : 100000ULL;
    if (task.has_axioms() || task.has_extra_conds() ||
        task.num_base_facts <= 0 || task.num_base_facts > max_facts ||
        task.operators.size() > max_ops ||
        time_budget_sec <= 0.0) {
        return res;
    }

    const int N = task.num_base_facts;
    const int L = 2 * N;
    const int W = (L + 63) / 64;
    const bool has_ce = task.has_conditional_effects();
    const bool do_bwd = (!has_ce || allow_ce_backward);

    // Estimate BitMatrix + zero-mask CompiledOp footprint before allocating to avoid 4 GiB RLIMIT_AS spikes.
    {
        const std::size_t max_h2_bytes =
            use_scale ? (512ULL << 20) : (fast_v19 ? (256ULL << 20) : (128ULL << 20));
        const std::size_t num_ops_sz = task.operators.size();
        std::size_t total_ces = 0;
        for (const auto& op : task.operators) {
            total_ces += op.cond_effects.size();
        }
        const std::size_t matrix_bytes =
            (do_bwd ? 2ULL : 1ULL) * static_cast<std::size_t>(L) * static_cast<std::size_t>(W) *
            sizeof(std::uint64_t);
        const std::size_t per_op_bytes = 288ULL;
        const std::size_t per_ce_bytes = 128ULL;
        const std::size_t est_h2_bytes =
            matrix_bytes + num_ops_sz * per_op_bytes + total_ces * per_ce_bytes;

        std::size_t allowed_h2_bytes = max_h2_bytes;
        if (guard.memory_limit_mb() > 0) {
            const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
            allowed_h2_bytes =
                std::min<std::size_t>(allowed_h2_bytes, limit_bytes / static_cast<std::size_t>(4));
            const std::size_t headroom =
                (guard.memory_limit_mb() > 256) ? (64ULL * 1024ULL * 1024ULL) : (limit_bytes / 10ULL);
            const std::size_t soft_limit =
                (limit_bytes > headroom) ? (limit_bytes - headroom) : limit_bytes;
            const std::size_t cur_mem =
                std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
            if (cur_mem + est_h2_bytes + (32ULL * 1024ULL * 1024ULL) >= soft_limit) {
                return res;
            }
        }
        if (est_h2_bytes > allowed_h2_bytes) {
            return res;
        }
    }

    const auto h2_start = std::chrono::steady_clock::now();
    auto elapsed_h2 = [&]() -> double {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - h2_start).count();
    };
    auto budget_exceeded = [&]() -> bool {
        return elapsed_h2() >= time_budget_sec;
    };

    // Check goals for references beyond num_base_facts (should not happen without axioms).
    std::vector<int> goal_lits;
    goal_lits.reserve(task.goal_pos.size() + task.goal_neg.size());
    for (int f : task.goal_pos) {
        if (f < 0 || f >= N) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }
        goal_lits.push_back(f);
    }
    for (int f : task.goal_neg) {
        if (f >= 0 && f < N) {
            goal_lits.push_back(N + f);
        }
    }
    if (!normalize_lits_check_consistent(goal_lits, N)) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }

    std::vector<int> init_lits(static_cast<std::size_t>(N));
    std::vector<std::uint64_t> init_mask(static_cast<std::size_t>(W), 0ULL);
    for (int f = 0; f < N; ++f) {
        const int lit = task.initial_state.test(f) ? f : (N + f);
        init_lits[static_cast<std::size_t>(f)] = lit;
        init_mask[static_cast<std::size_t>(lit >> 6)] |= (1ULL << (lit & 63));
    }

    // Compile operators into 2N literal representation.
    const int num_ops = static_cast<int>(task.operators.size());
    std::vector<CompiledOp> cops(static_cast<std::size_t>(num_ops));
    std::vector<int> op_ce_offset(static_cast<std::size_t>(num_ops) + 1, 0);
    std::vector<std::vector<int>> fwd_lit_to_ops(static_cast<std::size_t>(L));
    std::vector<int> fwd_empty_pre_ops;

    std::vector<int> tmp_adds;
    std::vector<int> tmp_dels;
    std::vector<int> tmp_dels_only;

    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        if ((op_idx & 255) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];
        CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];

        for (int f : op.pos_pre) {
            if (f < 0 || f >= N) {
                cop.inconsistent = true;
                break;
            }
            cop.pre.push_back(f);
        }
        if (cop.inconsistent) continue;
        for (int f : op.neg_pre) {
            if (f >= 0 && f < N) {
                cop.pre.push_back(N + f);
            }
        }
        if (!normalize_lits_check_consistent(cop.pre, N)) {
            cop.inconsistent = true;
            continue;
        }

        // Unconditional effects (add-after-delete wins).
        cop.uncond_adds.clear();
        for (int f : op.add_effects) {
            if (f >= 0 && f < N) cop.uncond_adds.push_back(f);
        }
        std::sort(cop.uncond_adds.begin(), cop.uncond_adds.end());
        cop.uncond_adds.erase(std::unique(cop.uncond_adds.begin(), cop.uncond_adds.end()),
                              cop.uncond_adds.end());

        tmp_dels.clear();
        for (int f : op.del_effects) {
            if (f >= 0 && f < N) tmp_dels.push_back(f);
        }
        std::sort(tmp_dels.begin(), tmp_dels.end());
        tmp_dels.erase(std::unique(tmp_dels.begin(), tmp_dels.end()), tmp_dels.end());

        tmp_dels_only.clear();
        for (int f : tmp_dels) {
            if (!std::binary_search(cop.uncond_adds.begin(), cop.uncond_adds.end(), f)) {
                tmp_dels_only.push_back(f);
            }
        }

        cop.uncond_effs.reserve(cop.uncond_adds.size() + tmp_dels_only.size());
        cop.uncond_dels.reserve(cop.uncond_adds.size() + tmp_dels_only.size());
        for (int f : cop.uncond_adds) {
            cop.uncond_effs.push_back(f);
            cop.uncond_dels.push_back(N + f);
        }
        for (int f : tmp_dels_only) {
            cop.uncond_effs.push_back(N + f);
            cop.uncond_dels.push_back(f);
        }
        std::sort(cop.uncond_effs.begin(), cop.uncond_effs.end());
        std::sort(cop.uncond_dels.begin(), cop.uncond_dels.end());

        if (has_ce && !op.cond_effects.empty()) {
            cop.ces.resize(op.cond_effects.size());
            for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                const CondEffect& ce = op.cond_effects[ci];
                CompiledCE& cce = cop.ces[ci];
                cce.cond = cop.pre;
                for (int f : ce.pos_cond) {
                    if (f < 0 || f >= N) {
                        cce.inconsistent = true;
                        break;
                    }
                    cce.cond.push_back(f);
                }
                if (cce.inconsistent) continue;
                for (int f : ce.neg_cond) {
                    if (f >= 0 && f < N) {
                        cce.cond.push_back(N + f);
                    }
                }
                if (!normalize_lits_check_consistent(cce.cond, N)) {
                    cce.inconsistent = true;
                    continue;
                }

                cce.adds = cop.uncond_adds;
                for (int f : ce.adds) {
                    if (f >= 0 && f < N) cce.adds.push_back(f);
                }
                std::sort(cce.adds.begin(), cce.adds.end());
                cce.adds.erase(std::unique(cce.adds.begin(), cce.adds.end()), cce.adds.end());

                tmp_adds = tmp_dels;
                for (int f : ce.dels) {
                    if (f >= 0 && f < N) tmp_adds.push_back(f);
                }
                std::sort(tmp_adds.begin(), tmp_adds.end());
                tmp_adds.erase(std::unique(tmp_adds.begin(), tmp_adds.end()), tmp_adds.end());

                tmp_dels_only.clear();
                for (int f : tmp_adds) {
                    if (!std::binary_search(cce.adds.begin(), cce.adds.end(), f)) {
                        tmp_dels_only.push_back(f);
                    }
                }

                cce.effs.reserve(cce.adds.size() + tmp_dels_only.size());
                cce.dels_lit.reserve(cce.adds.size() + tmp_dels_only.size());
                for (int f : cce.adds) {
                    cce.effs.push_back(f);
                    cce.dels_lit.push_back(N + f);
                }
                for (int f : tmp_dels_only) {
                    cce.effs.push_back(N + f);
                    cce.dels_lit.push_back(f);
                }
                std::sort(cce.effs.begin(), cce.effs.end());
                std::sort(cce.dels_lit.begin(), cce.dels_lit.end());

                if (use_v28_h2) {
                    cce.cond_only.clear();
                    for (int l : cce.cond) {
                        if (!std::binary_search(cop.pre.begin(), cop.pre.end(), l)) {
                            cce.cond_only.push_back(l);
                        }
                    }
                }
            }
            if (use_v28_h2) {
                std::vector<int> any_adds = cop.uncond_adds;
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    if (cop.ces[ci].inconsistent) continue;
                    for (int f : op.cond_effects[ci].adds) {
                        if (f >= 0 && f < N) any_adds.push_back(f);
                    }
                }
                std::sort(any_adds.begin(), any_adds.end());
                any_adds.erase(std::unique(any_adds.begin(), any_adds.end()), any_adds.end());
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    CompiledCE& cce = cop.ces[ci];
                    if (cce.inconsistent) continue;
                    const CondEffect& ce = op.cond_effects[ci];
                    cce.forced_dels.clear();
                    for (int f : ce.adds) {
                        if (f >= 0 && f < N) cce.forced_dels.push_back(N + f);
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < N &&
                            !std::binary_search(any_adds.begin(), any_adds.end(), f)) {
                            cce.forced_dels.push_back(f);
                        }
                    }
                    std::sort(cce.forced_dels.begin(), cce.forced_dels.end());
                    cce.forced_dels.erase(std::unique(cce.forced_dels.begin(), cce.forced_dels.end()),
                                          cce.forced_dels.end());
                }
            }
        }

        // Index op for dirty-literal triggering in forward h2.
        if (cop.pre.empty()) {
            fwd_empty_pre_ops.push_back(op_idx);
        }
        std::vector<int> watch_lits = cop.pre;
        bool has_empty_ce = false;
        const bool op_forced_ce_cap = use_v28_h2 && !cop.ces.empty() && cop.ces.size() <= 256ULL;
        for (const CompiledCE& cce : cop.ces) {
            if (cce.inconsistent) continue;
            if (cce.cond.empty()) {
                has_empty_ce = true;
            } else {
                watch_lits.insert(watch_lits.end(), cce.cond.begin(), cce.cond.end());
            }
            if (op_forced_ce_cap && !cce.forced_dels.empty()) {
                for (int r : cce.cond_only) {
                    watch_lits.push_back(comp_lit(r, N));
                }
            }
        }
        if (has_empty_ce && !cop.pre.empty()) {
            fwd_empty_pre_ops.push_back(op_idx);
        }
        std::sort(watch_lits.begin(), watch_lits.end());
        watch_lits.erase(std::unique(watch_lits.begin(), watch_lits.end()), watch_lits.end());
        for (int l : watch_lits) {
            fwd_lit_to_ops[static_cast<std::size_t>(l)].push_back(op_idx);
        }
        op_ce_offset[static_cast<std::size_t>(op_idx + 1)] =
            op_ce_offset[static_cast<std::size_t>(op_idx)] + static_cast<int>(cop.ces.size());
    }
    const int total_compiled_ces = op_ce_offset[static_cast<std::size_t>(num_ops)];

    // Forward h2 helper with 2-level sparse word-delta propagation (optionally constrained by `constraint`).
    auto run_forward_h2 = [&](BitMatrix& fwd,
                              std::vector<std::uint64_t>& fwd_diag,
                              const BitMatrix* constraint,
                              const std::vector<std::uint64_t>* constraint_diag) -> bool {
        fwd = BitMatrix(L, W);
        fwd_diag.assign(static_cast<std::size_t>(W), 0ULL);

        DirtyTracker dt;
        dt.init(L, W);
        const int WW = dt.WW;

        std::vector<std::uint64_t> row_mask = init_mask;
        if (constraint_diag) {
            for (int w = 0; w < W; ++w) {
                row_mask[static_cast<std::size_t>(w)] &= (*constraint_diag)[static_cast<std::size_t>(w)];
            }
        }

        for (int l : init_lits) {
            if (constraint_diag &&
                ((((*constraint_diag)[static_cast<std::size_t>(l >> 6)] >> (l & 63)) & 1ULL) == 0ULL)) {
                continue;
            }
            std::uint64_t* fr = fwd.row(l);
            if (constraint_diag) {
                const std::uint64_t* cr = constraint->row(l);
                for (int w = 0; w < W; ++w) {
                    const std::uint64_t v = row_mask[static_cast<std::size_t>(w)] & cr[w];
                    fr[w] = v;
                    if (v != 0ULL) dt.mark_cur_word(l, w);
                }
            } else {
                for (int w = 0; w < W; ++w) {
                    const std::uint64_t v = row_mask[static_cast<std::size_t>(w)];
                    fr[w] = v;
                    if (v != 0ULL) dt.mark_cur_word(l, w);
                }
            }
            const int lw = l >> 6;
            fwd_diag[static_cast<std::size_t>(lw)] |= (1ULL << (l & 63));
            dt.cur_diag_dirty = true;
            dt.cur_diag_dw[static_cast<std::size_t>(lw >> 6)] |= (1ULL << (lw & 63));
        }

        std::vector<std::uint8_t> op_queued(static_cast<std::size_t>(num_ops), 0);
        std::vector<std::uint8_t> op_uncond_active(static_cast<std::size_t>(num_ops), 0);
        std::vector<std::uint8_t> ce_active(static_cast<std::size_t>(total_compiled_ces), 0);
        std::vector<int> dirty_ops;
        dirty_ops.reserve(static_cast<std::size_t>(num_ops));
        std::vector<std::uint64_t> valid_m(static_cast<std::size_t>(W), 0ULL);
        std::vector<std::uint64_t> op_wm(static_cast<std::size_t>(WW), 0ULL);
        std::vector<int> active_ces;
        std::vector<std::pair<int, int>> forced_falsifiers;

        auto propagate_effects = [&](const std::vector<int>& cond,
                                     const std::vector<int>& effs,
                                     const std::vector<int>& dels_lit,
                                     bool first_fire,
                                     const CompiledOp* forced_op,
                                     int skip_ci) {
            const bool do_forced_ce =
                use_v28_h2 && forced_op != nullptr && !forced_op->ces.empty() &&
                forced_op->ces.size() <= 256ULL;

            auto gather_falsifiers = [&](const CompiledCE& c2) {
                forced_falsifiers.clear();
                for (int r : c2.cond_only) {
                    if (std::binary_search(cond.begin(), cond.end(), r)) continue;
                    const int cr = comp_lit(r, N);
                    if (!fwd.test(cr, cr)) continue;
                    bool compat = true;
                    const std::uint64_t* rcr = fwd.row(cr);
                    for (int p : cond) {
                        if (((rcr[static_cast<std::size_t>(p >> 6)] >> (p & 63)) & 1ULL) == 0ULL) {
                            compat = false;
                            break;
                        }
                    }
                    if (compat) {
                        forced_falsifiers.emplace_back(r, cr);
                    }
                }
            };

            if (first_fire) {
                for (std::size_t ei = 0; ei < effs.size(); ++ei) {
                    const int e1 = effs[ei];
                    for (std::size_t ej = ei; ej < effs.size(); ++ej) {
                        const int e2 = effs[ej];
                        if (constraint && !constraint->test(e1, e2)) continue;
                        mark_pair_reachable(fwd, e1, e2, fwd_diag, dt);
                    }
                }
                if (effs.empty()) return;
                if (cond.empty()) {
                    std::memcpy(valid_m.data(), fwd_diag.data(),
                                static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                } else {
                    std::memcpy(valid_m.data(), fwd.row(cond[0]),
                                static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                    for (std::size_t pi = 1; pi < cond.size(); ++pi) {
                        const std::uint64_t* rp = fwd.row(cond[pi]);
                        for (int w = 0; w < W; ++w) {
                            valid_m[static_cast<std::size_t>(w)] &= rp[w];
                        }
                    }
                }
                for (int dl : dels_lit) {
                    valid_m[static_cast<std::size_t>(dl >> 6)] &= ~(1ULL << (dl & 63));
                }
                if (do_forced_ce) {
                    for (std::size_t c2i = 0; c2i < forced_op->ces.size(); ++c2i) {
                        if (static_cast<int>(c2i) == skip_ci) continue;
                        const CompiledCE& c2 = forced_op->ces[c2i];
                        if (c2.inconsistent || c2.forced_dels.empty()) continue;
                        bool any_set = false;
                        for (int q : c2.forced_dels) {
                            if (((valid_m[static_cast<std::size_t>(q >> 6)] >> (q & 63)) & 1ULL) != 0ULL) {
                                any_set = true;
                                break;
                            }
                        }
                        if (!any_set) continue;
                        gather_falsifiers(c2);
                        for (int q : c2.forced_dels) {
                            std::uint64_t& word_ref = valid_m[static_cast<std::size_t>(q >> 6)];
                            const std::uint64_t bit = 1ULL << (q & 63);
                            if ((word_ref & bit) == 0ULL) continue;
                            bool falsifiable = false;
                            for (const auto& [r, cr] : forced_falsifiers) {
                                if (q != r && fwd.test(cr, q)) {
                                    falsifiable = true;
                                    break;
                                }
                            }
                            if (!falsifiable) {
                                word_ref &= ~bit;
                            }
                        }
                    }
                }
                for (int e : effs) {
                    const std::uint64_t* cr = constraint ? constraint->row(e) : nullptr;
                    for (int w = 0; w < W; ++w) {
                        const std::uint64_t val =
                            cr ? (valid_m[static_cast<std::size_t>(w)] & cr[w])
                               : valid_m[static_cast<std::size_t>(w)];
                        if (val != 0ULL) {
                            or_word_and_symmetrize(fwd, e, w, val, fwd_diag, dt);
                        }
                    }
                }
                return;
            }

            if (effs.empty()) return;
            std::fill(op_wm.begin(), op_wm.end(), 0ULL);
            if (cond.empty()) {
                if (dt.cur_diag_dirty) {
                    for (int ww = 0; ww < WW; ++ww) {
                        op_wm[static_cast<std::size_t>(ww)] = dt.cur_diag_dw[static_cast<std::size_t>(ww)];
                    }
                }
            } else {
                for (int p : cond) {
                    if (!dt.cur_d[static_cast<std::size_t>(p)]) continue;
                    const std::uint64_t* pdw =
                        dt.cur_dw.data() + static_cast<std::size_t>(p) * static_cast<std::size_t>(WW);
                    for (int ww = 0; ww < WW; ++ww) {
                        op_wm[static_cast<std::size_t>(ww)] |= pdw[ww];
                    }
                }
            }
            if (do_forced_ce) {
                for (std::size_t c2i = 0; c2i < forced_op->ces.size(); ++c2i) {
                    if (static_cast<int>(c2i) == skip_ci) continue;
                    const CompiledCE& c2 = forced_op->ces[c2i];
                    if (c2.inconsistent || c2.forced_dels.empty()) continue;
                    bool any_cr_dirty = false;
                    for (int r : c2.cond_only) {
                        if (dt.cur_d[static_cast<std::size_t>(comp_lit(r, N))]) {
                            any_cr_dirty = true;
                            break;
                        }
                    }
                    if (any_cr_dirty) {
                        for (int q : c2.forced_dels) {
                            const int qw = q >> 6;
                            op_wm[static_cast<std::size_t>(qw >> 6)] |= (1ULL << (qw & 63));
                        }
                    }
                }
            }

            for (int ww = 0; ww < WW; ++ww) {
                std::uint64_t wm = op_wm[static_cast<std::size_t>(ww)];
                while (wm != 0ULL) {
                    const int w = (ww << 6) + std::countr_zero(wm);
                    wm &= (wm - 1ULL);
                    std::uint64_t val =
                        cond.empty() ? fwd_diag[static_cast<std::size_t>(w)] : fwd.row(cond[0])[w];
                    for (std::size_t pi = 1; pi < cond.size() && val != 0ULL; ++pi) {
                        val &= fwd.row(cond[pi])[w];
                    }
                    if (val == 0ULL) continue;
                    for (int dl : dels_lit) {
                        if ((dl >> 6) == w) val &= ~(1ULL << (dl & 63));
                    }
                    if (val == 0ULL) continue;
                    if (do_forced_ce) {
                        for (std::size_t c2i = 0; c2i < forced_op->ces.size() && val != 0ULL; ++c2i) {
                            if (static_cast<int>(c2i) == skip_ci) continue;
                            const CompiledCE& c2 = forced_op->ces[c2i];
                            if (c2.inconsistent || c2.forced_dels.empty()) continue;
                            bool any_in_w = false;
                            for (int q : c2.forced_dels) {
                                if ((q >> 6) == w && ((val >> (q & 63)) & 1ULL) != 0ULL) {
                                    any_in_w = true;
                                    break;
                                }
                            }
                            if (!any_in_w) continue;
                            gather_falsifiers(c2);
                            for (int q : c2.forced_dels) {
                                if ((q >> 6) != w) continue;
                                const std::uint64_t bit = 1ULL << (q & 63);
                                if ((val & bit) == 0ULL) continue;
                                bool falsifiable = false;
                                for (const auto& [r, cr] : forced_falsifiers) {
                                    if (q != r && fwd.test(cr, q)) {
                                        falsifiable = true;
                                        break;
                                    }
                                }
                                if (!falsifiable) {
                                    val &= ~bit;
                                }
                            }
                        }
                    }
                    if (val == 0ULL) continue;
                    for (int e : effs) {
                        const std::uint64_t ve = constraint ? (val & constraint->row(e)[w]) : val;
                        if (ve != 0ULL) {
                            or_word_and_symmetrize(fwd, e, w, ve, fwd_diag, dt);
                        }
                    }
                }
            }
        };

        int round_num = 0;
        while (true) {
            ++round_num;
            dirty_ops.clear();
            if (dt.cur_diag_dirty) {
                for (int op_idx : fwd_empty_pre_ops) {
                    if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                        op_queued[static_cast<std::size_t>(op_idx)] = 1;
                        dirty_ops.push_back(op_idx);
                    }
                }
            }
            for (int l : dt.cur_lits) {
                for (int op_idx : fwd_lit_to_ops[static_cast<std::size_t>(l)]) {
                    if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                        op_queued[static_cast<std::size_t>(op_idx)] = 1;
                        dirty_ops.push_back(op_idx);
                    }
                }
            }
            if (dirty_ops.empty()) break;

            for (int op_idx : dirty_ops) {
                op_queued[static_cast<std::size_t>(op_idx)] = 0;
            }

            for (std::size_t di = 0; di < dirty_ops.size(); ++di) {
                if ((di & 63U) == 0U) {
                    guard.check_periodic();
                    const double el = elapsed_h2();
                    if (el >= time_budget_sec) return false;
                    if (constraint == nullptr && round_num == 1 &&
                        ((use_v24_ce_bailout && has_ce && el > 0.25 * time_budget_sec) ||
                         (use_v22_hygiene && static_cast<std::size_t>(num_ops) > 60000ULL &&
                          el > 0.50 * time_budget_sec))) {
                        return false;
                    }
                }
                const int op_idx = dirty_ops[di];
                const CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];
                if (cop.inconsistent) continue;

                const bool first_uncond = !op_uncond_active[static_cast<std::size_t>(op_idx)];
                if (!first_uncond || fwd.is_clique(cop.pre)) {
                    if (first_uncond) op_uncond_active[static_cast<std::size_t>(op_idx)] = 1;
                    propagate_effects(cop.pre, cop.uncond_effs, cop.uncond_dels, first_uncond,
                                      &cop, -1);
                }

                // Conditional effects (forward h2 only).
                if (!cop.ces.empty()) {
                    const int ce_base = op_ce_offset[static_cast<std::size_t>(op_idx)];
                    active_ces.clear();
                    for (std::size_t ci = 0; ci < cop.ces.size(); ++ci) {
                        const CompiledCE& cce = cop.ces[ci];
                        if (cce.inconsistent) continue;
                        const std::size_t gci = static_cast<std::size_t>(ce_base) + ci;
                        const bool first_ce = !ce_active[gci];
                        if (!first_ce || fwd.is_clique(cce.cond)) {
                            if (first_ce) ce_active[gci] = 1;
                            active_ces.push_back(static_cast<int>(ci));
                            propagate_effects(cce.cond, cce.effs, cce.dels_lit, first_ce,
                                              &cop, static_cast<int>(ci));
                        }
                    }

                    // Cross-CE pairs (ce1, ce2)
                    std::size_t pair_ticks = 0;
                    for (std::size_t ai = 0; ai < active_ces.size(); ++ai) {
                        const CompiledCE& c1 = cop.ces[static_cast<std::size_t>(active_ces[ai])];
                        for (std::size_t aj = ai + 1; aj < active_ces.size(); ++aj) {
                            if ((++pair_ticks & 255U) == 0U) {
                                guard.check_periodic();
                                const double el = elapsed_h2();
                                if (el >= time_budget_sec) return false;
                                if (use_v24_ce_bailout && constraint == nullptr && round_num == 1 &&
                                    el > 0.25 * time_budget_sec) {
                                    return false;
                                }
                            }
                            const CompiledCE& c2 = cop.ces[static_cast<std::size_t>(active_ces[aj])];

                            // Quick check if any cross-effect pair is not already reachable.
                            bool any_missing = false;
                            for (int e1 : c1.effs) {
                                for (int e2 : c2.effs) {
                                    if (e1 == comp_lit(e2, N)) continue;
                                    if (e1 >= N && std::binary_search(c2.adds.begin(), c2.adds.end(), e1 - N)) {
                                        continue;
                                    }
                                    if (e2 >= N && std::binary_search(c1.adds.begin(), c1.adds.end(), e2 - N)) {
                                        continue;
                                    }
                                    if (constraint && !constraint->test(e1, e2)) continue;
                                    if (!fwd.test(e1, e2)) {
                                        any_missing = true;
                                        break;
                                    }
                                }
                                if (any_missing) break;
                            }
                            if (!any_missing) continue;

                            // Check combined condition consistency & pairwise reachability.
                            bool cond_ok = true;
                            for (int p1 : c1.cond) {
                                const int cp1 = comp_lit(p1, N);
                                if (std::binary_search(c2.cond.begin(), c2.cond.end(), cp1)) {
                                    cond_ok = false;
                                    break;
                                }
                            }
                            if (!cond_ok) continue;
                            if (!fwd.is_bipartite_complete(c1.cond, c2.cond)) continue;

                            for (int e1 : c1.effs) {
                                for (int e2 : c2.effs) {
                                    if (e1 == comp_lit(e2, N)) continue;
                                    if (e1 >= N && std::binary_search(c2.adds.begin(), c2.adds.end(), e1 - N)) {
                                        continue;
                                    }
                                    if (e2 >= N && std::binary_search(c1.adds.begin(), c1.adds.end(), e2 - N)) {
                                        continue;
                                    }
                                    if (constraint && !constraint->test(e1, e2)) continue;
                                    mark_pair_reachable(fwd, e1, e2, fwd_diag, dt);
                                }
                            }
                        }
                    }
                }
            }

            dt.advance_round();

            if (constraint == nullptr && round_num == 1 &&
                (!dt.cur_lits.empty() || dt.cur_diag_dirty) &&
                ((use_v24_ce_bailout && has_ce && elapsed_h2() > 0.25 * time_budget_sec) ||
                 (use_v22_hygiene && static_cast<std::size_t>(num_ops) > 60000ULL &&
                  elapsed_h2() > 0.50 * time_budget_sec))) {
                return false;
            }
        }
        return true;
    };

    BitMatrix fwd_reach;
    std::vector<std::uint64_t> fwd_diag;
    if (!run_forward_h2(fwd_reach, fwd_diag, nullptr, nullptr)) {
        return res; // budget exceeded: leave task untouched, computed = false
    }

    if (!fwd_reach.is_clique(goal_lits)) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }

    // Backward h2 (both STRIPS and CE-safe over-approximating regression when allow_ce_backward).
    // Keep unconstrained fwd_reach intact so mutex groups (and CE fact/CE compaction) are strictly
    // derived from forward h^2, while bwd_tightened prunes dead ops and exports dead-end units/pairs.
    BitMatrix bwd_tightened;
    if (do_bwd) {
        std::vector<std::vector<int>> bwd_lit_to_ops(static_cast<std::size_t>(L));
        std::vector<int> bwd_empty_post_ops;
        std::vector<std::uint8_t> op_fwd_ok(static_cast<std::size_t>(num_ops), 0);
        std::vector<int> active_ce_idx;

        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if ((op_idx & 255) == 0) {
                guard.check_periodic();
                if (budget_exceeded()) return res;
            }
            CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];
            if (cop.inconsistent || !fwd_reach.is_clique(cop.pre)) continue;

            active_ce_idx.clear();
            for (std::size_t ci = 0; ci < cop.ces.size(); ++ci) {
                const CompiledCE& cce = cop.ces[ci];
                if (!cce.inconsistent && fwd_reach.is_clique(cce.cond)) {
                    active_ce_idx.push_back(static_cast<int>(ci));
                }
            }

            // Exact asymmetric touched set: a literal m can be falsified by o iff comp(m) is set
            // by an unconditional effect or an active conditional effect. Any literal NOT in
            // can_falsify(o) persists from s to s' unconditionally (100% sound for both STRIPS & CEs!).
            cop.touched.clear();
            for (int l : cop.uncond_effs) {
                cop.touched.push_back(comp_lit(l, N));
            }
            for (int ci : active_ce_idx) {
                for (int l : cop.ces[static_cast<std::size_t>(ci)].effs) {
                    cop.touched.push_back(comp_lit(l, N));
                }
            }
            std::sort(cop.touched.begin(), cop.touched.end());
            cop.touched.erase(std::unique(cop.touched.begin(), cop.touched.end()), cop.touched.end());

            // safe_post_req(o):
            //   - unconditional positive add e < N ALWAYS survives (add-after-delete wins)
            //   - unconditional negative eff e >= N survives iff NO active CE adds (e - N)
            //   - precondition p in pre(o) \ all_touched(o) persists untouched
            cop.post_req.clear();
            for (int e : cop.uncond_effs) {
                if (e < N) {
                    cop.post_req.push_back(e);
                } else {
                    const int f = e - N;
                    bool overridden_by_ce = false;
                    for (int ci : active_ce_idx) {
                        const auto& cadds = cop.ces[static_cast<std::size_t>(ci)].adds;
                        if (std::binary_search(cadds.begin(), cadds.end(), f)) {
                            overridden_by_ce = true;
                            break;
                        }
                    }
                    if (!overridden_by_ce) {
                        cop.post_req.push_back(e);
                    }
                }
            }
            for (int p : cop.pre) {
                if (!std::binary_search(cop.touched.begin(), cop.touched.end(), p)) {
                    cop.post_req.push_back(p);
                }
            }
            std::sort(cop.post_req.begin(), cop.post_req.end());
            cop.post_req.erase(std::unique(cop.post_req.begin(), cop.post_req.end()),
                               cop.post_req.end());

            if (!cop.touched.empty()) {
                op_fwd_ok[static_cast<std::size_t>(op_idx)] = 1;
                if (cop.post_req.empty()) {
                    bwd_empty_post_ops.push_back(op_idx);
                } else {
                    for (int q : cop.post_req) {
                        bwd_lit_to_ops[static_cast<std::size_t>(q)].push_back(op_idx);
                    }
                }
            }
        }

        auto run_backward_h2 = [&](const BitMatrix& fwd,
                                   const std::vector<std::uint64_t>& fwd_d,
                                   BitMatrix& bwd,
                                   std::vector<std::uint64_t>& bwd_diag) -> bool {
            bwd = BitMatrix(L, W);
            bwd_diag.assign(static_cast<std::size_t>(W), 0ULL);

            DirtyTracker dt;
            dt.init(L, W);
            const int WW = dt.WW;

            std::vector<std::uint64_t> goal_compat = fwd_d;
            for (int g : goal_lits) {
                const std::uint64_t* fg = fwd.row(g);
                for (int w = 0; w < W; ++w) {
                    goal_compat[static_cast<std::size_t>(w)] &= fg[w];
                }
            }

            bool bwd_has_any_diag = false;

            for (int w = 0; w < W; ++w) {
                std::uint64_t bits = goal_compat[static_cast<std::size_t>(w)];
                const int base = w << 6;
                while (bits != 0ULL) {
                    const int b = std::countr_zero(bits);
                    bits &= (bits - 1ULL);
                    const int l = base + b;
                    const std::uint64_t* fl = fwd.row(l);
                    std::uint64_t* bl = bwd.row(l);
                    for (int k = 0; k < W; ++k) {
                        const std::uint64_t v = fl[k] & goal_compat[static_cast<std::size_t>(k)];
                        bl[k] = v;
                        if (v != 0ULL) dt.mark_cur_word(l, k);
                    }
                    bwd_diag[static_cast<std::size_t>(w)] |= (1ULL << b);
                    dt.cur_diag_dirty = true;
                    dt.cur_diag_dw[static_cast<std::size_t>(w >> 6)] |= (1ULL << (w & 63));
                    bwd_has_any_diag = true;
                }
            }

            std::vector<std::uint8_t> op_queued(static_cast<std::size_t>(num_ops), 0);
            std::vector<std::uint8_t> op_active(static_cast<std::size_t>(num_ops), 0);
            std::vector<int> op_vt_beg(static_cast<std::size_t>(num_ops), -1);
            std::vector<int> op_vt_end(static_cast<std::size_t>(num_ops), 0);
            std::vector<int> vt_pool;
            vt_pool.reserve(static_cast<std::size_t>(num_ops) * 4ULL);
            std::vector<int> dirty_ops;
            dirty_ops.reserve(static_cast<std::size_t>(num_ops));
            std::vector<std::uint64_t> target_mask(static_cast<std::size_t>(W), 0ULL);
            std::vector<std::uint64_t> op_wm(static_cast<std::size_t>(WW), 0ULL);
            std::vector<std::uint64_t> scratch_not_touched(static_cast<std::size_t>(W), ~0ULL);

            const double bwd_start_el = elapsed_h2();
            int bwd_round_num = 0;
            while (true) {
                ++bwd_round_num;
                dirty_ops.clear();
                if (dt.cur_diag_dirty) {
                    for (int op_idx : bwd_empty_post_ops) {
                        if (!op_fwd_ok[static_cast<std::size_t>(op_idx)]) continue;
                        if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                            op_queued[static_cast<std::size_t>(op_idx)] = 1;
                            dirty_ops.push_back(op_idx);
                        }
                    }
                }
                for (int l : dt.cur_lits) {
                    for (int op_idx : bwd_lit_to_ops[static_cast<std::size_t>(l)]) {
                        if (!op_fwd_ok[static_cast<std::size_t>(op_idx)]) continue;
                        if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                            op_queued[static_cast<std::size_t>(op_idx)] = 1;
                            dirty_ops.push_back(op_idx);
                        }
                    }
                }
                if (dirty_ops.empty()) break;

                for (int op_idx : dirty_ops) {
                    op_queued[static_cast<std::size_t>(op_idx)] = 0;
                }

                for (std::size_t di = 0; di < dirty_ops.size(); ++di) {
                    if ((di & 63U) == 0U) {
                        guard.check_periodic();
                        const double el = elapsed_h2();
                        if (el >= time_budget_sec) return false;
                        if (use_v24_ce_bailout && has_ce && bwd_round_num == 1 &&
                            (el - bwd_start_el) > 0.25 * time_budget_sec) {
                            return false;
                        }
                    }
                    const int op_idx = dirty_ops[di];
                    const CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];
                    const bool first_fire = !op_active[static_cast<std::size_t>(op_idx)];

                    if (first_fire) {
                        if (!fwd.is_clique(cop.pre)) continue;
                        if (cop.post_req.empty()) {
                            if (!bwd_has_any_diag) continue;
                        } else {
                            if (!bwd.is_clique(cop.post_req)) continue;
                        }

                        // Precompute valid_touched once for this operator under immutable `fwd`.
                        const int vtb = static_cast<int>(vt_pool.size());
                        for (int tl : cop.touched) {
                            if (((fwd_d[static_cast<std::size_t>(tl >> 6)] >> (tl & 63)) & 1ULL) == 0ULL) {
                                continue;
                            }
                            bool ok = true;
                            const std::uint64_t* frl = fwd.row(tl);
                            for (int p : cop.pre) {
                                if (((frl[static_cast<std::size_t>(p >> 6)] >> (p & 63)) & 1ULL) == 0ULL) {
                                    ok = false;
                                    break;
                                }
                            }
                            if (ok) vt_pool.push_back(tl);
                        }
                        const int vte = static_cast<int>(vt_pool.size());
                        op_vt_beg[static_cast<std::size_t>(op_idx)] = vtb;
                        op_vt_end[static_cast<std::size_t>(op_idx)] = vte;
                        op_active[static_cast<std::size_t>(op_idx)] = 1;
                        if (vtb >= vte) continue;

                        // Mark valid_touched x valid_touched pairs reachable in bwd (subject to fwd).
                        for (int ti = vtb; ti < vte; ++ti) {
                            const int t1 = vt_pool[static_cast<std::size_t>(ti)];
                            const std::uint64_t* ft1 = fwd.row(t1);
                            for (int tj = ti; tj < vte; ++tj) {
                                const int t2 = vt_pool[static_cast<std::size_t>(tj)];
                                if (((ft1[static_cast<std::size_t>(t2 >> 6)] >> (t2 & 63)) & 1ULL) != 0ULL) {
                                    mark_pair_reachable(bwd, t1, t2, bwd_diag, dt);
                                }
                            }
                        }

                        // Full-word persistence scan on first activation.
                        if (cop.post_req.empty()) {
                            std::memcpy(target_mask.data(), bwd_diag.data(),
                                        static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                        } else {
                            std::memcpy(target_mask.data(), bwd.row(cop.post_req[0]),
                                        static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                            for (std::size_t qi = 1; qi < cop.post_req.size(); ++qi) {
                                const std::uint64_t* brq = bwd.row(cop.post_req[qi]);
                                for (int w = 0; w < W; ++w) {
                                    target_mask[static_cast<std::size_t>(w)] &= brq[w];
                                }
                            }
                        }
                        for (int p : cop.pre) {
                            const std::uint64_t* frp = fwd.row(p);
                            for (int w = 0; w < W; ++w) {
                                target_mask[static_cast<std::size_t>(w)] &= frp[w];
                            }
                        }
                        for (int t : cop.touched) {
                            target_mask[static_cast<std::size_t>(t >> 6)] &= ~(1ULL << (t & 63));
                        }
                        for (int ti = vtb; ti < vte; ++ti) {
                            const int tl = vt_pool[static_cast<std::size_t>(ti)];
                            const std::uint64_t* frl = fwd.row(tl);
                            for (int w = 0; w < W; ++w) {
                                const std::uint64_t val = target_mask[static_cast<std::size_t>(w)] & frl[w];
                                if (val != 0ULL) {
                                    or_word_and_symmetrize(bwd, tl, w, val, bwd_diag, dt);
                                }
                            }
                        }
                        continue;
                    }

                    // Incremental sparse word-delta scan on subsequent activations.
                    const int vtb = op_vt_beg[static_cast<std::size_t>(op_idx)];
                    const int vte = op_vt_end[static_cast<std::size_t>(op_idx)];
                    if (vtb >= vte) continue;

                    if (cop.post_req.empty()) {
                        if (!dt.cur_diag_dirty) continue;
                        for (int ww = 0; ww < WW; ++ww) {
                            op_wm[static_cast<std::size_t>(ww)] = dt.cur_diag_dw[static_cast<std::size_t>(ww)];
                        }
                    } else {
                        std::fill(op_wm.begin(), op_wm.end(), 0ULL);
                        for (int q : cop.post_req) {
                            if (!dt.cur_d[static_cast<std::size_t>(q)]) continue;
                            const std::uint64_t* qdw =
                                dt.cur_dw.data() + static_cast<std::size_t>(q) * static_cast<std::size_t>(WW);
                            for (int ww = 0; ww < WW; ++ww) {
                                op_wm[static_cast<std::size_t>(ww)] |= qdw[ww];
                            }
                        }
                    }

                    for (int t : cop.touched) {
                        scratch_not_touched[static_cast<std::size_t>(t >> 6)] &= ~(1ULL << (t & 63));
                    }

                    for (int ww = 0; ww < WW; ++ww) {
                        std::uint64_t wm = op_wm[static_cast<std::size_t>(ww)];
                        while (wm != 0ULL) {
                            const int w = (ww << 6) + std::countr_zero(wm);
                            wm &= (wm - 1ULL);
                            std::uint64_t val =
                                cop.post_req.empty()
                                    ? bwd_diag[static_cast<std::size_t>(w)]
                                    : bwd.row(cop.post_req[0])[w];
                            for (std::size_t qi = 1; qi < cop.post_req.size() && val != 0ULL; ++qi) {
                                val &= bwd.row(cop.post_req[qi])[w];
                            }
                            if (val == 0ULL) continue;
                            val &= scratch_not_touched[static_cast<std::size_t>(w)];
                            if (val == 0ULL) continue;
                            for (int p : cop.pre) {
                                val &= fwd.row(p)[w];
                                if (val == 0ULL) break;
                            }
                            if (val == 0ULL) continue;
                            for (int ti = vtb; ti < vte; ++ti) {
                                const int tl = vt_pool[static_cast<std::size_t>(ti)];
                                const std::uint64_t vl = val & fwd.row(tl)[w];
                                if (vl != 0ULL) {
                                    or_word_and_symmetrize(bwd, tl, w, vl, bwd_diag, dt);
                                }
                            }
                        }
                    }

                    for (int t : cop.touched) {
                        scratch_not_touched[static_cast<std::size_t>(t >> 6)] = ~0ULL;
                    }
                }

                if (dt.nxt_diag_dirty) bwd_has_any_diag = true;
                dt.advance_round();
                if (use_v24_ce_bailout && has_ce && bwd_round_num == 1 &&
                    (!dt.cur_lits.empty() || dt.cur_diag_dirty) &&
                    (elapsed_h2() - bwd_start_el) > 0.25 * time_budget_sec) {
                    return false;
                }
            }
            return true;
        };

        BitMatrix bwd_reach;
        std::vector<std::uint64_t> bwd_diag;
        if (!run_backward_h2(fwd_reach, fwd_diag, bwd_reach, bwd_diag)) {
            return res;
        }
        if (!bwd_reach.is_clique(init_lits)) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }

        bwd_tightened = std::move(bwd_reach);

        // Second forward-backward tightening pass if plenty of time remains (skip on very large N where pass 1 dominates).
        if (elapsed_h2() < (fast_v19 ? std::min(time_budget_sec * 0.45, 0.80) : (time_budget_sec * 0.45))) {
            BitMatrix fwd2;
            std::vector<std::uint64_t> fwd2_diag;
            if (!run_forward_h2(fwd2, fwd2_diag, &bwd_tightened, &bwd_diag)) {
                return res;
            }
            if (!fwd2.is_clique(goal_lits)) {
                res.computed = true;
                res.proved_unsolvable = true;
                return res;
            }
            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if (op_fwd_ok[static_cast<std::size_t>(op_idx)]) {
                    if (!fwd2.is_clique(cops[static_cast<std::size_t>(op_idx)].pre)) {
                        op_fwd_ok[static_cast<std::size_t>(op_idx)] = 0;
                    }
                }
            }
            if (elapsed_h2() < time_budget_sec * 0.6) {
                BitMatrix bwd2;
                std::vector<std::uint64_t> bwd2_diag;
                if (!run_backward_h2(fwd2, fwd2_diag, bwd2, bwd2_diag)) {
                    return res;
                }
                if (!bwd2.is_clique(init_lits)) {
                    res.computed = true;
                    res.proved_unsolvable = true;
                    return res;
                }
                bwd_tightened = std::move(bwd2);
            } else {
                bwd_tightened = std::move(fwd2);
            }
        }
    }
    // CRITICAL SOUNDNESS RULE when has_ce == true:
    // NEVER compact away a forward-reachable fact based on backward-h^2!
    // Compact facts strictly by fwd_reach when has_ce, and by bwd_tightened when !has_ce.
    const BitMatrix& fact_reach = has_ce ? fwd_reach : bwd_tightened;
    const BitMatrix& op_reach = do_bwd ? bwd_tightened : fwd_reach;

    // Determine surviving base facts and operators.
    std::vector<int> old_to_new_fact(static_cast<std::size_t>(N), -1);
    std::vector<int> new_to_old_fact;
    new_to_old_fact.reserve(static_cast<std::size_t>(N));
    for (int f = 0; f < N; ++f) {
        if (fact_reach.test(f, f)) {
            old_to_new_fact[static_cast<std::size_t>(f)] = static_cast<int>(new_to_old_fact.size());
            new_to_old_fact.push_back(f);
        }
    }
    const int new_N = static_cast<int>(new_to_old_fact.size());

    std::vector<std::uint8_t> keep_op(static_cast<std::size_t>(num_ops), 0);
    int new_num_ops = 0;
    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        const CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];
        if (cop.inconsistent) continue;
        if (!op_reach.is_clique(cop.pre)) continue;
        if (do_bwd && !bwd_tightened.is_clique(cop.post_req)) continue;
        keep_op[static_cast<std::size_t>(op_idx)] = 1;
        ++new_num_ops;
    }

    // Extract maximal mutex cliques (size >= 2) of positive base facts using post-compaction IDs.
    // Strictly use unconstrained forward h^2 (fwd_reach) so dead-end-only pairs are never treated as mutex.
    std::vector<std::vector<int>> cliques;
    if (new_N >= 2 && (fast_v19 || elapsed_h2() < time_budget_sec * 0.92)) {
        const int KW = (new_N + 63) / 64;
        BitMatrix mutex_adj(new_N, KW);
        bool any_edge = false;
        bool adj_ok = true;
        const double adj_stop_time =
            (fast_v19 && new_N > 4096)
                ? (elapsed_h2() + 0.50)
                : (time_budget_sec * 0.92);
        for (int i = 0; i < new_N; ++i) {
            if ((i & 63) == 0) {
                guard.check_periodic();
                if (elapsed_h2() >= adj_stop_time) {
                    adj_ok = false;
                    break;
                }
            }
            const int fi = new_to_old_fact[static_cast<std::size_t>(i)];
            const std::uint64_t* ri = fwd_reach.row(fi);
            for (int j = i + 1; j < new_N; ++j) {
                const int fj = new_to_old_fact[static_cast<std::size_t>(j)];
                if (((ri[static_cast<std::size_t>(fj >> 6)] >> (fj & 63)) & 1ULL) == 0ULL) {
                    mutex_adj.set_symmetric(i, j);
                    any_edge = true;
                }
            }
        }

        if (adj_ok && any_edge) {
            constexpr std::size_t kMaxCliques = 8192;
            constexpr std::size_t kMaxBkSteps = 80000;
            const double clique_stop_time = time_budget_sec * 0.85;

            std::size_t bk_steps = 0;
            bool bk_stopped = (fast_v19 && new_N > 4096);
            std::vector<std::uint8_t> covered(static_cast<std::size_t>(new_N), 0);

            struct BitSet {
                std::vector<std::uint64_t> w;
                explicit BitSet(int words) : w(static_cast<std::size_t>(words), 0ULL) {}
                bool empty() const noexcept {
                    for (std::uint64_t x : w) {
                        if (x != 0ULL) return false;
                    }
                    return true;
                }
                int count() const noexcept {
                    int c = 0;
                    for (std::uint64_t x : w) c += std::popcount(x);
                    return c;
                }
                int count_intersect(const std::uint64_t* row) const noexcept {
                    int c = 0;
                    for (std::size_t i = 0; i < w.size(); ++i) {
                        c += std::popcount(w[i] & row[i]);
                    }
                    return c;
                }
                int first() const noexcept {
                    for (std::size_t i = 0; i < w.size(); ++i) {
                        if (w[i] != 0ULL) {
                            return static_cast<int>(i << 6) + std::countr_zero(w[i]);
                        }
                    }
                    return -1;
                }
                void set(int b) noexcept {
                    w[static_cast<std::size_t>(b >> 6)] |= (1ULL << (b & 63));
                }
                void clear(int b) noexcept {
                    w[static_cast<std::size_t>(b >> 6)] &= ~(1ULL << (b & 63));
                }
            };

            std::vector<int> cur_R;
            auto bron_kerbosch = [&](auto& self, BitSet P, BitSet X) -> void {
                if (bk_stopped) return;
                if ((++bk_steps & 255U) == 0U) {
                    guard.check_periodic();
                    if (elapsed_h2() >= clique_stop_time || bk_steps >= kMaxBkSteps ||
                        cliques.size() >= kMaxCliques) {
                        bk_stopped = true;
                        return;
                    }
                }
                if (P.empty() && X.empty()) {
                    if (cur_R.size() >= 2) {
                        std::vector<int> g = cur_R;
                        std::sort(g.begin(), g.end());
                        for (int v : g) covered[static_cast<std::size_t>(v)] = 1;
                        cliques.push_back(std::move(g));
                    }
                    return;
                }

                // Choose pivot u in P U X maximizing |P intersect N(u)|.
                int pivot = -1;
                int best_deg = -1;
                auto check_pivot_set = [&](const BitSet& bs) {
                    for (int wi = 0; wi < KW; ++wi) {
                        std::uint64_t bits = bs.w[static_cast<std::size_t>(wi)];
                        const int base = wi << 6;
                        while (bits != 0ULL) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int u = base + b;
                            const int deg = P.count_intersect(mutex_adj.row(u));
                            if (deg > best_deg) {
                                best_deg = deg;
                                pivot = u;
                            }
                        }
                    }
                };
                check_pivot_set(P);
                check_pivot_set(X);

                // Candidates = P \ N(pivot)
                BitSet cands = P;
                if (pivot >= 0) {
                    const std::uint64_t* rp = mutex_adj.row(pivot);
                    for (int wi = 0; wi < KW; ++wi) {
                        cands.w[static_cast<std::size_t>(wi)] &= ~rp[wi];
                    }
                }

                for (int wi = 0; wi < KW; ++wi) {
                    std::uint64_t bits = cands.w[static_cast<std::size_t>(wi)];
                    const int base = wi << 6;
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int v = base + b;

                        const std::uint64_t* rv = mutex_adj.row(v);
                        BitSet nextP(KW);
                        BitSet nextX(KW);
                        for (int k = 0; k < KW; ++k) {
                            nextP.w[static_cast<std::size_t>(k)] = P.w[static_cast<std::size_t>(k)] & rv[k];
                            nextX.w[static_cast<std::size_t>(k)] = X.w[static_cast<std::size_t>(k)] & rv[k];
                        }
                        cur_R.push_back(v);
                        self(self, std::move(nextP), std::move(nextX));
                        cur_R.pop_back();
                        if (bk_stopped) return;

                        P.clear(v);
                        X.set(v);
                    }
                }
            };

            if (!bk_stopped) {
                BitSet initP(KW);
                BitSet initX(KW);
                for (int i = 0; i < new_N; ++i) {
                    bool has_nbr = false;
                    const std::uint64_t* ri = mutex_adj.row(i);
                    for (int k = 0; k < KW; ++k) {
                        if (ri[k] != 0ULL) {
                            has_nbr = true;
                            break;
                        }
                    }
                    if (has_nbr) initP.set(i);
                }
                if (!initP.empty()) {
                    bron_kerbosch(bron_kerbosch, std::move(initP), std::move(initX));
                }
            }

            // If Bron-Kerbosch hit its sub-cap (or was bypassed for large N), greedily extend uncovered vertices.
            if (bk_stopped) {
                const bool fast_greedy = (fast_v19 && new_N > 4096);
                const double greedy_stop_time =
                    fast_greedy ? (elapsed_h2() + 0.50) : (time_budget_sec * 0.95);
                std::vector<std::uint64_t> cand_w(static_cast<std::size_t>(KW));
                for (int i = 0; i < new_N; ++i) {
                    if ((i & 31) == 0) {
                        guard.check_periodic();
                        if (elapsed_h2() >= greedy_stop_time) break;
                    }
                    if (covered[static_cast<std::size_t>(i)]) continue;
                    const std::uint64_t* ri = mutex_adj.row(i);
                    bool has_nbr = false;
                    for (int k = 0; k < KW; ++k) {
                        cand_w[static_cast<std::size_t>(k)] = ri[k];
                        if (ri[k] != 0ULL) has_nbr = true;
                    }
                    if (!has_nbr) continue;

                    std::vector<int> g;
                    g.push_back(i);
                    while (true) {
                        int best_u = -1;
                        int best_deg = -1;
                        int checked = 0;
                        const int max_cand_check = fast_greedy ? 8 : new_N;
                        for (int k = 0; k < KW && checked < max_cand_check; ++k) {
                            std::uint64_t bits = cand_w[static_cast<std::size_t>(k)];
                            const int base = k << 6;
                            while (bits != 0ULL && checked < max_cand_check) {
                                const int b = std::countr_zero(bits);
                                bits &= (bits - 1ULL);
                                const int u = base + b;
                                ++checked;
                                const std::uint64_t* ru = mutex_adj.row(u);
                                int deg = 0;
                                for (int m = 0; m < KW; ++m) {
                                    deg += std::popcount(cand_w[static_cast<std::size_t>(m)] & ru[m]);
                                }
                                if (deg > best_deg) {
                                    best_deg = deg;
                                    best_u = u;
                                }
                            }
                        }
                        if (best_u < 0) break;
                        g.push_back(best_u);
                        const std::uint64_t* rbest = mutex_adj.row(best_u);
                        for (int k = 0; k < KW; ++k) {
                            cand_w[static_cast<std::size_t>(k)] &= rbest[k];
                        }
                    }
                    if (g.size() >= 2) {
                        std::sort(g.begin(), g.end());
                        for (int v : g) covered[static_cast<std::size_t>(v)] = 1;
                        cliques.push_back(std::move(g));
                    }
                }
            }

            std::sort(cliques.begin(), cliques.end());
            cliques.erase(std::unique(cliques.begin(), cliques.end()), cliques.end());
        }
    }

    // Extract sound backward-only h^2 dead-end unit literals and literal pairs
    // (forward-reachable yet backward-unreachable) in post-compaction literal IDs
    // ([0, new_N) = pos, [new_N, 2*new_N) = neg).
    std::vector<int> dead_end_units;
    std::vector<std::pair<int, int>> dead_end_pairs;
    if (do_bwd && new_N >= 1) {
        for (int i = 0; i < new_N; ++i) {
            const int old_f = new_to_old_fact[static_cast<std::size_t>(i)];
            if (fwd_reach.test(old_f, old_f) && !bwd_tightened.test(old_f, old_f)) {
                dead_end_units.push_back(i);
            }
            const int old_nf = N + old_f;
            if (fwd_reach.test(old_nf, old_nf) && !bwd_tightened.test(old_nf, old_nf)) {
                dead_end_units.push_back(new_N + i);
            }
        }
    }
    if (do_bwd && new_N >= 2) {
        const std::size_t kMaxDeadEndPairs = fast_v19 ? 262144ULL : 32768ULL;
        const int kMaxPairsPerLit = fast_v19 ? 256 : 128;
        const double pair_stop_time =
            fast_v19 ? std::max(time_budget_sec * 0.92, elapsed_h2() + 0.35)
                     : (time_budget_sec * 0.90);
        const int old_W = fwd_reach.words();
        std::vector<int> lit_pair_count(static_cast<std::size_t>(2 * new_N), 0);
        auto extract_band = [&](bool neg_i, bool neg_j) {
            for (int i = 0; i < new_N && dead_end_pairs.size() < kMaxDeadEndPairs; ++i) {
                if ((i & 63) == 0) {
                    guard.check_periodic();
                    if (elapsed_h2() >= pair_stop_time) return;
                }
                const int lit_i = i + (neg_i ? new_N : 0);
                if (lit_pair_count[static_cast<std::size_t>(lit_i)] >= kMaxPairsPerLit) continue;
                const int old_i = new_to_old_fact[static_cast<std::size_t>(i)] + (neg_i ? N : 0);
                // Skip unit dead ends (already exported in dead_end_units).
                if (!bwd_tightened.test(old_i, old_i)) continue;
                const std::uint64_t* rf = fwd_reach.row(old_i);
                const std::uint64_t* rb = bwd_tightened.row(old_i);
                const int w_beg = neg_j ? (N >> 6) : 0;
                const int w_end = neg_j ? old_W : std::min(old_W, (N + 63) >> 6);
                for (int w = w_beg; w < w_end; ++w) {
                    std::uint64_t diff = rf[w] & ~rb[w];
                    while (diff != 0ULL) {
                        const int b = std::countr_zero(diff);
                        diff &= (diff - 1ULL);
                        const int old_l = (w << 6) + b;
                        if (neg_j) {
                            if (old_l < N || old_l >= 2 * N) continue;
                        } else {
                            if (old_l >= N) continue;
                        }
                        if (!bwd_tightened.test(old_l, old_l)) continue;
                        const int old_f = neg_j ? (old_l - N) : old_l;
                        const int j = old_to_new_fact[static_cast<std::size_t>(old_f)];
                        if (j < 0 || j == i) continue;
                        if (neg_i == neg_j && j <= i) continue;
                        const int lit_j = j + (neg_j ? new_N : 0);
                        if (lit_pair_count[static_cast<std::size_t>(lit_j)] >= kMaxPairsPerLit) {
                            continue;
                        }
                        dead_end_pairs.emplace_back(lit_i, lit_j);
                        ++lit_pair_count[static_cast<std::size_t>(lit_i)];
                        ++lit_pair_count[static_cast<std::size_t>(lit_j)];
                        if (dead_end_pairs.size() >= kMaxDeadEndPairs) return;
                        if (lit_pair_count[static_cast<std::size_t>(lit_i)] >= kMaxPairsPerLit) {
                            break;
                        }
                    }
                    if (lit_pair_count[static_cast<std::size_t>(lit_i)] >= kMaxPairsPerLit) break;
                }
            }
        };
        // Prioritize positive-positive pairs first, then positive-negative, then negative-negative.
        extract_band(false, false);
        if (dead_end_pairs.size() < kMaxDeadEndPairs) extract_band(false, true);
        if (dead_end_pairs.size() < kMaxDeadEndPairs) extract_band(true, true);
    }

    // Check if any compaction (facts, ops, or CEs) is needed.
    // CRITICAL SOUNDNESS RULE: NEVER prune a CE based on backward-h^2; strictly use fwd_reach!
    bool ce_pruned = false;
    if (has_ce) {
        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if (!keep_op[static_cast<std::size_t>(op_idx)]) continue;
            const CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];
            for (const CompiledCE& cce : cop.ces) {
                if (cce.inconsistent || !fwd_reach.is_clique(cce.cond)) {
                    ce_pruned = true;
                    break;
                }
            }
            if (ce_pruned) break;
        }
    }

    if (new_N < N || new_num_ops < num_ops || ce_pruned || task.num_facts != N) {
        std::vector<std::string> new_fact_names(static_cast<std::size_t>(new_N));
        for (int ni = 0; ni < new_N; ++ni) {
            new_fact_names[static_cast<std::size_t>(ni)] =
                std::move(task.fact_names[static_cast<std::size_t>(new_to_old_fact[static_cast<std::size_t>(ni)])]);
        }

        WorkingState new_init(new_N);
        for (int ni = 0; ni < new_N; ++ni) {
            if (task.initial_state.test(new_to_old_fact[static_cast<std::size_t>(ni)])) {
                new_init.set(ni);
            }
        }

        auto remap_pos_vec = [&](std::vector<int>& vec) {
            std::size_t w = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int f = vec[i];
                if (f >= 0 && f < N) {
                    const int nf = old_to_new_fact[static_cast<std::size_t>(f)];
                    if (nf >= 0) vec[w++] = nf;
                }
            }
            vec.resize(w);
        };
        auto remap_or_erase_vec = [&](std::vector<int>& vec) {
            std::size_t w = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int f = vec[i];
                if (f >= 0 && f < N) {
                    const int nf = old_to_new_fact[static_cast<std::size_t>(f)];
                    if (nf >= 0) vec[w++] = nf;
                }
            }
            vec.resize(w);
        };

        remap_pos_vec(task.goal_pos);
        remap_or_erase_vec(task.goal_neg);

        std::vector<GroundOperator> new_ops;
        new_ops.reserve(static_cast<std::size_t>(new_num_ops));
        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if (!keep_op[static_cast<std::size_t>(op_idx)]) continue;
            GroundOperator op = std::move(task.operators[static_cast<std::size_t>(op_idx)]);
            remap_pos_vec(op.pos_pre);
            remap_or_erase_vec(op.neg_pre);
            remap_pos_vec(op.add_effects);
            remap_or_erase_vec(op.del_effects);

            if (!op.cond_effects.empty()) {
                const CompiledOp& cop = cops[static_cast<std::size_t>(op_idx)];
                std::vector<CondEffect> new_ces;
                new_ces.reserve(op.cond_effects.size());
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const CompiledCE& cce = cop.ces[ci];
                    if (cce.inconsistent || !fwd_reach.is_clique(cce.cond)) {
                        continue;
                    }
                    CondEffect ce = std::move(op.cond_effects[ci]);
                    remap_pos_vec(ce.pos_cond);
                    remap_or_erase_vec(ce.neg_cond);
                    remap_pos_vec(ce.adds);
                    remap_or_erase_vec(ce.dels);
                    new_ces.push_back(std::move(ce));
                }
                op.cond_effects = std::move(new_ces);
            }
            new_ops.push_back(std::move(op));
        }

        task.num_base_facts = new_N;
        task.num_facts = new_N;
        task.fact_names = std::move(new_fact_names);
        task.initial_state = std::move(new_init);
        task.operators = std::move(new_ops);
    }

    res.computed = true;
    res.proved_unsolvable = false;
    res.reachable_fact.assign(static_cast<std::size_t>(new_N), true);
    res.reachable_op.assign(task.operators.size(), true);
    res.mutex_groups = std::move(cliques);
    res.dead_end_units = std::move(dead_end_units);
    res.dead_end_pairs = std::move(dead_end_pairs);
    return res;
}

// v0.29 Sound Control-Variable-Pivoted Forward/Backward h^2:
// For large STRIPS tasks (160k < |O| <= 550k in v29, up to 1.2M in v30) where full O(N^2) h^2
// bails out, detects a single verified exact-1 control variable C plus verified C-gated at-most-1
// mutex groups G_m, then runs bit-parallel forward F[c][f] and backward R[c][f] reachability
// (iterative up to 4 passes + clean fact compaction + non-truncating control-forbidden oracle
// under use_v30_h2), emitting sound dead_end_units, dead_end_pairs, ctrl_pivot_facts,
// ctrl_dead_facts, ctrl_forbidden_facts, mutex_groups, and pruning provably dead operators.
H2Result run_ctrl_pivoted_bwd_h2(Task& task,
                                 ResourceGuard& guard,
                                 double time_budget_sec,
                                 bool use_v30_h2) {
    guard.check_periodic();
    H2Result res;

    const int N = task.num_base_facts;
    const std::size_t num_ops_sz = task.operators.size();
    const std::size_t max_ops = use_v30_h2 ? 1200000ULL : 550000ULL;
    const std::size_t max_k = use_v30_h2 ? 1600ULL : 4096ULL;
    const std::size_t max_mat_bytes = use_v30_h2 ? (32ULL << 20) : (64ULL << 20);
    if (task.has_axioms() || task.has_conditional_effects() || task.has_extra_conds() ||
        N <= 0 || N > 25000 || num_ops_sz == 0ULL || num_ops_sz > max_ops ||
        time_budget_sec <= 0.0) {
        return res;
    }

    const auto t_start = std::chrono::steady_clock::now();
    auto elapsed_sec = [&]() -> double {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t_start).count();
    };
    auto budget_exceeded = [&]() -> bool {
        return elapsed_sec() >= time_budget_sec;
    };

    const int num_ops = static_cast<int>(num_ops_sz);

    // 1. Single-pass per-fact transition statistics and CSR del/add indices.
    std::vector<int> del_pre_cnt(static_cast<std::size_t>(N), 0);
    std::vector<int> add_new_cnt(static_cast<std::size_t>(N), 0);
    std::vector<int> prevail_cnt(static_cast<std::size_t>(N), 0);
    std::vector<std::uint8_t> del_no_pre(static_cast<std::size_t>(N), 0);
    std::vector<std::uint32_t> del_op_off(static_cast<std::size_t>(N) + 1ULL, 0);
    std::vector<std::uint32_t> touch_op_off(static_cast<std::size_t>(N) + 1ULL, 0);

    auto vec_contains = [](const std::vector<int>& v, int x) noexcept -> bool {
        for (int e : v) {
            if (e == x) return true;
        }
        return false;
    };

    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const auto& op = task.operators[static_cast<std::size_t>(oi)];
        for (int f : op.pos_pre) {
            if (f >= 0 && f < N && !vec_contains(op.del_effects, f)) {
                ++prevail_cnt[static_cast<std::size_t>(f)];
            }
        }
        for (int f : op.del_effects) {
            if (f < 0 || f >= N) continue;
            if (vec_contains(op.add_effects, f)) continue;
            if (vec_contains(op.pos_pre, f)) {
                ++del_pre_cnt[static_cast<std::size_t>(f)];
                ++del_op_off[static_cast<std::size_t>(f) + 1ULL];
            } else {
                del_no_pre[static_cast<std::size_t>(f)] = 1;
            }
            ++touch_op_off[static_cast<std::size_t>(f) + 1ULL];
        }
        for (int f : op.add_effects) {
            if (f < 0 || f >= N) continue;
            if (!vec_contains(op.pos_pre, f)) {
                ++add_new_cnt[static_cast<std::size_t>(f)];
            }
            ++touch_op_off[static_cast<std::size_t>(f) + 1ULL];
        }
    }

    for (int f = 0; f < N; ++f) {
        del_op_off[static_cast<std::size_t>(f + 1)] += del_op_off[static_cast<std::size_t>(f)];
        touch_op_off[static_cast<std::size_t>(f + 1)] += touch_op_off[static_cast<std::size_t>(f)];
    }
    std::vector<int> del_op_dat(static_cast<std::size_t>(del_op_off.back()));
    std::vector<int> touch_op_dat(static_cast<std::size_t>(touch_op_off.back()));
    {
        std::vector<std::uint32_t> dcur = del_op_off;
        std::vector<std::uint32_t> tcur = touch_op_off;
        for (int oi = 0; oi < num_ops; ++oi) {
            if ((oi & 8191) == 0) {
                guard.check_periodic();
                if (budget_exceeded()) return res;
            }
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            for (int f : op.del_effects) {
                if (f < 0 || f >= N) continue;
                if (vec_contains(op.add_effects, f)) continue;
                if (vec_contains(op.pos_pre, f)) {
                    del_op_dat[dcur[static_cast<std::size_t>(f)]++] = oi;
                }
                touch_op_dat[tcur[static_cast<std::size_t>(f)]++] = oi;
            }
            for (int f : op.add_effects) {
                if (f < 0 || f >= N) continue;
                touch_op_dat[tcur[static_cast<std::size_t>(f)]++] = oi;
            }
        }
    }

    // Strict full-task exact-1 verifier for a candidate control set C (16 <= |C| <= 4096).
    std::vector<int> cand_mark(static_cast<std::size_t>(N), 0);
    int cand_stamp = 0;
    auto verify_exact_one_ctrl = [&](const std::vector<int>& C, int& out_c_init_idx) -> bool {
        if (C.size() < 16ULL || C.size() > max_k) return false;
        ++cand_stamp;
        const int st = cand_stamp;
        out_c_init_idx = -1;
        int init_cnt = 0;
        for (std::size_t i = 0; i < C.size(); ++i) {
            const int f = C[i];
            if (f < 0 || f >= N || cand_mark[static_cast<std::size_t>(f)] == st) return false;
            cand_mark[static_cast<std::size_t>(f)] = st;
            if (task.initial_state.test(f)) {
                ++init_cnt;
                out_c_init_idx = static_cast<int>(i);
            }
        }
        if (init_cnt != 1 || out_c_init_idx < 0) return false;

        for (int oi = 0; oi < num_ops; ++oi) {
            if ((oi & 8191) == 0) {
                guard.check_periodic();
                if (budget_exceeded()) return false;
            }
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            int add_cnt = 0;
            int add_f = -1;
            for (int f : op.add_effects) {
                if (f >= 0 && f < N && cand_mark[static_cast<std::size_t>(f)] == st) {
                    if (f != add_f) {
                        ++add_cnt;
                        add_f = f;
                    }
                }
            }
            if (add_cnt > 1) return false;
            int del_cnt = 0;
            int del_f = -1;
            for (int f : op.del_effects) {
                if (f >= 0 && f < N && cand_mark[static_cast<std::size_t>(f)] == st &&
                    f != add_f) {
                    if (f != del_f) {
                        ++del_cnt;
                        del_f = f;
                    }
                }
            }
            if (del_cnt > 1) return false;
            if (del_cnt == 1) {
                if (add_cnt != 1 || !vec_contains(op.pos_pre, del_f)) return false;
            } else if (add_cnt == 1) {
                if (!vec_contains(op.pos_pre, add_f)) return false;
            }
        }
        return true;
    };

    std::vector<int> ctrl_facts;
    int c_init_idx = -1;
    const double discover_budget = std::min(time_budget_sec * 0.30, 0.45);

    // 2a. Check lifted_invariants first for any exact-1 group with 16 <= |C| <= 4096.
    if (!task.lifted_invariants.empty() && task.fact_names.size() >= static_cast<std::size_t>(N)) {
        std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> pred_intern;
        std::unordered_map<std::string, int, StringViewHash, std::equal_to<>> arg_intern;
        auto intern = [](auto& tbl, std::string_view sv) -> int {
            auto it = tbl.find(sv);
            if (it != tbl.end()) return it->second;
            const int id = static_cast<int>(tbl.size());
            tbl.emplace(std::string(sv), id);
            return id;
        };
        std::vector<std::vector<int>> pred_to_facts;
        std::vector<std::uint32_t> farg_off(static_cast<std::size_t>(N) + 1ULL, 0);
        std::vector<int> farg_dat;
        farg_dat.reserve(static_cast<std::size_t>(N) * 2ULL);
        for (int f = 0; f < N; ++f) {
            farg_off[static_cast<std::size_t>(f)] = static_cast<std::uint32_t>(farg_dat.size());
            std::string_view sv(task.fact_names[static_cast<std::size_t>(f)]);
            while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '(')) {
                sv.remove_prefix(1);
            }
            while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == ')')) {
                sv.remove_suffix(1);
            }
            std::size_t pos = 0;
            auto next_tok = [&]() -> std::string_view {
                while (pos < sv.size() && (sv[pos] == ' ' || sv[pos] == '\t')) ++pos;
                const std::size_t s = pos;
                while (pos < sv.size() && sv[pos] != ' ' && sv[pos] != '\t') ++pos;
                return sv.substr(s, pos - s);
            };
            std::string_view ptok = next_tok();
            if (!ptok.empty()) {
                const int pid = intern(pred_intern, ptok);
                if (static_cast<std::size_t>(pid) >= pred_to_facts.size()) {
                    pred_to_facts.resize(static_cast<std::size_t>(pid) + 1ULL);
                }
                pred_to_facts[static_cast<std::size_t>(pid)].push_back(f);
                while (pos < sv.size()) {
                    std::string_view atok = next_tok();
                    if (atok.empty()) break;
                    farg_dat.push_back(intern(arg_intern, atok));
                }
            }
            farg_off[static_cast<std::size_t>(f + 1)] = static_cast<std::uint32_t>(farg_dat.size());
        }

        std::unordered_map<std::vector<int>, std::vector<int>, VectorIntHash> lgroups;
        std::vector<int> fkey;
        for (const LiftedInvariant& inv : task.lifted_invariants) {
            if (elapsed_sec() >= discover_budget) break;
            if (inv.arity < 0) continue;
            lgroups.clear();
            for (const LiftedInvariantPart& part : inv.parts) {
                auto pit = pred_intern.find(part.predicate);
                if (pit == pred_intern.end()) continue;
                const std::size_t pid = static_cast<std::size_t>(pit->second);
                if (pid >= pred_to_facts.size()) continue;
                const std::size_t parity = part.args.size();
                for (int f : pred_to_facts[pid]) {
                    const std::uint32_t ab = farg_off[static_cast<std::size_t>(f)];
                    const std::uint32_t ae = farg_off[static_cast<std::size_t>(f + 1)];
                    if (static_cast<std::size_t>(ae - ab) != parity) continue;
                    fkey.assign(static_cast<std::size_t>(inv.arity), -1);
                    bool ok = true;
                    for (std::size_t p = 0; p < parity; ++p) {
                        const int aid = farg_dat[ab + p];
                        const auto& la = part.args[p];
                        if (la.kind == LiftedInvariantArg::Kind::Counted) continue;
                        if (la.kind == LiftedInvariantArg::Kind::Const) {
                            auto ait = arg_intern.find(la.const_name);
                            if (ait == arg_intern.end() || ait->second != aid) {
                                ok = false;
                                break;
                            }
                        } else {
                            if (la.param_idx < 0 || la.param_idx >= inv.arity) {
                                ok = false;
                                break;
                            }
                            int& slot = fkey[static_cast<std::size_t>(la.param_idx)];
                            if (slot < 0) slot = aid;
                            else if (slot != aid) {
                                ok = false;
                                break;
                            }
                        }
                    }
                    if (ok) lgroups[fkey].push_back(f);
                }
            }
            for (auto& kv : lgroups) {
                auto& vec = kv.second;
                if (vec.size() < 16ULL || vec.size() > max_k) continue;
                std::sort(vec.begin(), vec.end());
                vec.erase(std::unique(vec.begin(), vec.end()), vec.end());
                if (vec.size() <= ctrl_facts.size()) continue;
                int tmp_init = -1;
                if (verify_exact_one_ctrl(vec, tmp_init)) {
                    ctrl_facts = std::move(vec);
                    c_init_idx = tmp_init;
                }
            }
        }
    }

    // 2b. Pure-operator switch-graph exact-1 control variable discovery (fallback when lifted
    //     invariants are absent or did not cover a large exact-1 control group).
    if (ctrl_facts.empty() && elapsed_sec() < discover_budget) {
        std::vector<int> init_seeds;
        for (int f = 0; f < N; ++f) {
            if (task.initial_state.test(f) &&
                del_pre_cnt[static_cast<std::size_t>(f)] > 0 &&
                !del_no_pre[static_cast<std::size_t>(f)]) {
                init_seeds.push_back(f);
            }
        }
        std::sort(init_seeds.begin(), init_seeds.end(), [&](int a, int b) {
            if (del_pre_cnt[static_cast<std::size_t>(a)] !=
                del_pre_cnt[static_cast<std::size_t>(b)]) {
                return del_pre_cnt[static_cast<std::size_t>(a)] >
                       del_pre_cnt[static_cast<std::size_t>(b)];
            }
            return a < b;
        });
        if (init_seeds.size() > 12ULL) init_seeds.resize(12ULL);

        std::vector<int> in_c_st(static_cast<std::size_t>(N), 0);
        std::vector<int> forb_st(static_cast<std::size_t>(N), 0);
        std::vector<int> score_st(static_cast<std::size_t>(N), 0);
        std::vector<int> cover_cnt(static_cast<std::size_t>(N), 0);
        int grow_stamp = 0;
        int score_stamp = 0;

        for (int c0 : init_seeds) {
            if (elapsed_sec() >= discover_budget) break;
            ++grow_stamp;
            const int gst = grow_stamp;
            std::vector<int> C;
            C.push_back(c0);
            in_c_st[static_cast<std::size_t>(c0)] = gst;
            for (int f = 0; f < N; ++f) {
                if ((f != c0 && task.initial_state.test(f)) ||
                    del_no_pre[static_cast<std::size_t>(f)]) {
                    forb_st[static_cast<std::size_t>(f)] = gst;
                }
            }
            std::vector<int> ambig_ops;
            std::size_t qi = 0;
            bool ok = true;

            auto add_to_c = [&](int v) {
                if (in_c_st[static_cast<std::size_t>(v)] == gst) return;
                in_c_st[static_cast<std::size_t>(v)] = gst;
                C.push_back(v);
                // Any fact p co-occurring in pos_pre of an op deleting v cannot be mutex with v.
                const std::uint32_t dbv = del_op_off[static_cast<std::size_t>(v)];
                const std::uint32_t dev = del_op_off[static_cast<std::size_t>(v + 1)];
                for (std::uint32_t div = dbv; div < dev; ++div) {
                    const auto& dop = task.operators[static_cast<std::size_t>(del_op_dat[div])];
                    for (int p : dop.pos_pre) {
                        if (p >= 0 && p < N && p != v &&
                            in_c_st[static_cast<std::size_t>(p)] != gst) {
                            forb_st[static_cast<std::size_t>(p)] = gst;
                        }
                    }
                }
            };

            while (ok) {
                while (qi < C.size() && ok) {
                    if (C.size() > max_k || elapsed_sec() >= discover_budget) {
                        ok = false;
                        break;
                    }
                    const int u = C[qi++];
                    const std::uint32_t db = del_op_off[static_cast<std::size_t>(u)];
                    const std::uint32_t de = del_op_off[static_cast<std::size_t>(u + 1)];
                    for (std::uint32_t di = db; di < de; ++di) {
                        const int oi = del_op_dat[di];
                        const auto& op = task.operators[static_cast<std::size_t>(oi)];
                        int c_adds = 0;
                        int cand_cnt = 0;
                        int single_cand = -1;
                        for (int a : op.add_effects) {
                            if (a < 0 || a >= N) continue;
                            if (in_c_st[static_cast<std::size_t>(a)] == gst) {
                                ++c_adds;
                            } else if (forb_st[static_cast<std::size_t>(a)] != gst &&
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
                            add_to_c(single_cand);
                            for (int a : op.add_effects) {
                                if (a >= 0 && a < N && a != single_cand) {
                                    forb_st[static_cast<std::size_t>(a)] = gst;
                                }
                            }
                        } else {
                            ambig_ops.push_back(oi);
                        }
                    }
                }
                if (!ok) break;
                if (ambig_ops.empty()) break;

                // Resolve ambiguous ops (those with >= 2 add candidates) via greedy hitting set.
                std::vector<int> still_ambig;
                still_ambig.reserve(ambig_ops.size());
                bool forced_any = false;
                for (int oi : ambig_ops) {
                    guard.check_periodic();
                    const auto& op = task.operators[static_cast<std::size_t>(oi)];
                    int c_adds = 0;
                    int cand_cnt = 0;
                    int single_cand = -1;
                    for (int a : op.add_effects) {
                        if (a < 0 || a >= N) continue;
                        if (in_c_st[static_cast<std::size_t>(a)] == gst) {
                            ++c_adds;
                        } else if (forb_st[static_cast<std::size_t>(a)] != gst &&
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
                        add_to_c(single_cand);
                        for (int a : op.add_effects) {
                            if (a >= 0 && a < N && a != single_cand) {
                                forb_st[static_cast<std::size_t>(a)] = gst;
                            }
                        }
                        forced_any = true;
                    } else {
                        still_ambig.push_back(oi);
                    }
                }
                ambig_ops.swap(still_ambig);
                if (!ok) break;
                if (forced_any) continue;
                if (ambig_ops.empty()) break;

                ++score_stamp;
                const int sst = score_stamp;
                std::vector<int> scored_cands;
                for (int oi : ambig_ops) {
                    guard.check_periodic();
                    const auto& op = task.operators[static_cast<std::size_t>(oi)];
                    for (int a : op.add_effects) {
                        if (a < 0 || a >= N) continue;
                        if (in_c_st[static_cast<std::size_t>(a)] == gst ||
                            forb_st[static_cast<std::size_t>(a)] == gst ||
                            vec_contains(op.pos_pre, a)) {
                            continue;
                        }
                        if (score_st[static_cast<std::size_t>(a)] != sst) {
                            score_st[static_cast<std::size_t>(a)] = sst;
                            cover_cnt[static_cast<std::size_t>(a)] = 1;
                            scored_cands.push_back(a);
                        } else {
                            ++cover_cnt[static_cast<std::size_t>(a)];
                        }
                    }
                }
                if (scored_cands.empty()) {
                    ok = false;
                    break;
                }
                int best_v = -1;
                int best_no_prev = -1;
                int best_cov = -1;
                int best_add = -1;
                for (int v : scored_cands) {
                    const int no_prev = (prevail_cnt[static_cast<std::size_t>(v)] == 0) ? 1 : 0;
                    const int cov = cover_cnt[static_cast<std::size_t>(v)];
                    const int ac = add_new_cnt[static_cast<std::size_t>(v)];
                    if (no_prev > best_no_prev ||
                        (no_prev == best_no_prev &&
                         (cov > best_cov || (cov == best_cov && ac > best_add)))) {
                        best_no_prev = no_prev;
                        best_cov = cov;
                        best_add = ac;
                        best_v = v;
                    }
                }
                if (best_v < 0) {
                    ok = false;
                    break;
                }
                add_to_c(best_v);
                for (int oi : ambig_ops) {
                    guard.check_periodic();
                    const auto& op = task.operators[static_cast<std::size_t>(oi)];
                    if (vec_contains(op.add_effects, best_v)) {
                        for (int a : op.add_effects) {
                            if (a >= 0 && a < N && a != best_v) {
                                forb_st[static_cast<std::size_t>(a)] = gst;
                            }
                        }
                    }
                }
            }

            if (ok && C.size() >= 16ULL && C.size() <= max_k) {
                std::sort(C.begin(), C.end());
                int tmp_init = -1;
                if (verify_exact_one_ctrl(C, tmp_init)) {
                    ctrl_facts = std::move(C);
                    c_init_idx = tmp_init;
                    break;
                }
            }
        }
    }

    if (ctrl_facts.empty() || c_init_idx < 0 || budget_exceeded()) {
        return res;
    }

    const int K = static_cast<int>(ctrl_facts.size());
    const int W = (N + 63) / 64;
    // Memory guard check for F[K][W] + R[K][W] + compat_c[K][W]
    const std::size_t mat_bytes =
        3ULL * static_cast<std::size_t>(K) * static_cast<std::size_t>(W) * sizeof(std::uint64_t);
    if (mat_bytes > max_mat_bytes) return res;
    if (guard.memory_limit_mb() > 0) {
        const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
        const std::size_t cur_mem =
            std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
        if (cur_mem + mat_bytes + (32ULL << 20) >= limit_bytes) return res;
    }

    std::vector<int> fact_to_c(static_cast<std::size_t>(N), -1);
    for (int ci = 0; ci < K; ++ci) {
        fact_to_c[static_cast<std::size_t>(ctrl_facts[static_cast<std::size_t>(ci)])] = ci;
    }

    // 3. Classify every operator's exact control transition (c_pre -> c_post, or C-preserving).
    //    op_cpre[oi] >= 0, op_cpost[oi] >= 0 for C-modifying or C-requiring ops;
    //    op_cpre[oi] == -1 for C-agnostic ops; op_cpre[oi] == -2 for statically dead ops.
    std::vector<int> op_cpre(static_cast<std::size_t>(num_ops), -1);
    std::vector<int> op_cpost(static_cast<std::size_t>(num_ops), -1);
    std::unordered_map<std::uint64_t, int> c_edge_to_id;
    std::vector<std::pair<int, int>> c_edges;
    std::vector<int> c_edge_op_cnt;
    std::vector<int> op_cedge_id(static_cast<std::size_t>(num_ops), -1);

    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 8191) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const auto& op = task.operators[static_cast<std::size_t>(oi)];
        int pre_c = -1;
        bool dead_op = false;
        for (int p : op.pos_pre) {
            if (p < 0 || p >= N) continue;
            const int ci = fact_to_c[static_cast<std::size_t>(p)];
            if (ci >= 0) {
                if (pre_c >= 0 && pre_c != ci) {
                    dead_op = true;
                    break;
                }
                pre_c = ci;
            }
            if (vec_contains(op.neg_pre, p)) {
                dead_op = true;
                break;
            }
        }
        if (dead_op) {
            op_cpre[static_cast<std::size_t>(oi)] = -2;
            continue;
        }
        int add_c = -1;
        for (int a : op.add_effects) {
            if (a >= 0 && a < N && fact_to_c[static_cast<std::size_t>(a)] >= 0) {
                add_c = fact_to_c[static_cast<std::size_t>(a)];
                break;
            }
        }
        int del_c = -1;
        for (int d : op.del_effects) {
            if (d >= 0 && d < N) {
                const int ci = fact_to_c[static_cast<std::size_t>(d)];
                if (ci >= 0 && ci != add_c) {
                    del_c = ci;
                    break;
                }
            }
        }
        if (del_c >= 0) {
            // Exact-1 verified => del_c == pre_c and add_c >= 0
            op_cpre[static_cast<std::size_t>(oi)] = del_c;
            op_cpost[static_cast<std::size_t>(oi)] = add_c;
            const std::uint64_t key =
                (static_cast<std::uint64_t>(static_cast<std::uint32_t>(del_c)) << 32) |
                static_cast<std::uint32_t>(add_c);
            auto it = c_edge_to_id.find(key);
            int eid = -1;
            if (it == c_edge_to_id.end()) {
                eid = static_cast<int>(c_edges.size());
                c_edge_to_id.emplace(key, eid);
                c_edges.emplace_back(del_c, add_c);
                c_edge_op_cnt.push_back(1);
            } else {
                eid = it->second;
                ++c_edge_op_cnt[static_cast<std::size_t>(eid)];
            }
            op_cedge_id[static_cast<std::size_t>(oi)] = eid;
        } else if (pre_c >= 0) {
            op_cpre[static_cast<std::size_t>(oi)] = pre_c;
            op_cpost[static_cast<std::size_t>(oi)] = pre_c;
        } else {
            op_cpre[static_cast<std::size_t>(oi)] = -1;
            op_cpost[static_cast<std::size_t>(oi)] = -1;
        }
    }

    // 4. Discover verified C-gated at-most-1 mutex groups G_1..G_M (such as split-transaction
    //    argument registers `sum_{f in G} 1[f] + sum_{c in C_zero(G)} 1[c] == 1`).
    struct VerifiedMutexGrp {
        std::vector<int> facts;
        std::vector<std::uint8_t> c_zero; // size K: 1 iff fact in G is provably mutex with C[c]
        std::vector<std::pair<int, std::uint64_t>> word_masks;
    };
    std::vector<VerifiedMutexGrp> c_gated_grps;
    std::vector<int> fact_to_grp(static_cast<std::size_t>(N), -1); // 0 = C, 1..M = c_gated_grps
    for (int f : ctrl_facts) fact_to_grp[static_cast<std::size_t>(f)] = 0;

    if (!c_edges.empty() && task.fact_names.size() >= static_cast<std::size_t>(N) &&
        !budget_exceeded()) {
        // Compute reachable C states from c_init_idx in the C-transition graph.
        std::vector<std::vector<int>> c_adj_fwd(static_cast<std::size_t>(K));
        std::vector<std::vector<std::pair<int, int>>> c_uadj(static_cast<std::size_t>(K));
        for (std::size_t ei = 0; ei < c_edges.size(); ++ei) {
            const int u = c_edges[ei].first;
            const int v = c_edges[ei].second;
            c_adj_fwd[static_cast<std::size_t>(u)].push_back(v);
            c_uadj[static_cast<std::size_t>(u)].emplace_back(v, static_cast<int>(ei));
            c_uadj[static_cast<std::size_t>(v)].emplace_back(u, static_cast<int>(ei));
        }
        std::vector<std::uint8_t> c_reach(static_cast<std::size_t>(K), 0);
        {
            std::vector<int> rq = {c_init_idx};
            c_reach[static_cast<std::size_t>(c_init_idx)] = 1;
            for (std::size_t ri = 0; ri < rq.size(); ++ri) {
                for (int nxt : c_adj_fwd[static_cast<std::size_t>(rq[ri])]) {
                    if (!c_reach[static_cast<std::size_t>(nxt)]) {
                        c_reach[static_cast<std::size_t>(nxt)] = 1;
                        rq.push_back(nxt);
                    }
                }
            }
        }

        // Partition non-init, non-C facts by predicate name as candidate C-gated groups.
        std::unordered_map<std::string, std::vector<int>, StringViewHash, std::equal_to<>> pred_grps;
        for (int f = 0; f < N; ++f) {
            if (fact_to_grp[static_cast<std::size_t>(f)] >= 0) continue;
            if (task.initial_state.test(f)) continue;
            std::string_view sv(task.fact_names[static_cast<std::size_t>(f)]);
            while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '(')) {
                sv.remove_prefix(1);
            }
            std::size_t sp = 0;
            while (sp < sv.size() && sv[sp] != ' ' && sv[sp] != '\t' && sv[sp] != ')') ++sp;
            if (sp == 0) continue;
            std::string pname(sv.substr(0, sp));
            pred_grps[pname].push_back(f);
        }

        const std::size_t n_cedges = c_edges.size();
        std::vector<int> g_op_st(static_cast<std::size_t>(num_ops), 0);
        int g_op_stamp = 0;
        std::vector<int> g_fact_st(static_cast<std::size_t>(N), 0);
        int g_fact_stamp = 0;
        std::vector<int> edge_touch_cnt(n_cedges, 0);
        std::vector<std::int8_t> edge_req_pre(n_cedges, -1);
        std::vector<std::int8_t> edge_req_post(n_cedges, -1);
        std::vector<int> touched_eids;

        for (auto& [pname, gfacts] : pred_grps) {
            (void)pname;
            if (gfacts.size() < 2ULL || gfacts.size() > 1024ULL) continue;
            if (budget_exceeded()) break;
            ++g_fact_stamp;
            const int fst = g_fact_stamp;
            bool skip_g = false;
            for (int f : gfacts) {
                if (fact_to_grp[static_cast<std::size_t>(f)] >= 0 || del_no_pre[static_cast<std::size_t>(f)]) {
                    skip_g = true;
                    break;
                }
                g_fact_st[static_cast<std::size_t>(f)] = fst;
            }
            if (skip_g) continue;

            ++g_op_stamp;
            const int ost = g_op_stamp;
            touched_eids.clear();
            bool g_ok = true;
            std::vector<int> same_c_req_active;

            for (int f : gfacts) {
                const std::uint32_t tb = touch_op_off[static_cast<std::size_t>(f)];
                const std::uint32_t te = touch_op_off[static_cast<std::size_t>(f + 1)];
                for (std::uint32_t ti = tb; ti < te; ++ti) {
                    const int oi = touch_op_dat[ti];
                    if (g_op_st[static_cast<std::size_t>(oi)] == ost) continue;
                    g_op_st[static_cast<std::size_t>(oi)] = ost;
                    if (op_cpre[static_cast<std::size_t>(oi)] == -2) continue;

                    const auto& op = task.operators[static_cast<std::size_t>(oi)];
                    int a_cnt = 0;
                    int a_f = -1;
                    for (int af : op.add_effects) {
                        if (af >= 0 && af < N && g_fact_st[static_cast<std::size_t>(af)] == fst) {
                            if (af != a_f) {
                                ++a_cnt;
                                a_f = af;
                            }
                        }
                    }
                    if (a_cnt > 1) {
                        g_ok = false;
                        break;
                    }
                    int d_cnt = 0;
                    int d_f = -1;
                    for (int df : op.del_effects) {
                        if (df >= 0 && df < N && g_fact_st[static_cast<std::size_t>(df)] == fst &&
                            df != a_f) {
                            if (df != d_f) {
                                ++d_cnt;
                                d_f = df;
                            }
                        }
                    }
                    if (d_cnt > 1) {
                        g_ok = false;
                        break;
                    }
                    if (d_cnt == 1 && !vec_contains(op.pos_pre, d_f)) {
                        g_ok = false;
                        break;
                    }
                    if (a_cnt == 1 && d_cnt == 0 && vec_contains(op.pos_pre, a_f)) {
                        // Self-adding an already-present fact in G -> requires color == 1
                        const int cp = op_cpre[static_cast<std::size_t>(oi)];
                        if (cp < 0) {
                            g_ok = false;
                            break;
                        }
                        same_c_req_active.push_back(cp);
                        continue;
                    }

                    const int eid = op_cedge_id[static_cast<std::size_t>(oi)];
                    if (eid < 0) {
                        if (a_cnt == 1 && d_cnt == 1) {
                            const int cp = op_cpre[static_cast<std::size_t>(oi)];
                            if (cp < 0) {
                                g_ok = false;
                                break;
                            }
                            same_c_req_active.push_back(cp);
                            continue;
                        }
                        g_ok = false;
                        break;
                    }

                    const std::int8_t rp = (d_cnt == 1) ? 1 : 0;
                    const std::int8_t rq = (a_cnt == 1) ? 1 : 0;
                    const std::size_t ueid = static_cast<std::size_t>(eid);
                    if (edge_touch_cnt[ueid] == 0) {
                        touched_eids.push_back(eid);
                        edge_req_pre[ueid] = rp;
                        edge_req_post[ueid] = rq;
                    } else if (edge_req_pre[ueid] != rp || edge_req_post[ueid] != rq) {
                        g_ok = false;
                        break;
                    }
                    ++edge_touch_cnt[ueid];
                }
                if (!g_ok) break;
            }

            if (g_ok && touched_eids.empty()) g_ok = false;
            if (g_ok) {
                for (int eid : touched_eids) {
                    const std::size_t ueid = static_cast<std::size_t>(eid);
                    if (edge_touch_cnt[ueid] < c_edge_op_cnt[ueid]) {
                        // Some op on the same C-edge does not touch G -> preserves color;
                        // conflicts if touched ops flip color.
                        if (edge_req_pre[ueid] != edge_req_post[ueid]) {
                            g_ok = false;
                            break;
                        }
                    }
                }
            }

            std::vector<std::int8_t> color(static_cast<std::size_t>(K), -1);
            if (g_ok) {
                std::vector<int> q;
                q.reserve(static_cast<std::size_t>(K));
                color[static_cast<std::size_t>(c_init_idx)] = 0;
                q.push_back(c_init_idx);

                auto assign_col = [&](int c, std::int8_t col) -> bool {
                    std::int8_t& slot = color[static_cast<std::size_t>(c)];
                    if (slot == -1) {
                        slot = col;
                        q.push_back(c);
                        return true;
                    }
                    return slot == col;
                };

                for (int c_act : same_c_req_active) {
                    if (c_reach[static_cast<std::size_t>(c_act)] && !assign_col(c_act, 1)) {
                        g_ok = false;
                        break;
                    }
                }
                for (int eid : touched_eids) {
                    if (!g_ok) break;
                    const int u = c_edges[static_cast<std::size_t>(eid)].first;
                    const int v = c_edges[static_cast<std::size_t>(eid)].second;
                    if (!c_reach[static_cast<std::size_t>(u)]) continue;
                    if (!assign_col(u, edge_req_pre[static_cast<std::size_t>(eid)]) ||
                        !assign_col(v, edge_req_post[static_cast<std::size_t>(eid)])) {
                        g_ok = false;
                        break;
                    }
                }

                for (std::size_t qi = 0; qi < q.size() && g_ok; ++qi) {
                    const int u = q[qi];
                    const std::int8_t cu = color[static_cast<std::size_t>(u)];
                    for (const auto& [v, eid] : c_uadj[static_cast<std::size_t>(u)]) {
                        if (!c_reach[static_cast<std::size_t>(
                                c_edges[static_cast<std::size_t>(eid)].first)]) {
                            continue;
                        }
                        const std::size_t ueid = static_cast<std::size_t>(eid);
                        if (edge_touch_cnt[ueid] == 0 ||
                            edge_touch_cnt[ueid] < c_edge_op_cnt[ueid]) {
                            // Untouched (or partially untouched) edge preserves color
                            if (!assign_col(v, cu)) {
                                g_ok = false;
                                break;
                            }
                        }
                    }
                }
            }

            for (int eid : touched_eids) {
                edge_touch_cnt[static_cast<std::size_t>(eid)] = 0;
                edge_req_pre[static_cast<std::size_t>(eid)] = -1;
                edge_req_post[static_cast<std::size_t>(eid)] = -1;
            }

            if (g_ok) {
                VerifiedMutexGrp grp;
                grp.facts = gfacts;
                grp.c_zero.assign(static_cast<std::size_t>(K), 0);
                for (int ci = 0; ci < K; ++ci) {
                    if (c_reach[static_cast<std::size_t>(ci)] &&
                        color[static_cast<std::size_t>(ci)] == 0) {
                        grp.c_zero[static_cast<std::size_t>(ci)] = 1;
                    }
                }
                const int gid = static_cast<int>(c_gated_grps.size()) + 1;
                for (int f : grp.facts) {
                    fact_to_grp[static_cast<std::size_t>(f)] = gid;
                }
                // Build compact word_masks for O(|words_in_G|) masking
                std::vector<int> sorted_f = grp.facts;
                std::sort(sorted_f.begin(), sorted_f.end());
                for (int f : sorted_f) {
                    const int w = f >> 6;
                    const std::uint64_t b = 1ULL << static_cast<unsigned>(f & 63);
                    if (!grp.word_masks.empty() && grp.word_masks.back().first == w) {
                        grp.word_masks.back().second |= b;
                    } else {
                        grp.word_masks.emplace_back(w, b);
                    }
                }
                c_gated_grps.push_back(std::move(grp));
            }
        }
    }

    // 5. Build compat_c[K][W] bitmasks and index operators by c_pre / c_post.
    const std::uint64_t last_word_mask =
        ((N & 63) == 0) ? ~0ULL : ((1ULL << static_cast<unsigned>(N & 63)) - 1ULL);
    std::vector<std::uint64_t> compat_c(static_cast<std::size_t>(K) * static_cast<std::size_t>(W),
                                        ~0ULL);
    for (int ci = 0; ci < K; ++ci) {
        std::uint64_t* row = compat_c.data() + static_cast<std::size_t>(ci) * static_cast<std::size_t>(W);
        row[W - 1] &= last_word_mask;
        for (int cj = 0; cj < K; ++cj) {
            if (cj == ci) continue;
            const int cf = ctrl_facts[static_cast<std::size_t>(cj)];
            row[cf >> 6] &= ~(1ULL << static_cast<unsigned>(cf & 63));
        }
        for (const auto& grp : c_gated_grps) {
            if (grp.c_zero[static_cast<std::size_t>(ci)]) {
                for (const auto& [w, m] : grp.word_masks) {
                    row[w] &= ~m;
                }
            }
        }
    }

    auto bit_test = [](const std::uint64_t* row, int f) noexcept -> bool {
        return ((row[f >> 6] >> static_cast<unsigned>(f & 63)) & 1ULL) != 0ULL;
    };
    auto bit_set = [](std::uint64_t* row, int f) noexcept {
        row[f >> 6] |= (1ULL << static_cast<unsigned>(f & 63));
    };
    auto bit_clear = [](std::uint64_t* row, int f) noexcept {
        row[f >> 6] &= ~(1ULL << static_cast<unsigned>(f & 63));
    };

    std::vector<std::vector<int>> ops_by_cpre(static_cast<std::size_t>(K));
    std::vector<std::vector<int>> ops_by_cpost(static_cast<std::size_t>(K));
    std::vector<int> c_agnostic_ops;
    std::vector<std::uint8_t> op_static_dead(static_cast<std::size_t>(num_ops), 0);

    for (int oi = 0; oi < num_ops; ++oi) {
        const int cp = op_cpre[static_cast<std::size_t>(oi)];
        if (cp == -2) {
            op_static_dead[static_cast<std::size_t>(oi)] = 1;
            continue;
        }
        const auto& op = task.operators[static_cast<std::size_t>(oi)];
        bool bad = false;
        // Check mutex conflicts among op.pos_pre and with cp
        for (std::size_t i = 0; i < op.pos_pre.size() && !bad; ++i) {
            const int p = op.pos_pre[i];
            if (p < 0 || p >= N) continue;
            if (cp >= 0 && !bit_test(compat_c.data() + static_cast<std::size_t>(cp) *
                                                           static_cast<std::size_t>(W),
                                     p)) {
                bad = true;
                break;
            }
            const int gp = fact_to_grp[static_cast<std::size_t>(p)];
            if (gp >= 1) {
                for (std::size_t j = i + 1; j < op.pos_pre.size(); ++j) {
                    const int q = op.pos_pre[j];
                    if (q >= 0 && q < N && q != p && fact_to_grp[static_cast<std::size_t>(q)] == gp) {
                        bad = true;
                        break;
                    }
                }
            }
        }
        if (bad) {
            op_static_dead[static_cast<std::size_t>(oi)] = 1;
            continue;
        }
        if (cp >= 0) {
            ops_by_cpre[static_cast<std::size_t>(cp)].push_back(oi);
            ops_by_cpost[static_cast<std::size_t>(op_cpost[static_cast<std::size_t>(oi)])].push_back(oi);
        } else {
            c_agnostic_ops.push_back(oi);
        }
    }

    // 6. Iterative Control-Pivoted Forward F[K][W] <-> Backward R[K][W] fixpoint
    //    (single pass under v29; up to 4 passes + clean fact compaction + non-truncating
    //    control-forbidden oracle under use_v30_h2).
    const std::size_t mat_words = static_cast<std::size_t>(K) * static_cast<std::size_t>(W);
    std::vector<std::uint64_t> F(mat_words, 0ULL);
    std::vector<std::uint64_t> R(mat_words, 0ULL);

    // Pre-validate goal compatibility with C and c_gated_grps (static across iterations).
    int c_goal_idx = -1;
    for (int gf : task.goal_pos) {
        if (gf < 0 || gf >= N || vec_contains(task.goal_neg, gf)) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }
        const int ci = fact_to_c[static_cast<std::size_t>(gf)];
        if (ci >= 0) {
            if (c_goal_idx >= 0 && c_goal_idx != ci) {
                res.computed = true;
                res.proved_unsolvable = true;
                return res;
            }
            c_goal_idx = ci;
        }
    }
    for (std::size_t i = 0; i < task.goal_pos.size(); ++i) {
        const int g1 = task.goal_pos[i];
        const int grp1 = fact_to_grp[static_cast<std::size_t>(g1)];
        if (grp1 >= 1) {
            for (std::size_t j = i + 1; j < task.goal_pos.size(); ++j) {
                const int g2 = task.goal_pos[j];
                if (g2 != g1 && fact_to_grp[static_cast<std::size_t>(g2)] == grp1) {
                    res.computed = true;
                    res.proved_unsolvable = true;
                    return res;
                }
            }
        }
    }

    std::vector<int> dirty_q;
    dirty_q.reserve(static_cast<std::size_t>(K) * 2ULL);
    std::vector<std::uint8_t> in_dirty(static_cast<std::size_t>(K), 0);
    std::vector<std::uint64_t> row_buf(static_cast<std::size_t>(W), 0ULL);

    auto run_fwd_pass = [&](std::vector<std::uint64_t>& F_out) -> bool {
        std::fill(F_out.begin(), F_out.end(), 0ULL);
        auto f_row = [&](int c) noexcept -> std::uint64_t* {
            return F_out.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
        };
        {
            std::uint64_t* r0 = f_row(c_init_idx);
            for (int f = 0; f < N; ++f) {
                if (task.initial_state.test(f)) bit_set(r0, f);
            }
        }

        dirty_q.clear();
        std::fill(in_dirty.begin(), in_dirty.end(), 0);
        dirty_q.push_back(c_init_idx);
        in_dirty[static_cast<std::size_t>(c_init_idx)] = 1;

        auto apply_fwd_op = [&](int oi, int cp, int cq) {
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            const std::uint64_t* fp = f_row(cp);
            if (!bit_test(fp, ctrl_facts[static_cast<std::size_t>(cp)])) return;
            for (int p : op.pos_pre) {
                if (p >= 0 && p < N && !bit_test(fp, p)) return;
            }
            const std::uint64_t* ccq =
                compat_c.data() + static_cast<std::size_t>(cq) * static_cast<std::size_t>(W);
            for (int w = 0; w < W; ++w) {
                row_buf[static_cast<std::size_t>(w)] = fp[w] & ccq[w];
            }
            for (int p : op.pos_pre) {
                if (p < 0 || p >= N) continue;
                const int gp = fact_to_grp[static_cast<std::size_t>(p)];
                if (gp >= 1) {
                    for (const auto& [w, m] : c_gated_grps[static_cast<std::size_t>(gp - 1)].word_masks) {
                        row_buf[static_cast<std::size_t>(w)] &= ~m;
                    }
                    if (bit_test(ccq, p)) bit_set(row_buf.data(), p);
                }
            }
            for (int nf : op.neg_pre) {
                if (nf >= 0 && nf < N) bit_clear(row_buf.data(), nf);
            }
            for (int d : op.del_effects) {
                if (d >= 0 && d < N) bit_clear(row_buf.data(), d);
            }
            for (int a : op.add_effects) {
                if (a < 0 || a >= N) continue;
                const int ga = fact_to_grp[static_cast<std::size_t>(a)];
                if (ga >= 1) {
                    for (const auto& [w, m] : c_gated_grps[static_cast<std::size_t>(ga - 1)].word_masks) {
                        row_buf[static_cast<std::size_t>(w)] &= ~m;
                    }
                }
                if (bit_test(ccq, a)) bit_set(row_buf.data(), a);
            }
            bit_set(row_buf.data(), ctrl_facts[static_cast<std::size_t>(cq)]);

            std::uint64_t* fq = f_row(cq);
            bool changed = false;
            for (int w = 0; w < W; ++w) {
                const std::uint64_t nv = fq[w] | row_buf[static_cast<std::size_t>(w)];
                if (nv != fq[w]) {
                    fq[w] = nv;
                    changed = true;
                }
            }
            if (changed && !in_dirty[static_cast<std::size_t>(cq)]) {
                in_dirty[static_cast<std::size_t>(cq)] = 1;
                dirty_q.push_back(cq);
            }
        };

        std::size_t q_head = 0;
        std::size_t ops_processed = 0;
        while (q_head < dirty_q.size()) {
            const int cp = dirty_q[q_head++];
            in_dirty[static_cast<std::size_t>(cp)] = 0;
            for (int oi : ops_by_cpre[static_cast<std::size_t>(cp)]) {
                if ((++ops_processed & 2047ULL) == 0ULL) {
                    guard.check_periodic();
                    if (budget_exceeded()) return false;
                }
                apply_fwd_op(oi, cp, op_cpost[static_cast<std::size_t>(oi)]);
            }
            const int cf_cp = ctrl_facts[static_cast<std::size_t>(cp)];
            for (int oi : c_agnostic_ops) {
                if ((++ops_processed & 2047ULL) == 0ULL) {
                    guard.check_periodic();
                    if (budget_exceeded()) return false;
                }
                const auto& op = task.operators[static_cast<std::size_t>(oi)];
                if (vec_contains(op.neg_pre, cf_cp)) continue;
                apply_fwd_op(oi, cp, cp);
            }
        }
        return true;
    };

    auto run_bwd_pass = [&](const std::vector<std::uint64_t>& F_in,
                            std::vector<std::uint64_t>& R_out,
                            bool& out_unsolvable) -> bool {
        out_unsolvable = false;
        std::fill(R_out.begin(), R_out.end(), 0ULL);
        auto f_row = [&](int c) noexcept -> const std::uint64_t* {
            return F_in.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
        };
        auto r_row = [&](int c) noexcept -> std::uint64_t* {
            return R_out.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
        };

        dirty_q.clear();
        std::fill(in_dirty.begin(), in_dirty.end(), 0);
        for (int ci = 0; ci < K; ++ci) {
            if (c_goal_idx >= 0 && ci != c_goal_idx) continue;
            const int cf = ctrl_facts[static_cast<std::size_t>(ci)];
            if (vec_contains(task.goal_neg, cf)) continue;
            const std::uint64_t* fc = f_row(ci);
            if (!bit_test(fc, cf)) continue;
            const std::uint64_t* ccc =
                compat_c.data() + static_cast<std::size_t>(ci) * static_cast<std::size_t>(W);
            bool goals_ok = true;
            for (int gf : task.goal_pos) {
                if (!bit_test(fc, gf) || !bit_test(ccc, gf)) {
                    goals_ok = false;
                    break;
                }
            }
            if (!goals_ok) continue;
            std::uint64_t* rc = r_row(ci);
            for (int w = 0; w < W; ++w) {
                rc[w] = fc[w] & ccc[w];
            }
            for (int ng : task.goal_neg) {
                if (ng >= 0 && ng < N) bit_clear(rc, ng);
            }
            for (int gf : task.goal_pos) {
                const int gg = fact_to_grp[static_cast<std::size_t>(gf)];
                if (gg >= 1) {
                    for (const auto& [w, m] : c_gated_grps[static_cast<std::size_t>(gg - 1)].word_masks) {
                        rc[w] &= ~m;
                    }
                    bit_set(rc, gf);
                }
            }
            if (bit_test(rc, cf)) {
                in_dirty[static_cast<std::size_t>(ci)] = 1;
                dirty_q.push_back(ci);
            }
        }

        if (dirty_q.empty()) {
            out_unsolvable = true;
            return true;
        }

        auto apply_bwd_op = [&](int oi, int cp, int cq) {
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            const std::uint64_t* fp = f_row(cp);
            if (!bit_test(fp, ctrl_facts[static_cast<std::size_t>(cp)])) return;
            const std::uint64_t* rq = r_row(cq);
            if (!bit_test(rq, ctrl_facts[static_cast<std::size_t>(cq)])) return;
            for (int a : op.add_effects) {
                if (a >= 0 && a < N && !bit_test(rq, a)) return;
            }
            for (int p : op.pos_pre) {
                if (p < 0 || p >= N) continue;
                if (!bit_test(fp, p)) return;
                if (!vec_contains(op.del_effects, p) && !bit_test(rq, p)) return;
            }

            const std::uint64_t* ccp =
                compat_c.data() + static_cast<std::size_t>(cp) * static_cast<std::size_t>(W);
            for (int w = 0; w < W; ++w) {
                row_buf[static_cast<std::size_t>(w)] = rq[w] & fp[w] & ccp[w];
            }
            for (int a : op.add_effects) {
                if (a < 0 || a >= N) continue;
                const int ga = fact_to_grp[static_cast<std::size_t>(a)];
                if (ga >= 1) {
                    const bool keep_a = bit_test(row_buf.data(), a);
                    for (const auto& [w, m] : c_gated_grps[static_cast<std::size_t>(ga - 1)].word_masks) {
                        row_buf[static_cast<std::size_t>(w)] &= ~m;
                    }
                    if (keep_a) bit_set(row_buf.data(), a);
                }
            }
            for (int p : op.pos_pre) {
                if (p < 0 || p >= N) continue;
                const int gp = fact_to_grp[static_cast<std::size_t>(p)];
                if (gp >= 1) {
                    for (const auto& [w, m] : c_gated_grps[static_cast<std::size_t>(gp - 1)].word_masks) {
                        row_buf[static_cast<std::size_t>(w)] &= ~m;
                    }
                    if (bit_test(fp, p) && bit_test(ccp, p)) bit_set(row_buf.data(), p);
                }
            }
            for (int nf : op.neg_pre) {
                if (nf >= 0 && nf < N) bit_clear(row_buf.data(), nf);
            }
            for (int d : op.del_effects) {
                if (d < 0 || d >= N || vec_contains(op.add_effects, d)) continue;
                if (fact_to_c[static_cast<std::size_t>(d)] >= 0) continue;
                if (!bit_test(fp, d) || !bit_test(ccp, d) || vec_contains(op.neg_pre, d)) continue;
                const int gd = fact_to_grp[static_cast<std::size_t>(d)];
                if (gd >= 1) {
                    bool conflict = false;
                    for (int p : op.pos_pre) {
                        if (p >= 0 && p < N && p != d &&
                            fact_to_grp[static_cast<std::size_t>(p)] == gd) {
                            conflict = true;
                            break;
                        }
                    }
                    if (conflict) continue;
                }
                bit_set(row_buf.data(), d);
            }
            bit_set(row_buf.data(), ctrl_facts[static_cast<std::size_t>(cp)]);

            std::uint64_t* rp = r_row(cp);
            bool changed = false;
            for (int w = 0; w < W; ++w) {
                const std::uint64_t nv = rp[w] | row_buf[static_cast<std::size_t>(w)];
                if (nv != rp[w]) {
                    rp[w] = nv;
                    changed = true;
                }
            }
            if (changed && !in_dirty[static_cast<std::size_t>(cp)]) {
                in_dirty[static_cast<std::size_t>(cp)] = 1;
                dirty_q.push_back(cp);
            }
        };

        std::size_t q_head = 0;
        std::size_t ops_processed = 0;
        while (q_head < dirty_q.size()) {
            const int cq = dirty_q[q_head++];
            in_dirty[static_cast<std::size_t>(cq)] = 0;
            for (int oi : ops_by_cpost[static_cast<std::size_t>(cq)]) {
                if ((++ops_processed & 2047ULL) == 0ULL) {
                    guard.check_periodic();
                    if (budget_exceeded()) return false;
                }
                apply_bwd_op(oi, op_cpre[static_cast<std::size_t>(oi)], cq);
            }
            const int cf_cq = ctrl_facts[static_cast<std::size_t>(cq)];
            for (int oi : c_agnostic_ops) {
                if ((++ops_processed & 2047ULL) == 0ULL) {
                    guard.check_periodic();
                    if (budget_exceeded()) return false;
                }
                const auto& op = task.operators[static_cast<std::size_t>(oi)];
                if (vec_contains(op.neg_pre, cf_cq)) continue;
                apply_bwd_op(oi, cq, cq);
            }
        }

        const std::uint64_t* r0 = r_row(c_init_idx);
        if (!bit_test(r0, ctrl_facts[static_cast<std::size_t>(c_init_idx)])) {
            out_unsolvable = true;
            return true;
        }
        for (int f = 0; f < N; ++f) {
            if (task.initial_state.test(f) && !bit_test(r0, f)) {
                out_unsolvable = true;
                return true;
            }
        }
        return true;
    };

    std::vector<std::uint8_t> op_dead = op_static_dead;
    auto mark_dead_ops = [&](const std::vector<std::uint64_t>& F_in,
                             const std::vector<std::uint64_t>& R_in,
                             bool filter_lists) -> std::size_t {
        auto f_row = [&](int c) noexcept -> const std::uint64_t* {
            return F_in.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
        };
        auto r_row = [&](int c) noexcept -> const std::uint64_t* {
            return R_in.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
        };
        std::size_t newly_dead = 0;
        for (int oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095) == 0) guard.check_periodic();
            if (op_dead[static_cast<std::size_t>(oi)]) continue;
            const auto& op = task.operators[static_cast<std::size_t>(oi)];
            const int cp = op_cpre[static_cast<std::size_t>(oi)];
            bool live = false;
            if (cp >= 0) {
                const int cq = op_cpost[static_cast<std::size_t>(oi)];
                const std::uint64_t* fp = f_row(cp);
                const std::uint64_t* rp = r_row(cp);
                const std::uint64_t* rq = r_row(cq);
                live = bit_test(fp, ctrl_facts[static_cast<std::size_t>(cp)]) &&
                       bit_test(rp, ctrl_facts[static_cast<std::size_t>(cp)]) &&
                       bit_test(rq, ctrl_facts[static_cast<std::size_t>(cq)]);
                for (int p : op.pos_pre) {
                    if (!live) break;
                    if (p < 0 || p >= N) continue;
                    if (!bit_test(fp, p) || !bit_test(rp, p)) live = false;
                    if (live && !vec_contains(op.del_effects, p) && !bit_test(rq, p)) live = false;
                }
                for (int a : op.add_effects) {
                    if (!live) break;
                    if (a >= 0 && a < N && !bit_test(rq, a)) live = false;
                }
            } else {
                for (int ci = 0; ci < K; ++ci) {
                    const int cf = ctrl_facts[static_cast<std::size_t>(ci)];
                    if (vec_contains(op.neg_pre, cf)) continue;
                    const std::uint64_t* fc = f_row(ci);
                    const std::uint64_t* rc = r_row(ci);
                    if (!bit_test(fc, cf) || !bit_test(rc, cf)) continue;
                    bool ok_c = true;
                    for (int p : op.pos_pre) {
                        if (p >= 0 && p < N && (!bit_test(fc, p) || !bit_test(rc, p))) {
                            ok_c = false;
                            break;
                        }
                    }
                    for (int a : op.add_effects) {
                        if (!ok_c) break;
                        if (a >= 0 && a < N && !bit_test(rc, a)) ok_c = false;
                    }
                    if (ok_c) {
                        live = true;
                        break;
                    }
                }
            }
            if (!live) {
                op_dead[static_cast<std::size_t>(oi)] = 1;
                ++newly_dead;
            }
        }
        if (filter_lists && newly_dead > 0ULL) {
            auto filter_vec = [&](std::vector<int>& vec) {
                std::size_t wr = 0;
                for (std::size_t i = 0; i < vec.size(); ++i) {
                    if (!op_dead[static_cast<std::size_t>(vec[i])]) vec[wr++] = vec[i];
                }
                vec.resize(wr);
            };
            for (int ci = 0; ci < K; ++ci) {
                filter_vec(ops_by_cpre[static_cast<std::size_t>(ci)]);
                filter_vec(ops_by_cpost[static_cast<std::size_t>(ci)]);
            }
            filter_vec(c_agnostic_ops);
        }
        return newly_dead;
    };

    // Pass 0 (required; abort cleanly on timeout).
    bool unsolvable = false;
    if (!run_fwd_pass(F)) return res;
    if (!run_bwd_pass(F, R, unsolvable)) return res;
    if (unsolvable) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }
    std::size_t newly_dead = mark_dead_ops(F, R, use_v30_h2);

    // Passes 1..3 (v30 iterative F <-> R fixpoint on surviving operators).
    if (use_v30_h2 && newly_dead > 0ULL && elapsed_sec() < time_budget_sec * 0.78) {
        const std::size_t extra_bytes = 2ULL * mat_words * sizeof(std::uint64_t);
        bool extra_mem_ok = (mat_bytes + extra_bytes <= (64ULL << 20));
        if (extra_mem_ok && guard.memory_limit_mb() > 0) {
            const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
            const std::size_t cur_mem =
                std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
            if (cur_mem + extra_bytes + (32ULL << 20) >= limit_bytes) {
                extra_mem_ok = false;
            }
        }
        if (extra_mem_ok) {
            std::vector<std::uint64_t> F_next(mat_words, 0ULL);
            std::vector<std::uint64_t> R_next(mat_words, 0ULL);
            for (int iter = 1; iter < 4; ++iter) {
                if (newly_dead == 0ULL || elapsed_sec() >= time_budget_sec * 0.78) break;
                if (!run_fwd_pass(F_next)) break;
                if (!run_bwd_pass(F_next, R_next, unsolvable)) break;
                if (unsolvable) {
                    res.computed = true;
                    res.proved_unsolvable = true;
                    return res;
                }
                F.swap(F_next);
                R.swap(R_next);
                newly_dead = mark_dead_ops(F, R, iter < 3);
            }
        }
    }

    auto f_row = [&](int c) noexcept -> const std::uint64_t* {
        return F.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
    };
    auto r_row = [&](int c) noexcept -> const std::uint64_t* {
        return R.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(W);
    };

    // 8. Prune dead operators (and under use_v30_h2, compact unreachable facts & emit
    //    non-truncating post-compaction control-pivoted oracle).
    std::vector<int> old_to_new_fact(static_cast<std::size_t>(N), -1);
    std::vector<int> new_to_old_fact;
    new_to_old_fact.reserve(static_cast<std::size_t>(N));
    if (use_v30_h2) {
        std::vector<std::uint64_t> alive_words(static_cast<std::size_t>(W), 0ULL);
        for (int ci = 0; ci < K; ++ci) {
            const std::uint64_t* fc = f_row(ci);
            const std::uint64_t* rc = r_row(ci);
            for (int w = 0; w < W; ++w) {
                alive_words[static_cast<std::size_t>(w)] |= (fc[w] & rc[w]);
            }
        }
        for (int f = 0; f < N; ++f) {
            if (((alive_words[static_cast<std::size_t>(f >> 6)] >> (f & 63)) & 1ULL) != 0ULL) {
                old_to_new_fact[static_cast<std::size_t>(f)] =
                    static_cast<int>(new_to_old_fact.size());
                new_to_old_fact.push_back(f);
            }
        }
    } else {
        for (int f = 0; f < N; ++f) {
            old_to_new_fact[static_cast<std::size_t>(f)] = f;
            new_to_old_fact.push_back(f);
        }
    }
    const int new_N = static_cast<int>(new_to_old_fact.size());

    std::vector<int> dead_end_units;
    std::vector<std::pair<int, int>> dead_end_pairs;
    constexpr std::size_t kMaxDeadEndPairs = 250000ULL;
    constexpr int kMaxPairsPerCtrl = 2048;

    for (int ci = 0; ci < K; ++ci) {
        const int old_cf = ctrl_facts[static_cast<std::size_t>(ci)];
        const int new_cf = old_to_new_fact[static_cast<std::size_t>(old_cf)];
        const std::uint64_t* fc = f_row(ci);
        const std::uint64_t* rc = r_row(ci);
        if (!bit_test(fc, old_cf)) continue;
        if (!bit_test(rc, old_cf)) {
            if (new_cf >= 0) {
                dead_end_units.push_back(new_cf);
                if (use_v30_h2) res.ctrl_dead_facts.push_back(new_cf);
            }
            continue;
        }
        if (new_cf < 0) continue;

        std::vector<int> forb_list;
        int emitted_c = 0;
        for (int w = 0; w < W; ++w) {
            std::uint64_t diff = fc[w] & ~rc[w];
            while (diff != 0ULL) {
                const int b = std::countr_zero(diff);
                diff &= (diff - 1ULL);
                const int old_f = (w << 6) + b;
                if (old_f >= N || old_f == old_cf) continue;
                const int new_f = old_to_new_fact[static_cast<std::size_t>(old_f)];
                if (new_f < 0 || new_f == new_cf) continue;
                if (use_v30_h2) {
                    forb_list.push_back(new_f);
                }
                if (dead_end_pairs.size() < kMaxDeadEndPairs && emitted_c < kMaxPairsPerCtrl) {
                    dead_end_pairs.emplace_back(new_cf, new_f);
                    ++emitted_c;
                }
            }
        }
        if (use_v30_h2) {
            res.ctrl_pivot_facts.push_back(new_cf);
            res.ctrl_forbidden_facts.push_back(std::move(forb_list));
        }
    }

    std::size_t new_num_ops = 0;
    for (int oi = 0; oi < num_ops; ++oi) {
        if (!op_dead[static_cast<std::size_t>(oi)]) ++new_num_ops;
    }

    if (new_N < N || new_num_ops < num_ops_sz || task.num_facts != N) {
        auto remap_vec = [&](std::vector<int>& vec) {
            std::size_t wr = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int f = vec[i];
                if (f >= 0 && f < N) {
                    const int nf = old_to_new_fact[static_cast<std::size_t>(f)];
                    if (nf >= 0) vec[wr++] = nf;
                }
            }
            vec.resize(wr);
        };

        if (new_N < N) {
            if (task.fact_names.size() >= static_cast<std::size_t>(N)) {
                std::vector<std::string> new_fact_names(static_cast<std::size_t>(new_N));
                for (int ni = 0; ni < new_N; ++ni) {
                    new_fact_names[static_cast<std::size_t>(ni)] = std::move(
                        task.fact_names[static_cast<std::size_t>(new_to_old_fact[static_cast<std::size_t>(ni)])]);
                }
                task.fact_names = std::move(new_fact_names);
            }
            WorkingState new_init(new_N);
            for (int ni = 0; ni < new_N; ++ni) {
                if (task.initial_state.test(new_to_old_fact[static_cast<std::size_t>(ni)])) {
                    new_init.set(ni);
                }
            }
            task.initial_state = std::move(new_init);
            remap_vec(task.goal_pos);
            remap_vec(task.goal_neg);
            task.num_base_facts = new_N;
            task.num_facts = new_N;
        } else if (task.num_facts != N) {
            task.num_facts = N;
        }

        std::vector<GroundOperator> kept_ops;
        kept_ops.reserve(new_num_ops);
        for (int oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095) == 0) guard.check_periodic();
            if (op_dead[static_cast<std::size_t>(oi)]) continue;
            GroundOperator op = std::move(task.operators[static_cast<std::size_t>(oi)]);
            if (new_N < N) {
                remap_vec(op.pos_pre);
                remap_vec(op.neg_pre);
                remap_vec(op.add_effects);
                remap_vec(op.del_effects);
            }
            kept_ops.push_back(std::move(op));
        }
        task.operators = std::move(kept_ops);
    }

    auto emit_remapped_grp = [&](const std::vector<int>& grp_facts) {
        std::vector<int> mg;
        mg.reserve(grp_facts.size());
        for (int old_f : grp_facts) {
            if (old_f >= 0 && old_f < N) {
                const int nf = old_to_new_fact[static_cast<std::size_t>(old_f)];
                if (nf >= 0) mg.push_back(nf);
            }
        }
        if (mg.size() >= 2ULL) {
            res.mutex_groups.push_back(std::move(mg));
        }
    };
    res.mutex_groups.reserve(1ULL + c_gated_grps.size());
    emit_remapped_grp(ctrl_facts);
    for (const auto& grp : c_gated_grps) {
        emit_remapped_grp(grp.facts);
    }

    res.computed = true;
    res.proved_unsolvable = false;
    res.reachable_fact.assign(static_cast<std::size_t>(new_N), true);
    res.reachable_op.assign(task.operators.size(), true);
    res.dead_end_units = std::move(dead_end_units);
    res.dead_end_pairs = std::move(dead_end_pairs);
    return res;
}

// v30_h2: Core-Projected Non-CE Forward h^2 Pruning.
// For large CE tasks where full O(N^2) h^2 bails out (ops > 160k up to 550k, N <= 32768,
// or CE-pair bailout), projects onto the exact non-CE-modified core fact set S
// (16 <= |S| <= 4096, 2 * |S| <= N), runs exact bit-parallel forward h^2 on the
// deduplicated projected pure-STRIPS abstraction, prunes provably unreachable ops/CEs
// (or proves unsolvability soundly), runs one O(|O|+|CE|) full-task forward reachability
// pass to drop newly unreachable CE-facts, and compacts the Task cleanly.
H2Result run_projected_non_ce_fwd_h2(Task& task,
                                     ResourceGuard& guard,
                                     double time_budget_sec) {
    guard.check_periodic();
    H2Result res;

    const int N = task.num_base_facts;
    const std::size_t num_ops_sz = task.operators.size();
    if (task.has_axioms() || task.has_extra_conds() || !task.has_conditional_effects() ||
        N <= 0 || N > 32768 || num_ops_sz == 0ULL || num_ops_sz > 550000ULL ||
        time_budget_sec <= 0.0) {
        return res;
    }

    const auto t_start = std::chrono::steady_clock::now();
    auto elapsed_sec = [&]() -> double {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t_start).count();
    };
    auto budget_exceeded = [&]() -> bool {
        return elapsed_sec() >= time_budget_sec;
    };

    const int num_ops = static_cast<int>(num_ops_sz);

    // 1. Identify active non-CE-modified base facts S (excluding unmodified constant facts).
    std::vector<std::uint8_t> ce_mod(static_cast<std::size_t>(N), 0);
    std::vector<std::uint8_t> uncond_mod(static_cast<std::size_t>(N), 0);
    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
        for (int f : op.add_effects) {
            if (f >= 0 && f < N) uncond_mod[static_cast<std::size_t>(f)] = 1;
        }
        for (int f : op.del_effects) {
            if (f >= 0 && f < N) uncond_mod[static_cast<std::size_t>(f)] = 1;
        }
        for (const CondEffect& ce : op.cond_effects) {
            for (int f : ce.adds) {
                if (f >= 0 && f < N) ce_mod[static_cast<std::size_t>(f)] = 1;
            }
            for (int f : ce.dels) {
                if (f >= 0 && f < N) ce_mod[static_cast<std::size_t>(f)] = 1;
            }
        }
    }
    auto is_const = [&](int f) noexcept -> bool {
        return f >= 0 && f < N &&
               !ce_mod[static_cast<std::size_t>(f)] &&
               !uncond_mod[static_cast<std::size_t>(f)];
    };

    std::vector<int> s_facts;
    std::vector<int> old_to_proj(static_cast<std::size_t>(N), -1);
    s_facts.reserve(4096);
    for (int f = 0; f < N; ++f) {
        if (!ce_mod[static_cast<std::size_t>(f)] && uncond_mod[static_cast<std::size_t>(f)]) {
            old_to_proj[static_cast<std::size_t>(f)] = static_cast<int>(s_facts.size());
            s_facts.push_back(f);
        }
    }
    const int NS = static_cast<int>(s_facts.size());
    if (NS < 16 || NS > 4096 || 2 * NS > N) {
        return res;
    }

    // 2. Check global goal sanity (including direct evaluation of constant literals)
    //    and build projected goal literals.
    for (int gf : task.goal_pos) {
        if (gf < 0 || gf >= N || (is_const(gf) && !task.initial_state.test(gf))) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }
        for (int gn : task.goal_neg) {
            if (gn == gf) {
                res.computed = true;
                res.proved_unsolvable = true;
                return res;
            }
        }
    }
    for (int gn : task.goal_neg) {
        if (gn >= 0 && gn < N && is_const(gn) && task.initial_state.test(gn)) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }
    }
    std::vector<int> goal_lits_s;
    goal_lits_s.reserve(task.goal_pos.size() + task.goal_neg.size());
    for (int gf : task.goal_pos) {
        const int pf = old_to_proj[static_cast<std::size_t>(gf)];
        if (pf >= 0) goal_lits_s.push_back(pf);
    }
    for (int gn : task.goal_neg) {
        if (gn >= 0 && gn < N) {
            const int pf = old_to_proj[static_cast<std::size_t>(gn)];
            if (pf >= 0) goal_lits_s.push_back(pf + NS);
        }
    }
    if (!normalize_lits_check_consistent(goal_lits_s, NS)) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }

    // 3. Deduplicate effectful projected STRIPS operators onto S.
    const int L = 2 * NS;
    const int W = (L + 63) / 64;
    const std::size_t mat_bytes =
        static_cast<std::size_t>(L) * static_cast<std::size_t>(W) * sizeof(std::uint64_t);
    if (mat_bytes > (32ULL << 20)) return res;
    if (guard.memory_limit_mb() > 0) {
        const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
        const std::size_t cur_mem =
            std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
        if (cur_mem + mat_bytes + (32ULL << 20) >= limit_bytes) return res;
    }

    struct ProjOpKey {
        std::vector<int> pre;
        std::vector<int> effs;
        std::vector<int> dels;
        bool operator==(const ProjOpKey& o) const noexcept = default;
    };
    struct ProjOpKeyHash {
        std::size_t operator()(const ProjOpKey& k) const noexcept {
            auto mix = [](std::uint64_t h, int v) noexcept -> std::uint64_t {
                std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(v));
                x += 0x9e3779b97f4a7c15ULL;
                x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
                x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
                x ^= (x >> 31);
                return h ^ (x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2));
            };
            std::uint64_t h = 0x243f6a8885a308d3ULL;
            for (int x : k.pre) h = mix(h, x);
            h ^= 0x1111111111111111ULL;
            for (int x : k.effs) h = mix(h, x);
            h ^= 0x2222222222222222ULL;
            for (int x : k.dels) h = mix(h, x);
            return static_cast<std::size_t>(h);
        }
    };

    std::vector<std::uint8_t> op_inconsistent(num_ops_sz, 0);
    std::unordered_map<ProjOpKey, int, ProjOpKeyHash> proj_dedup;
    proj_dedup.reserve(std::min<std::size_t>(num_ops_sz, 65536ULL) * 2ULL + 16ULL);

    std::vector<std::uint32_t> pre_off(1, 0);
    std::vector<int> pre_data;
    std::vector<std::uint32_t> eff_off(1, 0);
    std::vector<int> eff_data;
    std::vector<std::uint32_t> del_off(1, 0);
    std::vector<int> del_data;
    std::vector<int> empty_pre_ops;

    std::vector<int> tmp_pos;
    std::vector<int> tmp_neg;
    std::vector<int> tmp_adds;
    std::vector<int> tmp_dels;
    ProjOpKey key_buf;

    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
        tmp_pos.clear();
        tmp_neg.clear();
        bool bad = false;
        for (int f : op.pos_pre) {
            if (f < 0 || f >= N || (is_const(f) && !task.initial_state.test(f))) {
                bad = true;
                break;
            }
            tmp_pos.push_back(f);
        }
        if (!bad && !op.neg_pre.empty()) {
            std::sort(tmp_pos.begin(), tmp_pos.end());
            for (int f : op.neg_pre) {
                if (f >= 0 && f < N &&
                    ((is_const(f) && task.initial_state.test(f)) ||
                     std::binary_search(tmp_pos.begin(), tmp_pos.end(), f))) {
                    bad = true;
                    break;
                }
            }
        }
        if (bad) {
            op_inconsistent[static_cast<std::size_t>(oi)] = 1;
            continue;
        }

        tmp_adds.clear();
        for (int f : op.add_effects) {
            if (f >= 0 && f < N) {
                const int pf = old_to_proj[static_cast<std::size_t>(f)];
                if (pf >= 0) tmp_adds.push_back(pf);
            }
        }
        std::sort(tmp_adds.begin(), tmp_adds.end());
        tmp_adds.erase(std::unique(tmp_adds.begin(), tmp_adds.end()), tmp_adds.end());

        tmp_dels.clear();
        for (int f : op.del_effects) {
            if (f >= 0 && f < N) {
                const int pf = old_to_proj[static_cast<std::size_t>(f)];
                if (pf >= 0 && !std::binary_search(tmp_adds.begin(), tmp_adds.end(), pf)) {
                    tmp_dels.push_back(pf);
                }
            }
        }
        std::sort(tmp_dels.begin(), tmp_dels.end());
        tmp_dels.erase(std::unique(tmp_dels.begin(), tmp_dels.end()), tmp_dels.end());

        if (tmp_adds.empty() && tmp_dels.empty()) {
            continue; // No effect on S -> cannot expand fwd_reach on S
        }

        key_buf.pre.clear();
        for (int f : op.pos_pre) {
            const int pf = old_to_proj[static_cast<std::size_t>(f)];
            if (pf >= 0) key_buf.pre.push_back(pf);
        }
        for (int f : op.neg_pre) {
            if (f >= 0 && f < N) {
                const int pf = old_to_proj[static_cast<std::size_t>(f)];
                if (pf >= 0) key_buf.pre.push_back(pf + NS);
            }
        }
        if (!normalize_lits_check_consistent(key_buf.pre, NS)) {
            op_inconsistent[static_cast<std::size_t>(oi)] = 1;
            continue;
        }

        key_buf.effs.clear();
        key_buf.dels.clear();
        for (int pf : tmp_adds) {
            key_buf.effs.push_back(pf);
            key_buf.dels.push_back(pf + NS);
        }
        for (int pf : tmp_dels) {
            key_buf.effs.push_back(pf + NS);
            key_buf.dels.push_back(pf);
        }
        std::sort(key_buf.effs.begin(), key_buf.effs.end());
        std::sort(key_buf.dels.begin(), key_buf.dels.end());

        auto [it, inserted] = proj_dedup.emplace(key_buf, static_cast<int>(proj_dedup.size()));
        if (inserted) {
            const int pop_id = it->second;
            if (key_buf.pre.empty()) empty_pre_ops.push_back(pop_id);
            pre_data.insert(pre_data.end(), key_buf.pre.begin(), key_buf.pre.end());
            pre_off.push_back(static_cast<std::uint32_t>(pre_data.size()));
            eff_data.insert(eff_data.end(), key_buf.effs.begin(), key_buf.effs.end());
            eff_off.push_back(static_cast<std::uint32_t>(eff_data.size()));
            del_data.insert(del_data.end(), key_buf.dels.begin(), key_buf.dels.end());
            del_off.push_back(static_cast<std::uint32_t>(del_data.size()));
        }
    }
    decltype(proj_dedup)().swap(proj_dedup);

    const int num_proj_ops = static_cast<int>(pre_off.size()) - 1;

    // 4. Build CSR lit -> proj_ops and run exact bit-parallel forward-only h^2 on S.
    std::vector<std::uint32_t> lit_op_off(static_cast<std::size_t>(L) + 1ULL, 0);
    for (int l : pre_data) ++lit_op_off[static_cast<std::size_t>(l + 1)];
    for (int l = 0; l < L; ++l) {
        lit_op_off[static_cast<std::size_t>(l + 1)] += lit_op_off[static_cast<std::size_t>(l)];
    }
    std::vector<int> lit_op_data(lit_op_off.back(), 0);
    {
        std::vector<std::uint32_t> cur = lit_op_off;
        for (int pop = 0; pop < num_proj_ops; ++pop) {
            const std::uint32_t pb = pre_off[static_cast<std::size_t>(pop)];
            const std::uint32_t pe = pre_off[static_cast<std::size_t>(pop + 1)];
            for (std::uint32_t i = pb; i < pe; ++i) {
                lit_op_data[cur[static_cast<std::size_t>(pre_data[i])]++] = pop;
            }
        }
    }

    BitMatrix fwd(L, W);
    std::vector<std::uint64_t> fwd_diag(static_cast<std::size_t>(W), 0ULL);
    DirtyTracker dt;
    dt.init(L, W);
    DirtyTileTracker tiles;
    tiles.init(L, W);
    const int WW = dt.WW;

    std::vector<int> init_lits;
    init_lits.reserve(static_cast<std::size_t>(NS));
    std::vector<std::uint64_t> init_mask(static_cast<std::size_t>(W), 0ULL);
    for (int pf = 0; pf < NS; ++pf) {
        const int l = task.initial_state.test(s_facts[static_cast<std::size_t>(pf)]) ? pf : (pf + NS);
        init_lits.push_back(l);
        init_mask[static_cast<std::size_t>(l >> 6)] |= (1ULL << (l & 63));
    }
    for (int l : init_lits) {
        std::memcpy(fwd.row(l), init_mask.data(), static_cast<std::size_t>(W) * sizeof(std::uint64_t));
        dt.mark_cur_lit_only(l);
        fwd_diag[static_cast<std::size_t>(l >> 6)] |= (1ULL << (l & 63));
        dt.cur_diag_dirty = true;
    }

    std::vector<std::uint8_t> pop_queued(static_cast<std::size_t>(num_proj_ops), 0);
    std::vector<std::uint8_t> pop_active(static_cast<std::size_t>(num_proj_ops), 0);
    std::vector<int> dirty_pops;
    dirty_pops.reserve(static_cast<std::size_t>(num_proj_ops));
    std::vector<std::uint64_t> valid_m(static_cast<std::size_t>(W), 0ULL);
    std::vector<std::uint64_t> op_wm(static_cast<std::size_t>(WW), 0ULL);

    while (true) {
        dirty_pops.clear();
        if (dt.cur_diag_dirty) {
            for (int pop : empty_pre_ops) {
                if (!pop_queued[static_cast<std::size_t>(pop)]) {
                    pop_queued[static_cast<std::size_t>(pop)] = 1;
                    dirty_pops.push_back(pop);
                }
            }
        }
        for (int l : dt.cur_lits) {
            const std::uint32_t lb = lit_op_off[static_cast<std::size_t>(l)];
            const std::uint32_t le = lit_op_off[static_cast<std::size_t>(l + 1)];
            for (std::uint32_t i = lb; i < le; ++i) {
                const int pop = lit_op_data[i];
                if (!pop_queued[static_cast<std::size_t>(pop)]) {
                    pop_queued[static_cast<std::size_t>(pop)] = 1;
                    dirty_pops.push_back(pop);
                }
            }
        }
        if (dirty_pops.empty()) break;
        for (int pop : dirty_pops) pop_queued[static_cast<std::size_t>(pop)] = 0;

        for (std::size_t di = 0; di < dirty_pops.size(); ++di) {
            if ((di & 63ULL) == 0ULL) {
                guard.check_periodic();
                if (budget_exceeded()) return res; // Unconverged -> abort cleanly without mutating task
                if (tiles.needs_flush()) tiles.symmetrize_and_clear(fwd, dt);
            }
            const int pop = dirty_pops[di];
            const std::uint32_t pb = pre_off[static_cast<std::size_t>(pop)];
            const std::uint32_t pe = pre_off[static_cast<std::size_t>(pop + 1)];
            const int* pre_ptr = pre_data.data() + pb;
            const std::size_t pre_n = static_cast<std::size_t>(pe - pb);

            const bool first_fire = !pop_active[static_cast<std::size_t>(pop)];
            if (first_fire) {
                if (!fwd.is_clique(pre_ptr, pre_n)) continue;
                pop_active[static_cast<std::size_t>(pop)] = 1;
            }

            const std::uint32_t eb = eff_off[static_cast<std::size_t>(pop)];
            const std::uint32_t ee = eff_off[static_cast<std::size_t>(pop + 1)];
            const int* eff_ptr = eff_data.data() + eb;
            const std::size_t eff_n = static_cast<std::size_t>(ee - eb);
            const std::uint32_t db = del_off[static_cast<std::size_t>(pop)];
            const std::uint32_t de = del_off[static_cast<std::size_t>(pop + 1)];
            const int* del_ptr = del_data.data() + db;
            const std::size_t del_n = static_cast<std::size_t>(de - db);

            if (first_fire) {
                for (std::size_t ei = 0; ei < eff_n; ++ei) {
                    const int e1 = eff_ptr[ei];
                    for (std::size_t ej = ei; ej < eff_n; ++ej) {
                        mark_pair_reachable(fwd, e1, eff_ptr[ej], fwd_diag, dt);
                    }
                }
                if (pre_n == 0ULL) {
                    std::memcpy(valid_m.data(), fwd_diag.data(),
                                static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                } else {
                    std::memcpy(valid_m.data(), fwd.row(pre_ptr[0]),
                                static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                    for (std::size_t pi = 1; pi < pre_n; ++pi) {
                        const std::uint64_t* rp = fwd.row(pre_ptr[pi]);
                        for (int w = 0; w < W; ++w) valid_m[static_cast<std::size_t>(w)] &= rp[w];
                    }
                }
                for (std::size_t k = 0; k < del_n; ++k) {
                    const int dl = del_ptr[k];
                    valid_m[static_cast<std::size_t>(dl >> 6)] &= ~(1ULL << (dl & 63));
                }
                for (std::size_t ei = 0; ei < eff_n; ++ei) {
                    const int e = eff_ptr[ei];
                    for (int w = 0; w < W; ++w) {
                        const std::uint64_t val = valid_m[static_cast<std::size_t>(w)];
                        if (val != 0ULL) or_word_deferred(fwd, e, w, val, fwd_diag, dt, tiles);
                    }
                }
            } else {
                std::fill(op_wm.begin(), op_wm.end(), 0ULL);
                if (pre_n == 0ULL) {
                    if (dt.cur_diag_dirty) {
                        for (int ww = 0; ww < WW; ++ww) {
                            op_wm[static_cast<std::size_t>(ww)] =
                                dt.cur_diag_dw[static_cast<std::size_t>(ww)];
                        }
                    }
                } else {
                    for (std::size_t pi = 0; pi < pre_n; ++pi) {
                        const int p = pre_ptr[pi];
                        if (!dt.cur_d[static_cast<std::size_t>(p)]) continue;
                        const std::uint64_t* pdw =
                            dt.cur_dw.data() + static_cast<std::size_t>(p) * static_cast<std::size_t>(WW);
                        for (int ww = 0; ww < WW; ++ww) {
                            op_wm[static_cast<std::size_t>(ww)] |= pdw[ww];
                        }
                    }
                }
                for (int ww = 0; ww < WW; ++ww) {
                    std::uint64_t wm = op_wm[static_cast<std::size_t>(ww)];
                    while (wm != 0ULL) {
                        const int w = (ww << 6) + std::countr_zero(wm);
                        wm &= (wm - 1ULL);
                        std::uint64_t val =
                            (pre_n == 0ULL) ? fwd_diag[static_cast<std::size_t>(w)]
                                            : fwd.row(pre_ptr[0])[w];
                        for (std::size_t pi = 1; pi < pre_n && val != 0ULL; ++pi) {
                            val &= fwd.row(pre_ptr[pi])[w];
                        }
                        if (val == 0ULL) continue;
                        for (std::size_t k = 0; k < del_n; ++k) {
                            const int dl = del_ptr[k];
                            if ((dl >> 6) == w) val &= ~(1ULL << (dl & 63));
                        }
                        if (val == 0ULL) continue;
                        for (std::size_t ei = 0; ei < eff_n; ++ei) {
                            or_word_deferred(fwd, eff_ptr[ei], w, val, fwd_diag, dt, tiles);
                        }
                    }
                }
            }
        }
        tiles.symmetrize_and_clear(fwd, dt);
        dt.advance_round();
    }

    // 5. Sound goal unsolvability check on S.
    if (!fwd.is_clique(goal_lits_s)) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }

    // 6. Filter original operators and their CEs against converged fwd on S.
    // Audit [M3]: pre-count total CEs and CE condition literals and verify both the
    // 2M CE cap and memory headroom before allocating Step 6/7 CSR arrays.
    std::uint64_t total_ces_u64 = 0ULL;
    std::uint64_t total_op_pos_lits = 0ULL;
    std::uint64_t total_ce_cond_lits = 0ULL;
    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return H2Result{};
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
        total_op_pos_lits += static_cast<std::uint64_t>(op.pos_pre.size());
        total_ces_u64 += static_cast<std::uint64_t>(op.cond_effects.size());
        if (total_ces_u64 > 2000000ULL) {
            return H2Result{};
        }
        for (const CondEffect& ce : op.cond_effects) {
            total_ce_cond_lits += static_cast<std::uint64_t>(ce.pos_cond.size());
        }
    }
    if (total_op_pos_lits > (1ULL << 27) || total_ce_cond_lits > (1ULL << 27)) {
        return H2Result{};
    }
    {
        const std::uint64_t est_bytes =
            static_cast<std::uint64_t>(num_ops_sz) * 10ULL +
            total_ces_u64 * 10ULL +
            static_cast<std::uint64_t>(N + 1) * 24ULL +
            (total_op_pos_lits + total_ce_cond_lits) * static_cast<std::uint64_t>(sizeof(int));
        if (guard.memory_limit_mb() > 0) {
            const std::uint64_t limit_bytes =
                static_cast<std::uint64_t>(guard.memory_limit_mb()) * 1024ULL * 1024ULL;
            const std::uint64_t cur_mem = static_cast<std::uint64_t>(
                std::max(guard.current_vsize_bytes(), guard.current_rss_bytes()));
            const std::uint64_t safe_budget = (limit_bytes * 7ULL) / 10ULL;
            if (cur_mem >= safe_budget || est_bytes > safe_budget - cur_mem) {
                return H2Result{};
            }
        }
    }

    const std::size_t total_ces = static_cast<std::size_t>(total_ces_u64);
    std::vector<std::uint8_t> op_alive(num_ops_sz, 0);
    std::vector<std::uint32_t> op_ce_off(num_ops_sz + 1ULL, 0);
    {
        std::size_t cur_ce = 0;
        for (int oi = 0; oi < num_ops; ++oi) {
            op_ce_off[static_cast<std::size_t>(oi)] = static_cast<std::uint32_t>(cur_ce);
            cur_ce += task.operators[static_cast<std::size_t>(oi)].cond_effects.size();
        }
        op_ce_off[num_ops_sz] = static_cast<std::uint32_t>(cur_ce);
    }
    std::vector<std::uint8_t> ce_alive(total_ces, 0);

    std::vector<int> pre_s_buf;
    std::vector<int> ce_s_buf;
    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        if (op_inconsistent[static_cast<std::size_t>(oi)]) continue;
        const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
        pre_s_buf.clear();
        for (int f : op.pos_pre) {
            const int pf = old_to_proj[static_cast<std::size_t>(f)];
            if (pf >= 0) pre_s_buf.push_back(pf);
        }
        for (int f : op.neg_pre) {
            if (f >= 0 && f < N) {
                const int pf = old_to_proj[static_cast<std::size_t>(f)];
                if (pf >= 0) pre_s_buf.push_back(pf + NS);
            }
        }
        if (!normalize_lits_check_consistent(pre_s_buf, NS) || !fwd.is_clique(pre_s_buf)) {
            continue;
        }
        op_alive[static_cast<std::size_t>(oi)] = 1;

        if (!op.cond_effects.empty()) {
            tmp_pos.assign(op.pos_pre.begin(), op.pos_pre.end());
            std::sort(tmp_pos.begin(), tmp_pos.end());
            tmp_neg.clear();
            for (int f : op.neg_pre) if (f >= 0 && f < N) tmp_neg.push_back(f);
            std::sort(tmp_neg.begin(), tmp_neg.end());

            const std::uint32_t base_ce = op_ce_off[static_cast<std::size_t>(oi)];
            for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                if (ci > 0ULL && (ci & 4095ULL) == 0ULL) {
                    guard.check_periodic();
                    if (budget_exceeded()) return H2Result{};
                }
                const CondEffect& ce = op.cond_effects[ci];
                bool ce_bad = false;
                for (int f : ce.pos_cond) {
                    if (f < 0 || f >= N ||
                        (is_const(f) && !task.initial_state.test(f)) ||
                        std::binary_search(tmp_neg.begin(), tmp_neg.end(), f)) {
                        ce_bad = true;
                        break;
                    }
                }
                if (!ce_bad) {
                    for (int f : ce.neg_cond) {
                        if (f >= 0 && f < N &&
                            ((is_const(f) && task.initial_state.test(f)) ||
                             std::binary_search(tmp_pos.begin(), tmp_pos.end(), f) ||
                             std::find(ce.pos_cond.begin(), ce.pos_cond.end(), f) != ce.pos_cond.end())) {
                            ce_bad = true;
                            break;
                        }
                    }
                }
                if (ce_bad) continue;
                ce_s_buf = pre_s_buf;
                for (int f : ce.pos_cond) {
                    const int pf = old_to_proj[static_cast<std::size_t>(f)];
                    if (pf >= 0) ce_s_buf.push_back(pf);
                }
                for (int f : ce.neg_cond) {
                    if (f >= 0 && f < N) {
                        const int pf = old_to_proj[static_cast<std::size_t>(f)];
                        if (pf >= 0) ce_s_buf.push_back(pf + NS);
                    }
                }
                if (!normalize_lits_check_consistent(ce_s_buf, NS) || !fwd.is_clique(ce_s_buf)) {
                    continue;
                }
                ce_alive[static_cast<std::size_t>(base_ce + ci)] = 1;
            }
        }
    }

    // 7. Single O(|O| + |CE|) forward reachability fixpoint over the FULL task (including CEs!)
    //    using only surviving operators and CEs to drop newly unreachable CE-facts cleanly.
    std::vector<int> op_rem(num_ops_sz, 0);
    std::vector<int> ce_rem(total_ces, 0);
    std::vector<int> ce_owner(total_ces, -1);
    std::vector<std::uint32_t> f_op_off(static_cast<std::size_t>(N) + 1ULL, 0);
    std::vector<std::uint32_t> f_ce_off(static_cast<std::size_t>(N) + 1ULL, 0);

    std::vector<int> uniq_buf;
    for (int oi = 0; oi < num_ops; ++oi) {
        if ((oi & 4095) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        if (!op_alive[static_cast<std::size_t>(oi)]) continue;
        const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
        uniq_buf.assign(op.pos_pre.begin(), op.pos_pre.end());
        std::sort(uniq_buf.begin(), uniq_buf.end());
        uniq_buf.erase(std::unique(uniq_buf.begin(), uniq_buf.end()), uniq_buf.end());
        op_rem[static_cast<std::size_t>(oi)] = static_cast<int>(uniq_buf.size());
        for (int f : uniq_buf) ++f_op_off[static_cast<std::size_t>(f) + 1ULL];

        const std::uint32_t base_ce = op_ce_off[static_cast<std::size_t>(oi)];
        for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
            const std::size_t gci = static_cast<std::size_t>(base_ce + ci);
            if (!ce_alive[gci]) continue;
            ce_owner[gci] = oi;
            const CondEffect& ce = op.cond_effects[ci];
            uniq_buf.assign(ce.pos_cond.begin(), ce.pos_cond.end());
            std::sort(uniq_buf.begin(), uniq_buf.end());
            uniq_buf.erase(std::unique(uniq_buf.begin(), uniq_buf.end()), uniq_buf.end());
            ce_rem[gci] = static_cast<int>(uniq_buf.size());
            for (int f : uniq_buf) ++f_ce_off[static_cast<std::size_t>(f) + 1ULL];
        }
    }
    for (int f = 0; f < N; ++f) {
        f_op_off[static_cast<std::size_t>(f + 1)] += f_op_off[static_cast<std::size_t>(f)];
        f_ce_off[static_cast<std::size_t>(f + 1)] += f_ce_off[static_cast<std::size_t>(f)];
    }
    std::vector<int> f_op_dat(f_op_off.back(), 0);
    std::vector<int> f_ce_dat(f_ce_off.back(), 0);
    {
        std::vector<std::uint32_t> o_cur = f_op_off;
        std::vector<std::uint32_t> c_cur = f_ce_off;
        for (int oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095) == 0) {
                guard.check_periodic();
                if (budget_exceeded()) return res;
            }
            if (!op_alive[static_cast<std::size_t>(oi)]) continue;
            const GroundOperator& op = task.operators[static_cast<std::size_t>(oi)];
            uniq_buf.assign(op.pos_pre.begin(), op.pos_pre.end());
            std::sort(uniq_buf.begin(), uniq_buf.end());
            uniq_buf.erase(std::unique(uniq_buf.begin(), uniq_buf.end()), uniq_buf.end());
            for (int f : uniq_buf) f_op_dat[o_cur[static_cast<std::size_t>(f)]++] = oi;

            const std::uint32_t base_ce = op_ce_off[static_cast<std::size_t>(oi)];
            for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                const std::size_t gci = static_cast<std::size_t>(base_ce + ci);
                if (!ce_alive[gci]) continue;
                const CondEffect& ce = op.cond_effects[ci];
                uniq_buf.assign(ce.pos_cond.begin(), ce.pos_cond.end());
                std::sort(uniq_buf.begin(), uniq_buf.end());
                uniq_buf.erase(std::unique(uniq_buf.begin(), uniq_buf.end()), uniq_buf.end());
                for (int f : uniq_buf) {
                    f_ce_dat[c_cur[static_cast<std::size_t>(f)]++] = static_cast<int>(gci);
                }
            }
        }
    }

    std::vector<std::uint8_t> pos_reach(static_cast<std::size_t>(N), 0);
    std::vector<std::uint8_t> op_fired(num_ops_sz, 0);
    std::vector<std::uint8_t> ce_fired(total_ces, 0);
    std::vector<int> rq;
    rq.reserve(static_cast<std::size_t>(N));

    auto mark_fact = [&](int f) {
        if (f >= 0 && f < N && !pos_reach[static_cast<std::size_t>(f)]) {
            pos_reach[static_cast<std::size_t>(f)] = 1;
            rq.push_back(f);
        }
    };
    auto fire_ce = [&](std::size_t gci) {
        if (ce_fired[gci]) return;
        ce_fired[gci] = 1;
        const int oi = ce_owner[gci];
        const std::size_t ci = gci - static_cast<std::size_t>(op_ce_off[static_cast<std::size_t>(oi)]);
        for (int a : task.operators[static_cast<std::size_t>(oi)].cond_effects[ci].adds) {
            mark_fact(a);
        }
    };
    auto fire_op = [&](int oi) {
        const std::size_t uoi = static_cast<std::size_t>(oi);
        if (op_fired[uoi]) return;
        op_fired[uoi] = 1;
        const GroundOperator& op = task.operators[uoi];
        for (int a : op.add_effects) mark_fact(a);
        const std::uint32_t base_ce = op_ce_off[uoi];
        for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
            const std::size_t gci = static_cast<std::size_t>(base_ce + ci);
            if (ce_alive[gci] && ce_rem[gci] == 0) {
                fire_ce(gci);
            }
        }
    };

    for (int f = 0; f < N; ++f) {
        if (task.initial_state.test(f)) mark_fact(f);
    }
    for (int oi = 0; oi < num_ops; ++oi) {
        if (op_alive[static_cast<std::size_t>(oi)] && op_rem[static_cast<std::size_t>(oi)] == 0) {
            fire_op(oi);
        }
    }
    for (std::size_t qi = 0; qi < rq.size(); ++qi) {
        if ((qi & 255ULL) == 0ULL) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const int f = rq[qi];
        const std::uint32_t ob = f_op_off[static_cast<std::size_t>(f)];
        const std::uint32_t oe = f_op_off[static_cast<std::size_t>(f + 1)];
        for (std::uint32_t i = ob; i < oe; ++i) {
            const int oi = f_op_dat[i];
            if (--op_rem[static_cast<std::size_t>(oi)] == 0) {
                fire_op(oi);
            }
        }
        const std::uint32_t cb = f_ce_off[static_cast<std::size_t>(f)];
        const std::uint32_t ce_end = f_ce_off[static_cast<std::size_t>(f + 1)];
        for (std::uint32_t i = cb; i < ce_end; ++i) {
            const std::size_t gci = static_cast<std::size_t>(f_ce_dat[i]);
            if (--ce_rem[gci] == 0 && op_fired[static_cast<std::size_t>(ce_owner[gci])]) {
                fire_ce(gci);
            }
        }
    }

    for (int gf : task.goal_pos) {
        if (!pos_reach[static_cast<std::size_t>(gf)]) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }
    }

    // 8. Build post-compaction fact IDs and extract sound mutex cliques on S.
    std::vector<int> old_to_new_fact(static_cast<std::size_t>(N), -1);
    std::vector<int> new_to_old_fact;
    new_to_old_fact.reserve(static_cast<std::size_t>(N));
    for (int f = 0; f < N; ++f) {
        if (pos_reach[static_cast<std::size_t>(f)]) {
            old_to_new_fact[static_cast<std::size_t>(f)] = static_cast<int>(new_to_old_fact.size());
            new_to_old_fact.push_back(f);
        }
    }
    const int new_N = static_cast<int>(new_to_old_fact.size());

    std::size_t new_num_ops = 0;
    bool ce_pruned = false;
    for (int oi = 0; oi < num_ops; ++oi) {
        if (!op_fired[static_cast<std::size_t>(oi)]) continue;
        ++new_num_ops;
        const std::uint32_t base_ce = op_ce_off[static_cast<std::size_t>(oi)];
        const std::size_t nce = task.operators[static_cast<std::size_t>(oi)].cond_effects.size();
        for (std::size_t ci = 0; ci < nce; ++ci) {
            if (!ce_fired[static_cast<std::size_t>(base_ce + ci)]) {
                ce_pruned = true;
                break;
            }
        }
    }

    // Extract sound maximal mutex cliques on surviving facts in S (post-compaction IDs).
    std::vector<std::vector<int>> cliques;
    if (elapsed_sec() < time_budget_sec * 0.90) {
        std::vector<int> alive_s;
        alive_s.reserve(static_cast<std::size_t>(NS));
        for (int pf = 0; pf < NS; ++pf) {
            if (old_to_new_fact[static_cast<std::size_t>(s_facts[static_cast<std::size_t>(pf)])] >= 0) {
                alive_s.push_back(pf);
            }
        }
        const int n_as = static_cast<int>(alive_s.size());
        if (n_as >= 2) {
            std::vector<int> deg(static_cast<std::size_t>(n_as), 0);
            for (int i = 0; i < n_as; ++i) {
                const int pi = alive_s[static_cast<std::size_t>(i)];
                const std::uint64_t* ri = fwd.row(pi);
                for (int j = i + 1; j < n_as; ++j) {
                    const int pj = alive_s[static_cast<std::size_t>(j)];
                    if (((ri[static_cast<std::size_t>(pj >> 6)] >> (pj & 63)) & 1ULL) == 0ULL) {
                        ++deg[static_cast<std::size_t>(i)];
                        ++deg[static_cast<std::size_t>(j)];
                    }
                }
            }
            std::vector<int> order(static_cast<std::size_t>(n_as));
            for (int i = 0; i < n_as; ++i) order[static_cast<std::size_t>(i)] = i;
            std::sort(order.begin(), order.end(), [&](int a, int b) noexcept {
                if (deg[static_cast<std::size_t>(a)] != deg[static_cast<std::size_t>(b)]) {
                    return deg[static_cast<std::size_t>(a)] > deg[static_cast<std::size_t>(b)];
                }
                return a < b;
            });
            std::vector<std::uint8_t> covered(static_cast<std::size_t>(n_as), 0);
            std::vector<int> cur_c;
            for (int idx : order) {
                if (deg[static_cast<std::size_t>(idx)] == 0 ||
                    covered[static_cast<std::size_t>(idx)] ||
                    cliques.size() >= 2048ULL) {
                    continue;
                }
                if (elapsed_sec() >= time_budget_sec * 0.92) break;
                cur_c.clear();
                cur_c.push_back(idx);
                for (int jdx : order) {
                    if (jdx == idx || deg[static_cast<std::size_t>(jdx)] == 0) continue;
                    const int pj = alive_s[static_cast<std::size_t>(jdx)];
                    bool fits = true;
                    for (int m : cur_c) {
                        if (fwd.test(alive_s[static_cast<std::size_t>(m)], pj)) {
                            fits = false;
                            break;
                        }
                    }
                    if (fits) cur_c.push_back(jdx);
                }
                if (cur_c.size() >= 2ULL) {
                    std::vector<int> mg;
                    mg.reserve(cur_c.size());
                    for (int m : cur_c) {
                        covered[static_cast<std::size_t>(m)] = 1;
                        const int old_f = s_facts[static_cast<std::size_t>(alive_s[static_cast<std::size_t>(m)])];
                        mg.push_back(old_to_new_fact[static_cast<std::size_t>(old_f)]);
                    }
                    std::sort(mg.begin(), mg.end());
                    cliques.push_back(std::move(mg));
                }
            }
        }
    }

    // 9. Compact Task cleanly.
    if (new_N < N || new_num_ops < num_ops_sz || ce_pruned || task.num_facts != N) {
        auto remap_vec = [&](std::vector<int>& vec) {
            std::size_t wr = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int f = vec[i];
                if (f >= 0 && f < N) {
                    const int nf = old_to_new_fact[static_cast<std::size_t>(f)];
                    if (nf >= 0) vec[wr++] = nf;
                }
            }
            vec.resize(wr);
        };

        if (new_N < N) {
            if (task.fact_names.size() >= static_cast<std::size_t>(N)) {
                std::vector<std::string> new_fact_names(static_cast<std::size_t>(new_N));
                for (int ni = 0; ni < new_N; ++ni) {
                    new_fact_names[static_cast<std::size_t>(ni)] = std::move(
                        task.fact_names[static_cast<std::size_t>(new_to_old_fact[static_cast<std::size_t>(ni)])]);
                }
                task.fact_names = std::move(new_fact_names);
            }
            WorkingState new_init(new_N);
            for (int ni = 0; ni < new_N; ++ni) {
                if (task.initial_state.test(new_to_old_fact[static_cast<std::size_t>(ni)])) {
                    new_init.set(ni);
                }
            }
            task.initial_state = std::move(new_init);
            remap_vec(task.goal_pos);
            remap_vec(task.goal_neg);
            task.num_base_facts = new_N;
            task.num_facts = new_N;
        } else if (task.num_facts != N) {
            task.num_facts = N;
        }

        std::vector<GroundOperator> new_ops;
        new_ops.reserve(new_num_ops);
        for (int oi = 0; oi < num_ops; ++oi) {
            if ((oi & 4095) == 0) guard.check_periodic();
            if (!op_fired[static_cast<std::size_t>(oi)]) continue;
            GroundOperator op = std::move(task.operators[static_cast<std::size_t>(oi)]);
            if (new_N < N) {
                remap_vec(op.pos_pre);
                remap_vec(op.neg_pre);
                remap_vec(op.add_effects);
                remap_vec(op.del_effects);
            }
            if (!op.cond_effects.empty()) {
                const std::uint32_t base_ce = op_ce_off[static_cast<std::size_t>(oi)];
                std::vector<CondEffect> new_ces;
                new_ces.reserve(op.cond_effects.size());
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    if (!ce_fired[static_cast<std::size_t>(base_ce + ci)]) continue;
                    CondEffect ce = std::move(op.cond_effects[ci]);
                    if (new_N < N) {
                        remap_vec(ce.pos_cond);
                        remap_vec(ce.neg_cond);
                        remap_vec(ce.adds);
                        remap_vec(ce.dels);
                    }
                    new_ces.push_back(std::move(ce));
                }
                op.cond_effects = std::move(new_ces);
            }
            new_ops.push_back(std::move(op));
        }
        task.operators = std::move(new_ops);
    }

    res.computed = true;
    res.proved_unsolvable = false;
    res.reachable_fact.assign(static_cast<std::size_t>(new_N), true);
    res.reachable_op.assign(task.operators.size(), true);
    res.mutex_groups = std::move(cliques);
    return res;
}

H2Result run_h2_pruning_v21(Task& task,
                            ResourceGuard& guard,
                            double time_budget_sec,
                            bool allow_ce_backward,
                            bool scale_v20,
                            bool use_v22_hygiene,
                            bool use_v24_ce_bailout,
                            bool use_v26_h2,
                            bool use_v28_h2,
                            bool use_v29_h2,
                            bool use_v30_h2) {
    guard.check_periodic();
    H2Result res;

    constexpr int kMaxFacts = 25000;
    constexpr std::size_t kMaxOps = 160000ULL;
    if (task.has_axioms() || task.has_extra_conds() ||
        task.num_base_facts <= 0 || time_budget_sec <= 0.0) {
        return res;
    }
    if (task.num_base_facts > kMaxFacts) {
        if (use_v30_h2 && task.has_conditional_effects() &&
            task.num_base_facts <= 32768 && task.operators.size() <= 550000ULL) {
            return run_projected_non_ce_fwd_h2(task, guard, time_budget_sec);
        }
        return res;
    }
    bool ops_too_large = false;
    if (use_v26_h2) {
        const int n_chk = task.num_base_facts;
        const std::size_t w_est = static_cast<std::size_t>((2 * n_chk + 63) / 64);
        const std::size_t max_ops_v26 =
            (n_chk <= 1024) ? 400000ULL : ((n_chk <= 4096) ? 240000ULL : 160000ULL);
        if (task.operators.size() > max_ops_v26 ||
            (task.operators.size() > kMaxOps &&
             task.operators.size() * std::max<std::size_t>(1ULL, w_est) > 25000000ULL)) {
            ops_too_large = true;
        }
    } else if (task.operators.size() > kMaxOps) {
        ops_too_large = true;
    }
    if (ops_too_large) {
        if (use_v30_h2 && task.has_conditional_effects() &&
            task.operators.size() <= 550000ULL && task.num_base_facts <= 32768) {
            return run_projected_non_ce_fwd_h2(task, guard, time_budget_sec);
        }
        if (use_v30_h2 && task.operators.size() > kMaxOps &&
            task.operators.size() <= 1200000ULL && !task.has_conditional_effects()) {
            return run_ctrl_pivoted_bwd_h2(task, guard, time_budget_sec, true);
        }
        if (use_v29_h2 && task.operators.size() > kMaxOps &&
            task.operators.size() <= 550000ULL && !task.has_conditional_effects()) {
            return run_ctrl_pivoted_bwd_h2(task, guard, time_budget_sec, false);
        }
        return res;
    }

    const auto h2_start = std::chrono::steady_clock::now();
    auto elapsed_h2 = [&]() -> double {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - h2_start).count();
    };
    auto budget_exceeded = [&]() -> bool {
        return elapsed_h2() >= time_budget_sec;
    };

    const int N = task.num_base_facts;
    const double verify_budget = use_v29_h2
                                     ? std::min(time_budget_sec * 0.15, 0.50)
                                     : std::min(time_budget_sec * 0.12, 0.15);
    const ExactOneCompression comp =
        compute_exact_one_compression(task, guard, h2_start, verify_budget);
    const int L = comp.L;
    const int W = (L + 63) / 64;
    const bool has_ce = task.has_conditional_effects();
    const bool want_bwd = (!has_ce || allow_ce_backward);

    // Estimate peak memory from compressed L before allocating any BitMatrix.
    const std::size_t max_h2_bytes = scale_v20 ? (512ULL << 20) : (256ULL << 20);
    const std::size_t num_ops_sz = task.operators.size();
    std::size_t total_ces = 0;
    for (const auto& op : task.operators) {
        total_ces += op.cond_effects.size();
    }
    const std::size_t one_mat_bytes =
        static_cast<std::size_t>(L) * static_cast<std::size_t>(W) * sizeof(std::uint64_t);
    const std::size_t ww_est = static_cast<std::size_t>((W + 63) / 64);
    const std::size_t dirty_bytes =
        2ULL * static_cast<std::size_t>(L) * ww_est * sizeof(std::uint64_t) +
        static_cast<std::size_t>(W) * static_cast<std::size_t>(W) * sizeof(std::int32_t);
    const std::size_t aux_bytes =
        dirty_bytes + num_ops_sz * 96ULL + total_ces * 96ULL;

    std::size_t allowed_h2_bytes = max_h2_bytes;
    if (guard.memory_limit_mb() > 0) {
        const std::size_t limit_bytes = guard.memory_limit_mb() * 1024ULL * 1024ULL;
        allowed_h2_bytes =
            std::min<std::size_t>(allowed_h2_bytes, limit_bytes / static_cast<std::size_t>(4));
        const std::size_t headroom =
            (guard.memory_limit_mb() > 256) ? (64ULL * 1024ULL * 1024ULL) : (limit_bytes / 10ULL);
        const std::size_t soft_limit =
            (limit_bytes > headroom) ? (limit_bytes - headroom) : limit_bytes;
        const std::size_t cur_mem =
            std::max(guard.current_vsize_bytes(), guard.current_rss_bytes());
        if (cur_mem + (32ULL * 1024ULL * 1024ULL) >= soft_limit) {
            return res;
        }
        const std::size_t avail = soft_limit - cur_mem - (32ULL * 1024ULL * 1024ULL);
        allowed_h2_bytes = std::min<std::size_t>(allowed_h2_bytes, avail);
    }

    bool do_bwd = want_bwd;
    if (do_bwd) {
        if (2ULL * one_mat_bytes + aux_bytes > allowed_h2_bytes) {
            if (one_mat_bytes + aux_bytes <= allowed_h2_bytes) {
                // Forward-only 1-matrix fallback instead of skipping h^2 completely.
                do_bwd = false;
            } else {
                if (use_v30_h2 && has_ce && task.operators.size() <= 550000ULL &&
                    task.num_base_facts <= 32768) {
                    const double rem = time_budget_sec - elapsed_h2();
                    if (rem > 0.0) return run_projected_non_ce_fwd_h2(task, guard, rem);
                }
                return res;
            }
        }
    } else {
        if (one_mat_bytes + aux_bytes > allowed_h2_bytes) {
            if (use_v30_h2 && has_ce && task.operators.size() <= 550000ULL &&
                task.num_base_facts <= 32768) {
                const double rem = time_budget_sec - elapsed_h2();
                if (rem > 0.0) return run_projected_non_ce_fwd_h2(task, guard, rem);
            }
            return res;
        }
    }
    const bool allow_pass2_mem = (3ULL * one_mat_bytes + aux_bytes <= allowed_h2_bytes);

    // Check goals for references beyond num_base_facts (should not happen without axioms).
    std::vector<int> goal_lits;
    goal_lits.reserve(task.goal_pos.size() + task.goal_neg.size());
    for (int f : task.goal_pos) {
        if (f < 0 || f >= N) {
            res.computed = true;
            res.proved_unsolvable = true;
            return res;
        }
        goal_lits.push_back(f);
    }
    for (int f : task.goal_neg) {
        if (f >= 0 && f < N) {
            const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
            if (nl >= 0) goal_lits.push_back(nl);
        }
    }
    if (!normalize_compressed_lits_check_consistent(goal_lits, comp)) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }

    std::vector<int> init_lits;
    init_lits.reserve(static_cast<std::size_t>(N));
    std::vector<std::uint64_t> init_mask(static_cast<std::size_t>(W), 0ULL);
    for (int f = 0; f < N; ++f) {
        if (task.initial_state.test(f)) {
            init_lits.push_back(f);
            init_mask[static_cast<std::size_t>(f >> 6)] |= (1ULL << (f & 63));
        } else {
            const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
            if (nl >= 0) {
                init_lits.push_back(nl);
                init_mask[static_cast<std::size_t>(nl >> 6)] |= (1ULL << (nl & 63));
            }
        }
    }

    // Compile operators into flat contiguous CSR arrays under compressed literal IDs [0, L).
    const int num_ops = static_cast<int>(task.operators.size());
    std::vector<std::uint8_t> op_inconsistent(static_cast<std::size_t>(num_ops), 0);
    std::vector<std::uint32_t> pre_off(static_cast<std::size_t>(num_ops) + 1, 0);
    std::vector<std::uint32_t> ueff_off(static_cast<std::size_t>(num_ops) + 1, 0);
    std::vector<std::uint32_t> udel_off(static_cast<std::size_t>(num_ops) + 1, 0);
    std::vector<int> pre_data;
    std::vector<int> ueff_data;
    std::vector<int> udel_data;
    pre_data.reserve(num_ops_sz * 3ULL);
    ueff_data.reserve(num_ops_sz * 3ULL);
    udel_data.reserve(num_ops_sz * 3ULL);

    std::vector<std::uint32_t> op_ce_off;
    std::vector<std::uint8_t> ce_inconsistent;
    std::vector<std::uint32_t> ce_cond_off;
    std::vector<std::uint32_t> ce_add_off;
    std::vector<std::uint32_t> ce_eff_off;
    std::vector<std::uint32_t> ce_del_off;
    std::vector<int> ce_cond_data;
    std::vector<int> ce_add_data;
    std::vector<int> ce_eff_data;
    std::vector<int> ce_del_data;
    std::vector<std::uint8_t> ce_untracked_cond;
    std::vector<std::uint32_t> ce_cond_only_off;
    std::vector<int> ce_cond_only_data;
    std::vector<std::uint32_t> ce_fdel_off;
    std::vector<int> ce_fdel_data;
    std::vector<std::uint32_t> watch_off;
    std::vector<int> watch_data;
    if (has_ce) {
        op_ce_off.assign(static_cast<std::size_t>(num_ops) + 1, 0);
        ce_inconsistent.reserve(total_ces);
        ce_cond_off.reserve(total_ces + 1);
        ce_add_off.reserve(total_ces + 1);
        ce_eff_off.reserve(total_ces + 1);
        ce_del_off.reserve(total_ces + 1);
        ce_cond_off.push_back(0);
        ce_add_off.push_back(0);
        ce_eff_off.push_back(0);
        ce_del_off.push_back(0);
        ce_cond_data.reserve(total_ces * 4ULL);
        ce_add_data.reserve(total_ces * 2ULL);
        ce_eff_data.reserve(total_ces * 3ULL);
        ce_del_data.reserve(total_ces * 3ULL);
        if (use_v28_h2) {
            ce_untracked_cond.reserve(total_ces);
            ce_cond_only_off.reserve(total_ces + 1);
            ce_cond_only_off.push_back(0);
            ce_cond_only_data.reserve(total_ces * 2ULL);
            ce_fdel_off.reserve(total_ces + 1);
            ce_fdel_off.push_back(0);
            ce_fdel_data.reserve(total_ces * 2ULL);
        }
        watch_off.assign(static_cast<std::size_t>(num_ops) + 1, 0);
        watch_data.reserve(num_ops_sz * 4ULL + total_ces * 2ULL);
    }

    std::vector<int> fwd_empty_pre_ops;
    std::vector<int> tmp_pre;
    std::vector<int> tmp_uadds;
    std::vector<int> tmp_dels;
    std::vector<int> tmp_dels_only;
    std::vector<int> tmp_effs;
    std::vector<int> tmp_dlits;
    std::vector<int> tmp_ce_cond;
    std::vector<int> tmp_ce_adds;
    std::vector<int> tmp_ce_dels;
    std::vector<int> tmp_watch;

    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        if ((op_idx & 255) == 0) {
            guard.check_periodic();
            if (budget_exceeded()) return res;
        }
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_idx)];

        tmp_pre.clear();
        bool bad_op = false;
        for (int f : op.pos_pre) {
            if (f < 0 || f >= N) {
                bad_op = true;
                break;
            }
            tmp_pre.push_back(f);
        }
        if (!bad_op) {
            for (int f : op.neg_pre) {
                if (f >= 0 && f < N) {
                    const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
                    if (nl >= 0) tmp_pre.push_back(nl);
                }
            }
            if (!normalize_compressed_lits_check_consistent(tmp_pre, comp)) {
                bad_op = true;
            }
        }

        if (bad_op) {
            op_inconsistent[static_cast<std::size_t>(op_idx)] = 1;
            pre_off[static_cast<std::size_t>(op_idx + 1)] = static_cast<std::uint32_t>(pre_data.size());
            ueff_off[static_cast<std::size_t>(op_idx + 1)] = static_cast<std::uint32_t>(ueff_data.size());
            udel_off[static_cast<std::size_t>(op_idx + 1)] = static_cast<std::uint32_t>(udel_data.size());
            if (has_ce) {
                op_ce_off[static_cast<std::size_t>(op_idx + 1)] =
                    static_cast<std::uint32_t>(ce_inconsistent.size());
                watch_off[static_cast<std::size_t>(op_idx + 1)] =
                    static_cast<std::uint32_t>(watch_data.size());
            }
            continue;
        }

        pre_data.insert(pre_data.end(), tmp_pre.begin(), tmp_pre.end());
        pre_off[static_cast<std::size_t>(op_idx + 1)] = static_cast<std::uint32_t>(pre_data.size());

        // Unconditional effects (add-after-delete wins).
        tmp_uadds.clear();
        for (int f : op.add_effects) {
            if (f >= 0 && f < N) tmp_uadds.push_back(f);
        }
        std::sort(tmp_uadds.begin(), tmp_uadds.end());
        tmp_uadds.erase(std::unique(tmp_uadds.begin(), tmp_uadds.end()), tmp_uadds.end());

        tmp_dels.clear();
        for (int f : op.del_effects) {
            if (f >= 0 && f < N) tmp_dels.push_back(f);
        }
        std::sort(tmp_dels.begin(), tmp_dels.end());
        tmp_dels.erase(std::unique(tmp_dels.begin(), tmp_dels.end()), tmp_dels.end());

        tmp_dels_only.clear();
        for (int f : tmp_dels) {
            if (!std::binary_search(tmp_uadds.begin(), tmp_uadds.end(), f)) {
                tmp_dels_only.push_back(f);
            }
        }

        tmp_effs.clear();
        tmp_dlits.clear();
        for (int f : tmp_uadds) {
            tmp_effs.push_back(f);
            const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
            if (nl >= 0) tmp_dlits.push_back(nl);
        }
        for (int f : tmp_dels_only) {
            const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
            if (nl >= 0) tmp_effs.push_back(nl);
            tmp_dlits.push_back(f);
        }
        std::sort(tmp_effs.begin(), tmp_effs.end());
        tmp_effs.erase(std::unique(tmp_effs.begin(), tmp_effs.end()), tmp_effs.end());
        std::sort(tmp_dlits.begin(), tmp_dlits.end());
        tmp_dlits.erase(std::unique(tmp_dlits.begin(), tmp_dlits.end()), tmp_dlits.end());

        ueff_data.insert(ueff_data.end(), tmp_effs.begin(), tmp_effs.end());
        ueff_off[static_cast<std::size_t>(op_idx + 1)] = static_cast<std::uint32_t>(ueff_data.size());
        udel_data.insert(udel_data.end(), tmp_dlits.begin(), tmp_dlits.end());
        udel_off[static_cast<std::size_t>(op_idx + 1)] = static_cast<std::uint32_t>(udel_data.size());

        if (tmp_pre.empty()) {
            fwd_empty_pre_ops.push_back(op_idx);
        }

        if (has_ce) {
            tmp_watch = tmp_pre;
            bool has_empty_ce = false;
            const std::uint32_t ce_start_idx = static_cast<std::uint32_t>(ce_inconsistent.size());
            for (const CondEffect& ce : op.cond_effects) {
                tmp_ce_cond = tmp_pre;
                bool bad_ce = false;
                bool untracked_neg = false;
                for (int f : ce.pos_cond) {
                    if (f < 0 || f >= N) {
                        bad_ce = true;
                        break;
                    }
                    tmp_ce_cond.push_back(f);
                }
                if (!bad_ce) {
                    for (int f : ce.neg_cond) {
                        if (f >= 0 && f < N) {
                            const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
                            if (nl >= 0) tmp_ce_cond.push_back(nl);
                            else untracked_neg = true;
                        }
                    }
                    if (!normalize_compressed_lits_check_consistent(tmp_ce_cond, comp)) {
                        bad_ce = true;
                    }
                }
                if (bad_ce) {
                    ce_inconsistent.push_back(1);
                    ce_cond_off.push_back(static_cast<std::uint32_t>(ce_cond_data.size()));
                    ce_add_off.push_back(static_cast<std::uint32_t>(ce_add_data.size()));
                    ce_eff_off.push_back(static_cast<std::uint32_t>(ce_eff_data.size()));
                    ce_del_off.push_back(static_cast<std::uint32_t>(ce_del_data.size()));
                    if (use_v28_h2) {
                        ce_untracked_cond.push_back(1);
                        ce_cond_only_off.push_back(static_cast<std::uint32_t>(ce_cond_only_data.size()));
                    }
                    continue;
                }

                ce_inconsistent.push_back(0);
                ce_cond_data.insert(ce_cond_data.end(), tmp_ce_cond.begin(), tmp_ce_cond.end());
                ce_cond_off.push_back(static_cast<std::uint32_t>(ce_cond_data.size()));
                if (use_v28_h2) {
                    ce_untracked_cond.push_back(untracked_neg ? 1 : 0);
                    for (int l : tmp_ce_cond) {
                        if (!std::binary_search(tmp_pre.begin(), tmp_pre.end(), l)) {
                            ce_cond_only_data.push_back(l);
                        }
                    }
                    ce_cond_only_off.push_back(static_cast<std::uint32_t>(ce_cond_only_data.size()));
                }

                if (tmp_ce_cond.empty()) {
                    has_empty_ce = true;
                } else {
                    tmp_watch.insert(tmp_watch.end(), tmp_ce_cond.begin(), tmp_ce_cond.end());
                }

                tmp_ce_adds = tmp_uadds;
                for (int f : ce.adds) {
                    if (f >= 0 && f < N) tmp_ce_adds.push_back(f);
                }
                std::sort(tmp_ce_adds.begin(), tmp_ce_adds.end());
                tmp_ce_adds.erase(std::unique(tmp_ce_adds.begin(), tmp_ce_adds.end()),
                                  tmp_ce_adds.end());
                ce_add_data.insert(ce_add_data.end(), tmp_ce_adds.begin(), tmp_ce_adds.end());
                ce_add_off.push_back(static_cast<std::uint32_t>(ce_add_data.size()));

                tmp_ce_dels = tmp_dels;
                for (int f : ce.dels) {
                    if (f >= 0 && f < N) tmp_ce_dels.push_back(f);
                }
                std::sort(tmp_ce_dels.begin(), tmp_ce_dels.end());
                tmp_ce_dels.erase(std::unique(tmp_ce_dels.begin(), tmp_ce_dels.end()),
                                  tmp_ce_dels.end());

                tmp_dels_only.clear();
                for (int f : tmp_ce_dels) {
                    if (!std::binary_search(tmp_ce_adds.begin(), tmp_ce_adds.end(), f)) {
                        tmp_dels_only.push_back(f);
                    }
                }

                tmp_effs.clear();
                tmp_dlits.clear();
                for (int f : tmp_ce_adds) {
                    tmp_effs.push_back(f);
                    const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
                    if (nl >= 0) tmp_dlits.push_back(nl);
                }
                for (int f : tmp_dels_only) {
                    const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
                    if (nl >= 0) tmp_effs.push_back(nl);
                    tmp_dlits.push_back(f);
                }
                std::sort(tmp_effs.begin(), tmp_effs.end());
                tmp_effs.erase(std::unique(tmp_effs.begin(), tmp_effs.end()), tmp_effs.end());
                std::sort(tmp_dlits.begin(), tmp_dlits.end());
                tmp_dlits.erase(std::unique(tmp_dlits.begin(), tmp_dlits.end()), tmp_dlits.end());

                ce_eff_data.insert(ce_eff_data.end(), tmp_effs.begin(), tmp_effs.end());
                ce_eff_off.push_back(static_cast<std::uint32_t>(ce_eff_data.size()));
                ce_del_data.insert(ce_del_data.end(), tmp_dlits.begin(), tmp_dlits.end());
                ce_del_off.push_back(static_cast<std::uint32_t>(ce_del_data.size()));
            }
            op_ce_off[static_cast<std::size_t>(op_idx + 1)] =
                static_cast<std::uint32_t>(ce_inconsistent.size());

            if (use_v28_h2 && !op.cond_effects.empty()) {
                tmp_ce_adds = tmp_uadds;
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    if (ce_inconsistent[ce_start_idx + static_cast<std::uint32_t>(ci)]) continue;
                    for (int f : op.cond_effects[ci].adds) {
                        if (f >= 0 && f < N) tmp_ce_adds.push_back(f);
                    }
                }
                std::sort(tmp_ce_adds.begin(), tmp_ce_adds.end());
                tmp_ce_adds.erase(std::unique(tmp_ce_adds.begin(), tmp_ce_adds.end()),
                                  tmp_ce_adds.end());
                const bool watch_forced = (op.cond_effects.size() <= 256ULL);
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const std::uint32_t gci = ce_start_idx + static_cast<std::uint32_t>(ci);
                    if (ce_inconsistent[gci] || ce_untracked_cond[gci]) {
                        ce_fdel_off.push_back(static_cast<std::uint32_t>(ce_fdel_data.size()));
                        continue;
                    }
                    const CondEffect& ce = op.cond_effects[ci];
                    tmp_dlits.clear();
                    for (int f : ce.adds) {
                        if (f >= 0 && f < N) {
                            const int nl = comp.neg_lit[static_cast<std::size_t>(f)];
                            if (nl >= 0) tmp_dlits.push_back(nl);
                        }
                    }
                    for (int f : ce.dels) {
                        if (f >= 0 && f < N &&
                            !std::binary_search(tmp_ce_adds.begin(), tmp_ce_adds.end(), f)) {
                            tmp_dlits.push_back(f);
                        }
                    }
                    std::sort(tmp_dlits.begin(), tmp_dlits.end());
                    tmp_dlits.erase(std::unique(tmp_dlits.begin(), tmp_dlits.end()), tmp_dlits.end());
                    ce_fdel_data.insert(ce_fdel_data.end(), tmp_dlits.begin(), tmp_dlits.end());
                    ce_fdel_off.push_back(static_cast<std::uint32_t>(ce_fdel_data.size()));
                    if (watch_forced && !tmp_dlits.empty()) {
                        const std::uint32_t cob = ce_cond_only_off[gci];
                        const std::uint32_t coe = ce_cond_only_off[gci + 1];
                        for (std::uint32_t ri = cob; ri < coe; ++ri) {
                            const int cr = comp.comp_lit(ce_cond_only_data[ri]);
                            if (cr >= 0) tmp_watch.push_back(cr);
                        }
                    }
                }
            }

            if (has_empty_ce && !tmp_pre.empty()) {
                fwd_empty_pre_ops.push_back(op_idx);
            }
            std::sort(tmp_watch.begin(), tmp_watch.end());
            tmp_watch.erase(std::unique(tmp_watch.begin(), tmp_watch.end()), tmp_watch.end());
            watch_data.insert(watch_data.end(), tmp_watch.begin(), tmp_watch.end());
            watch_off[static_cast<std::size_t>(op_idx + 1)] =
                static_cast<std::uint32_t>(watch_data.size());
        }
    }

    const int total_compiled_ces = has_ce ? static_cast<int>(ce_inconsistent.size()) : 0;

    // Build flat CSR fwd_lit_to_ops.
    std::vector<std::uint32_t> fwd_lit_op_off(static_cast<std::size_t>(L) + 1, 0);
    std::vector<int> fwd_lit_op_data;
    {
        const auto& src_off = has_ce ? watch_off : pre_off;
        const auto& src_data = has_ce ? watch_data : pre_data;
        for (int l : src_data) {
            ++fwd_lit_op_off[static_cast<std::size_t>(l + 1)];
        }
        for (int l = 0; l < L; ++l) {
            fwd_lit_op_off[static_cast<std::size_t>(l + 1)] +=
                fwd_lit_op_off[static_cast<std::size_t>(l)];
        }
        fwd_lit_op_data.resize(fwd_lit_op_off.back(), 0);
        std::vector<std::uint32_t> wpos = fwd_lit_op_off;
        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            const std::uint32_t wb = src_off[static_cast<std::size_t>(op_idx)];
            const std::uint32_t we = src_off[static_cast<std::size_t>(op_idx + 1)];
            for (std::uint32_t i = wb; i < we; ++i) {
                const std::size_t l = static_cast<std::size_t>(src_data[i]);
                fwd_lit_op_data[wpos[l]++] = op_idx;
            }
        }
        if (has_ce) {
            decltype(watch_off)().swap(watch_off);
            decltype(watch_data)().swap(watch_data);
        }
    }

    // Forward h2 with deferred round-end 64x64 SWAR tiled symmetrization & round-0 dirty-word skip.
    auto run_forward_h2 = [&](BitMatrix& fwd,
                              std::vector<std::uint64_t>& fwd_diag,
                              const BitMatrix* constraint,
                              const std::vector<std::uint64_t>* constraint_diag) -> bool {
        fwd = BitMatrix(L, W);
        fwd_diag.assign(static_cast<std::size_t>(W), 0ULL);

        DirtyTracker dt;
        dt.init(L, W);
        DirtyTileTracker tiles;
        tiles.init(L, W);
        const int WW = dt.WW;

        std::vector<std::uint64_t> row_mask = init_mask;
        if (constraint_diag) {
            for (int w = 0; w < W; ++w) {
                row_mask[static_cast<std::size_t>(w)] &= (*constraint_diag)[static_cast<std::size_t>(w)];
            }
        }

        // Round-0 init: skip redundant dt.mark_cur_word() calls because round-0 ops all first_fire.
        for (int l : init_lits) {
            if (constraint_diag &&
                ((((*constraint_diag)[static_cast<std::size_t>(l >> 6)] >> (l & 63)) & 1ULL) == 0ULL)) {
                continue;
            }
            std::uint64_t* fr = fwd.row(l);
            if (constraint_diag) {
                const std::uint64_t* cr = constraint->row(l);
                for (int w = 0; w < W; ++w) {
                    fr[w] = row_mask[static_cast<std::size_t>(w)] & cr[w];
                }
            } else {
                std::memcpy(fr, row_mask.data(), static_cast<std::size_t>(W) * sizeof(std::uint64_t));
            }
            dt.mark_cur_lit_only(l);
            const int lw = l >> 6;
            fwd_diag[static_cast<std::size_t>(lw)] |= (1ULL << (l & 63));
            dt.cur_diag_dirty = true;
        }

        std::vector<std::uint8_t> op_queued(static_cast<std::size_t>(num_ops), 0);
        std::vector<std::uint8_t> op_uncond_active(static_cast<std::size_t>(num_ops), 0);
        std::vector<std::uint8_t> ce_active(static_cast<std::size_t>(total_compiled_ces), 0);
        std::vector<int> dirty_ops;
        dirty_ops.reserve(static_cast<std::size_t>(num_ops));
        std::vector<std::uint64_t> valid_m(static_cast<std::size_t>(W), 0ULL);
        std::vector<std::uint64_t> op_wm(static_cast<std::size_t>(WW), 0ULL);
        std::vector<int> active_ces;
        std::vector<std::pair<int, int>> forced_falsifiers;

        auto propagate_effects = [&](const int* cond,
                                     std::size_t cond_n,
                                     const int* effs,
                                     std::size_t effs_n,
                                     const int* dels_lit,
                                     std::size_t dels_n,
                                     bool first_fire,
                                     std::uint32_t ce_cb,
                                     std::uint32_t ce_ce_end,
                                     std::uint32_t skip_gci) {
            const bool do_forced_ce =
                use_v28_h2 && has_ce && (ce_cb < ce_ce_end) &&
                ((ce_ce_end - ce_cb) <= 256U);

            auto gather_falsifiers = [&](std::uint32_t c2) {
                forced_falsifiers.clear();
                const std::uint32_t cob = ce_cond_only_off[c2];
                const std::uint32_t coe = ce_cond_only_off[c2 + 1];
                for (std::uint32_t ri = cob; ri < coe; ++ri) {
                    const int r = ce_cond_only_data[ri];
                    if (std::binary_search(cond, cond + cond_n, r)) continue;
                    const int cr = comp.comp_lit(r);
                    if (cr < 0) {
                        forced_falsifiers.emplace_back(r, -1);
                        continue;
                    }
                    if (!fwd.test(cr, cr)) continue;
                    bool compat = true;
                    const std::uint64_t* rcr = fwd.row(cr);
                    for (std::size_t pi = 0; pi < cond_n; ++pi) {
                        const int p = cond[pi];
                        if (((rcr[static_cast<std::size_t>(p >> 6)] >> (p & 63)) & 1ULL) == 0ULL) {
                            compat = false;
                            break;
                        }
                    }
                    if (compat) {
                        forced_falsifiers.emplace_back(r, cr);
                    }
                }
            };

            if (first_fire) {
                for (std::size_t ei = 0; ei < effs_n; ++ei) {
                    const int e1 = effs[ei];
                    for (std::size_t ej = ei; ej < effs_n; ++ej) {
                        const int e2 = effs[ej];
                        if (constraint && !constraint->test(e1, e2)) continue;
                        mark_pair_reachable(fwd, e1, e2, fwd_diag, dt);
                    }
                }
                if (effs_n == 0) return;
                if (cond_n == 0) {
                    std::memcpy(valid_m.data(), fwd_diag.data(),
                                static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                } else {
                    std::memcpy(valid_m.data(), fwd.row(cond[0]),
                                static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                    for (std::size_t pi = 1; pi < cond_n; ++pi) {
                        const std::uint64_t* rp = fwd.row(cond[pi]);
                        for (int w = 0; w < W; ++w) {
                            valid_m[static_cast<std::size_t>(w)] &= rp[w];
                        }
                    }
                }
                for (std::size_t di = 0; di < dels_n; ++di) {
                    const int dl = dels_lit[di];
                    valid_m[static_cast<std::size_t>(dl >> 6)] &= ~(1ULL << (dl & 63));
                }
                if (do_forced_ce) {
                    for (std::uint32_t c2 = ce_cb; c2 < ce_ce_end; ++c2) {
                        if (c2 == skip_gci || ce_inconsistent[c2] || ce_untracked_cond[c2]) continue;
                        const std::uint32_t fb = ce_fdel_off[c2];
                        const std::uint32_t fe = ce_fdel_off[c2 + 1];
                        if (fb == fe) continue;
                        bool any_set = false;
                        for (std::uint32_t fi = fb; fi < fe; ++fi) {
                            const int q = ce_fdel_data[fi];
                            if (((valid_m[static_cast<std::size_t>(q >> 6)] >> (q & 63)) & 1ULL) != 0ULL) {
                                any_set = true;
                                break;
                            }
                        }
                        if (!any_set) continue;
                        gather_falsifiers(c2);
                        for (std::uint32_t fi = fb; fi < fe; ++fi) {
                            const int q = ce_fdel_data[fi];
                            std::uint64_t& word_ref = valid_m[static_cast<std::size_t>(q >> 6)];
                            const std::uint64_t bit = 1ULL << (q & 63);
                            if ((word_ref & bit) == 0ULL) continue;
                            bool falsifiable = false;
                            for (const auto& [r, cr] : forced_falsifiers) {
                                if (q != r && (cr < 0 || fwd.test(cr, q))) {
                                    falsifiable = true;
                                    break;
                                }
                            }
                            if (!falsifiable) {
                                word_ref &= ~bit;
                            }
                        }
                    }
                }
                for (std::size_t ei = 0; ei < effs_n; ++ei) {
                    const int e = effs[ei];
                    const std::uint64_t* cr = constraint ? constraint->row(e) : nullptr;
                    for (int w = 0; w < W; ++w) {
                        const std::uint64_t val =
                            cr ? (valid_m[static_cast<std::size_t>(w)] & cr[w])
                               : valid_m[static_cast<std::size_t>(w)];
                        if (val != 0ULL) {
                            or_word_deferred(fwd, e, w, val, fwd_diag, dt, tiles);
                        }
                    }
                }
                return;
            }

            if (effs_n == 0) return;
            std::fill(op_wm.begin(), op_wm.end(), 0ULL);
            if (cond_n == 0) {
                if (dt.cur_diag_dirty) {
                    for (int ww = 0; ww < WW; ++ww) {
                        op_wm[static_cast<std::size_t>(ww)] = dt.cur_diag_dw[static_cast<std::size_t>(ww)];
                    }
                }
            } else {
                for (std::size_t pi = 0; pi < cond_n; ++pi) {
                    const int p = cond[pi];
                    if (!dt.cur_d[static_cast<std::size_t>(p)]) continue;
                    const std::uint64_t* pdw =
                        dt.cur_dw.data() + static_cast<std::size_t>(p) * static_cast<std::size_t>(WW);
                    for (int ww = 0; ww < WW; ++ww) {
                        op_wm[static_cast<std::size_t>(ww)] |= pdw[ww];
                    }
                }
            }
            if (do_forced_ce) {
                for (std::uint32_t c2 = ce_cb; c2 < ce_ce_end; ++c2) {
                    if (c2 == skip_gci || ce_inconsistent[c2] || ce_untracked_cond[c2]) continue;
                    const std::uint32_t fb = ce_fdel_off[c2];
                    const std::uint32_t fe = ce_fdel_off[c2 + 1];
                    if (fb == fe) continue;
                    const std::uint32_t cob = ce_cond_only_off[c2];
                    const std::uint32_t coe = ce_cond_only_off[c2 + 1];
                    bool any_cr_dirty = false;
                    for (std::uint32_t ri = cob; ri < coe; ++ri) {
                        const int cr = comp.comp_lit(ce_cond_only_data[ri]);
                        if (cr >= 0 && dt.cur_d[static_cast<std::size_t>(cr)]) {
                            any_cr_dirty = true;
                            break;
                        }
                    }
                    if (any_cr_dirty) {
                        for (std::uint32_t fi = fb; fi < fe; ++fi) {
                            const int q = ce_fdel_data[fi];
                            const int qw = q >> 6;
                            op_wm[static_cast<std::size_t>(qw >> 6)] |= (1ULL << (qw & 63));
                        }
                    }
                }
            }

            for (int ww = 0; ww < WW; ++ww) {
                std::uint64_t wm = op_wm[static_cast<std::size_t>(ww)];
                while (wm != 0ULL) {
                    const int w = (ww << 6) + std::countr_zero(wm);
                    wm &= (wm - 1ULL);
                    std::uint64_t val =
                        (cond_n == 0) ? fwd_diag[static_cast<std::size_t>(w)] : fwd.row(cond[0])[w];
                    for (std::size_t pi = 1; pi < cond_n && val != 0ULL; ++pi) {
                        val &= fwd.row(cond[pi])[w];
                    }
                    if (val == 0ULL) continue;
                    for (std::size_t di = 0; di < dels_n; ++di) {
                        const int dl = dels_lit[di];
                        if ((dl >> 6) == w) val &= ~(1ULL << (dl & 63));
                    }
                    if (val == 0ULL) continue;
                    if (do_forced_ce) {
                        for (std::uint32_t c2 = ce_cb; c2 < ce_ce_end && val != 0ULL; ++c2) {
                            if (c2 == skip_gci || ce_inconsistent[c2] || ce_untracked_cond[c2]) continue;
                            const std::uint32_t fb = ce_fdel_off[c2];
                            const std::uint32_t fe = ce_fdel_off[c2 + 1];
                            if (fb == fe) continue;
                            bool any_in_w = false;
                            for (std::uint32_t fi = fb; fi < fe; ++fi) {
                                const int q = ce_fdel_data[fi];
                                if ((q >> 6) == w && ((val >> (q & 63)) & 1ULL) != 0ULL) {
                                    any_in_w = true;
                                    break;
                                }
                            }
                            if (!any_in_w) continue;
                            gather_falsifiers(c2);
                            for (std::uint32_t fi = fb; fi < fe; ++fi) {
                                const int q = ce_fdel_data[fi];
                                if ((q >> 6) != w) continue;
                                const std::uint64_t bit = 1ULL << (q & 63);
                                if ((val & bit) == 0ULL) continue;
                                bool falsifiable = false;
                                for (const auto& [r, cr] : forced_falsifiers) {
                                    if (q != r && (cr < 0 || fwd.test(cr, q))) {
                                        falsifiable = true;
                                        break;
                                    }
                                }
                                if (!falsifiable) {
                                    val &= ~bit;
                                }
                            }
                        }
                    }
                    if (val == 0ULL) continue;
                    for (std::size_t ei = 0; ei < effs_n; ++ei) {
                        const int e = effs[ei];
                        const std::uint64_t ve = constraint ? (val & constraint->row(e)[w]) : val;
                        if (ve != 0ULL) {
                            or_word_deferred(fwd, e, w, ve, fwd_diag, dt, tiles);
                        }
                    }
                }
            }
        };

        int round_num = 0;
        while (true) {
            ++round_num;
            dirty_ops.clear();
            if (dt.cur_diag_dirty) {
                for (int op_idx : fwd_empty_pre_ops) {
                    if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                        op_queued[static_cast<std::size_t>(op_idx)] = 1;
                        dirty_ops.push_back(op_idx);
                    }
                }
            }
            for (int l : dt.cur_lits) {
                const std::uint32_t lb = fwd_lit_op_off[static_cast<std::size_t>(l)];
                const std::uint32_t le = fwd_lit_op_off[static_cast<std::size_t>(l + 1)];
                for (std::uint32_t idx = lb; idx < le; ++idx) {
                    const int op_idx = fwd_lit_op_data[idx];
                    if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                        op_queued[static_cast<std::size_t>(op_idx)] = 1;
                        dirty_ops.push_back(op_idx);
                    }
                }
            }
            if (dirty_ops.empty()) break;

            for (int op_idx : dirty_ops) {
                op_queued[static_cast<std::size_t>(op_idx)] = 0;
            }

            for (std::size_t di = 0; di < dirty_ops.size(); ++di) {
                if ((di & 63U) == 0U) {
                    guard.check_periodic();
                    const double el = elapsed_h2();
                    if (el >= time_budget_sec) return false;
                    if (constraint == nullptr && round_num == 1 &&
                        ((use_v24_ce_bailout && has_ce && el > 0.25 * time_budget_sec) ||
                         (N > 10000 && el > 0.40 * time_budget_sec) ||
                         (use_v22_hygiene && num_ops_sz > 60000ULL &&
                          el > 0.50 * time_budget_sec))) {
                        return false;
                    }
                    if (tiles.needs_flush()) {
                        tiles.symmetrize_and_clear(fwd, dt);
                    }
                }
                const int op_idx = dirty_ops[di];
                if (op_inconsistent[static_cast<std::size_t>(op_idx)]) continue;

                const std::uint32_t pb = pre_off[static_cast<std::size_t>(op_idx)];
                const std::uint32_t pe = pre_off[static_cast<std::size_t>(op_idx + 1)];
                const int* pre_ptr = pre_data.data() + pb;
                const std::size_t pre_n = static_cast<std::size_t>(pe - pb);

                const std::uint32_t eb = ueff_off[static_cast<std::size_t>(op_idx)];
                const std::uint32_t ee = ueff_off[static_cast<std::size_t>(op_idx + 1)];
                const std::uint32_t db = udel_off[static_cast<std::size_t>(op_idx)];
                const std::uint32_t de = udel_off[static_cast<std::size_t>(op_idx + 1)];

                const std::uint32_t op_cb = has_ce ? op_ce_off[static_cast<std::size_t>(op_idx)] : 0U;
                const std::uint32_t op_ce_end = has_ce ? op_ce_off[static_cast<std::size_t>(op_idx + 1)] : 0U;

                const bool first_uncond = !op_uncond_active[static_cast<std::size_t>(op_idx)];
                if (!first_uncond || fwd.is_clique(pre_ptr, pre_n)) {
                    if (first_uncond) op_uncond_active[static_cast<std::size_t>(op_idx)] = 1;
                    propagate_effects(pre_ptr, pre_n,
                                      ueff_data.data() + eb, static_cast<std::size_t>(ee - eb),
                                      udel_data.data() + db, static_cast<std::size_t>(de - db),
                                      first_uncond,
                                      op_cb, op_ce_end, ~0U);
                }

                // Conditional effects (forward h2 only).
                if (has_ce) {
                    const std::uint32_t cb = op_cb;
                    const std::uint32_t ce_end = op_ce_end;
                    if (cb < ce_end) {
                        active_ces.clear();
                        for (std::uint32_t gci = cb; gci < ce_end; ++gci) {
                            if (ce_inconsistent[gci]) continue;
                            const std::uint32_t ccb = ce_cond_off[gci];
                            const std::uint32_t cce = ce_cond_off[gci + 1];
                            const int* cond_ptr = ce_cond_data.data() + ccb;
                            const std::size_t cond_n = static_cast<std::size_t>(cce - ccb);
                            const bool first_ce = !ce_active[gci];
                            if (!first_ce || fwd.is_clique(cond_ptr, cond_n)) {
                                if (first_ce) ce_active[gci] = 1;
                                active_ces.push_back(static_cast<int>(gci));
                                const std::uint32_t ceb = ce_eff_off[gci];
                                const std::uint32_t cee = ce_eff_off[gci + 1];
                                const std::uint32_t cdb = ce_del_off[gci];
                                const std::uint32_t cde = ce_del_off[gci + 1];
                                propagate_effects(cond_ptr, cond_n,
                                                  ce_eff_data.data() + ceb,
                                                  static_cast<std::size_t>(cee - ceb),
                                                  ce_del_data.data() + cdb,
                                                  static_cast<std::size_t>(cde - cdb),
                                                  first_ce,
                                                  cb, ce_end, gci);
                            }
                        }

                        // Cross-CE pairs (ce1, ce2)
                        std::size_t pair_ticks = 0;
                        for (std::size_t ai = 0; ai < active_ces.size(); ++ai) {
                            const std::uint32_t g1 = static_cast<std::uint32_t>(active_ces[ai]);
                            const int* e1_b = ce_eff_data.data() + ce_eff_off[g1];
                            const int* e1_e = ce_eff_data.data() + ce_eff_off[g1 + 1];
                            const int* a1_b = ce_add_data.data() + ce_add_off[g1];
                            const int* a1_e = ce_add_data.data() + ce_add_off[g1 + 1];
                            const int* c1_b = ce_cond_data.data() + ce_cond_off[g1];
                            const int* c1_e = ce_cond_data.data() + ce_cond_off[g1 + 1];

                            for (std::size_t aj = ai + 1; aj < active_ces.size(); ++aj) {
                                if ((++pair_ticks & 255U) == 0U) {
                                    guard.check_periodic();
                                    const double el = elapsed_h2();
                                    if (el >= time_budget_sec) return false;
                                    if (use_v24_ce_bailout && constraint == nullptr && round_num == 1 &&
                                        el > 0.25 * time_budget_sec) {
                                        return false;
                                    }
                                }
                                const std::uint32_t g2 = static_cast<std::uint32_t>(active_ces[aj]);
                                const int* e2_b = ce_eff_data.data() + ce_eff_off[g2];
                                const int* e2_e = ce_eff_data.data() + ce_eff_off[g2 + 1];
                                const int* a2_b = ce_add_data.data() + ce_add_off[g2];
                                const int* a2_e = ce_add_data.data() + ce_add_off[g2 + 1];
                                const int* c2_b = ce_cond_data.data() + ce_cond_off[g2];
                                const int* c2_e = ce_cond_data.data() + ce_cond_off[g2 + 1];

                                bool any_missing = false;
                                for (const int* p1 = e1_b; p1 != e1_e && !any_missing; ++p1) {
                                    const int e1 = *p1;
                                    for (const int* p2 = e2_b; p2 != e2_e; ++p2) {
                                        const int e2 = *p2;
                                        const int ce2 = comp.comp_lit(e2);
                                        if (ce2 >= 0 && e1 == ce2) continue;
                                        if (e1 >= N &&
                                            std::binary_search(a2_b, a2_e,
                                                               comp.neg_lit_to_fact[static_cast<std::size_t>(e1 - N)])) {
                                            continue;
                                        }
                                        if (e2 >= N &&
                                            std::binary_search(a1_b, a1_e,
                                                               comp.neg_lit_to_fact[static_cast<std::size_t>(e2 - N)])) {
                                            continue;
                                        }
                                        if (constraint && !constraint->test(e1, e2)) continue;
                                        if (!fwd.test(e1, e2)) {
                                            any_missing = true;
                                            break;
                                        }
                                    }
                                }
                                if (!any_missing) continue;

                                bool cond_ok = true;
                                for (const int* p1 = c1_b; p1 != c1_e; ++p1) {
                                    const int cp1 = comp.comp_lit(*p1);
                                    if (cp1 >= 0 && std::binary_search(c2_b, c2_e, cp1)) {
                                        cond_ok = false;
                                        break;
                                    }
                                }
                                if (!cond_ok) continue;
                                if (!fwd.is_bipartite_complete(c1_b, static_cast<std::size_t>(c1_e - c1_b),
                                                               c2_b, static_cast<std::size_t>(c2_e - c2_b))) {
                                    continue;
                                }

                                for (const int* p1 = e1_b; p1 != e1_e; ++p1) {
                                    const int e1 = *p1;
                                    for (const int* p2 = e2_b; p2 != e2_e; ++p2) {
                                        const int e2 = *p2;
                                        const int ce2 = comp.comp_lit(e2);
                                        if (ce2 >= 0 && e1 == ce2) continue;
                                        if (e1 >= N &&
                                            std::binary_search(a2_b, a2_e,
                                                               comp.neg_lit_to_fact[static_cast<std::size_t>(e1 - N)])) {
                                            continue;
                                        }
                                        if (e2 >= N &&
                                            std::binary_search(a1_b, a1_e,
                                                               comp.neg_lit_to_fact[static_cast<std::size_t>(e2 - N)])) {
                                            continue;
                                        }
                                        if (constraint && !constraint->test(e1, e2)) continue;
                                        mark_pair_reachable(fwd, e1, e2, fwd_diag, dt);
                                    }
                                }
                            }
                        }
                    }
                }
            }

            tiles.symmetrize_and_clear(fwd, dt);
            dt.advance_round();

            if (constraint == nullptr && round_num == 1 &&
                (!dt.cur_lits.empty() || dt.cur_diag_dirty) &&
                ((use_v24_ce_bailout && has_ce && elapsed_h2() > 0.25 * time_budget_sec) ||
                 (N > 10000 && elapsed_h2() > 0.40 * time_budget_sec) ||
                 (use_v22_hygiene && num_ops_sz > 60000ULL &&
                  elapsed_h2() > 0.50 * time_budget_sec))) {
                return false;
            }
        }
        return true;
    };

    BitMatrix fwd_reach;
    std::vector<std::uint64_t> fwd_diag;
    if (!run_forward_h2(fwd_reach, fwd_diag, nullptr, nullptr)) {
        return res; // budget exceeded: leave task untouched, computed = false
    }

    if (!fwd_reach.is_clique(goal_lits)) {
        res.computed = true;
        res.proved_unsolvable = true;
        return res;
    }

    // Early-abort unproductive large-N or large-op backward h^2 when forward h^2 pruned almost nothing
    // and mutex density is negligible (< 0.001 over 256 sampled rows).
    if ((N > 10000 || (use_v22_hygiene && num_ops_sz > 60000ULL)) && do_bwd) {
        const int PW = (N + 63) / 64;
        const std::uint64_t last_mask = ((N & 63) == 0) ? ~0ULL : ((1ULL << (N & 63)) - 1ULL);
        int reach_facts = 0;
        for (int w = 0; w < PW; ++w) {
            const std::uint64_t m = (w + 1 == PW) ? last_mask : ~0ULL;
            reach_facts += std::popcount(fwd_diag[static_cast<std::size_t>(w)] & m);
        }
        const int pruned_facts = N - reach_facts;
        if (pruned_facts == 0) {
            int pruned_ops = 0;
            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if (op_inconsistent[static_cast<std::size_t>(op_idx)]) {
                    ++pruned_ops;
                } else {
                    const std::uint32_t pb = pre_off[static_cast<std::size_t>(op_idx)];
                    const std::uint32_t pe = pre_off[static_cast<std::size_t>(op_idx + 1)];
                    if (!fwd_reach.is_clique(pre_data.data() + pb,
                                             static_cast<std::size_t>(pe - pb))) {
                        ++pruned_ops;
                    }
                }
            }
            if (static_cast<std::size_t>(pruned_ops) * 100ULL < num_ops_sz) {
                constexpr int kSamples = 256;
                std::size_t mutex_cnt = 0;
                for (int s = 0; s < kSamples; ++s) {
                    const int fs = static_cast<int>(
                        (static_cast<std::size_t>(s) * static_cast<std::size_t>(N)) /
                        static_cast<std::size_t>(kSamples));
                    const std::uint64_t* rfs = fwd_reach.row(fs);
                    int rcnt = 0;
                    for (int w = 0; w < PW; ++w) {
                        const std::uint64_t m = (w + 1 == PW) ? last_mask : ~0ULL;
                        rcnt += std::popcount(rfs[w] & m);
                    }
                    mutex_cnt += static_cast<std::size_t>(N - rcnt);
                }
                const std::size_t total_sampled =
                    static_cast<std::size_t>(kSamples) * static_cast<std::size_t>(N);
                if (mutex_cnt * 1000ULL < total_sampled) {
                    do_bwd = false;
                }
            }
        }
    }

    // Backward h2 (both STRIPS and CE-safe over-approximating regression when allow_ce_backward).
    // Preserve completed forward/Pass-1 work if backward or Pass 2 times out!
    BitMatrix bwd_tightened;
    std::vector<std::uint32_t> post_req_off;
    std::vector<int> post_req_data;
    bool bwd_completed = false;

    if (do_bwd) {
        std::vector<std::uint32_t> touched_off(static_cast<std::size_t>(num_ops) + 1, 0);
        std::vector<int> touched_data;
        touched_data.reserve(udel_data.size() + (has_ce ? ce_del_data.size() : 0ULL));
        post_req_off.assign(static_cast<std::size_t>(num_ops) + 1, 0);
        post_req_data.reserve(pre_data.size() + ueff_data.size());

        std::vector<int> bwd_empty_post_ops;
        std::vector<std::uint8_t> op_fwd_ok(static_cast<std::size_t>(num_ops), 0);
        std::vector<std::uint32_t> active_ce_idx;
        std::vector<int> tmp_touched;
        std::vector<int> tmp_post_req;
        bool bwd_setup_ok = true;
        const double bwd_setup_start_el = elapsed_h2();

        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if ((op_idx & 255) == 0) {
                guard.check_periodic();
                const double el = elapsed_h2();
                if (el >= time_budget_sec ||
                    (use_v24_ce_bailout && has_ce &&
                     (el - bwd_setup_start_el) > 0.25 * time_budget_sec)) {
                    bwd_setup_ok = false;
                    break;
                }
            }
            const std::uint32_t pb = pre_off[static_cast<std::size_t>(op_idx)];
            const std::uint32_t pe = pre_off[static_cast<std::size_t>(op_idx + 1)];
            if (op_inconsistent[static_cast<std::size_t>(op_idx)] ||
                !fwd_reach.is_clique(pre_data.data() + pb, static_cast<std::size_t>(pe - pb))) {
                touched_off[static_cast<std::size_t>(op_idx + 1)] =
                    static_cast<std::uint32_t>(touched_data.size());
                post_req_off[static_cast<std::size_t>(op_idx + 1)] =
                    static_cast<std::uint32_t>(post_req_data.size());
                continue;
            }

            active_ce_idx.clear();
            if (has_ce) {
                const std::uint32_t cb = op_ce_off[static_cast<std::size_t>(op_idx)];
                const std::uint32_t ce_end = op_ce_off[static_cast<std::size_t>(op_idx + 1)];
                for (std::uint32_t gci = cb; gci < ce_end; ++gci) {
                    if (ce_inconsistent[gci]) continue;
                    const std::uint32_t ccb = ce_cond_off[gci];
                    const std::uint32_t cce = ce_cond_off[gci + 1];
                    if (fwd_reach.is_clique(ce_cond_data.data() + ccb,
                                            static_cast<std::size_t>(cce - ccb))) {
                        active_ce_idx.push_back(gci);
                    }
                }
            }

            // Exact asymmetric touched set under compressed literals:
            // udel_data U active_ces.ce_del_data covers all literals falsifiable by o
            // (including exact_one group facts deleted by o).
            tmp_touched.clear();
            const std::uint32_t udb = udel_off[static_cast<std::size_t>(op_idx)];
            const std::uint32_t ude = udel_off[static_cast<std::size_t>(op_idx + 1)];
            tmp_touched.insert(tmp_touched.end(), udel_data.data() + udb, udel_data.data() + ude);
            for (std::uint32_t gci : active_ce_idx) {
                const std::uint32_t cdb = ce_del_off[gci];
                const std::uint32_t cde = ce_del_off[gci + 1];
                tmp_touched.insert(tmp_touched.end(), ce_del_data.data() + cdb,
                                   ce_del_data.data() + cde);
            }
            std::sort(tmp_touched.begin(), tmp_touched.end());
            tmp_touched.erase(std::unique(tmp_touched.begin(), tmp_touched.end()), tmp_touched.end());

            // safe_post_req(o):
            //   - unconditional positive add e < N ALWAYS survives (add-after-delete wins)
            //   - unconditional negative eff e >= N survives iff NO active CE adds fact(e)
            //   - precondition p in pre(o) \ touched(o) persists untouched
            tmp_post_req.clear();
            const std::uint32_t ueb = ueff_off[static_cast<std::size_t>(op_idx)];
            const std::uint32_t uee = ueff_off[static_cast<std::size_t>(op_idx + 1)];
            for (std::uint32_t ei = ueb; ei < uee; ++ei) {
                const int e = ueff_data[ei];
                if (e < N) {
                    tmp_post_req.push_back(e);
                } else {
                    const int f = comp.neg_lit_to_fact[static_cast<std::size_t>(e - N)];
                    bool overridden_by_ce = false;
                    for (std::uint32_t gci : active_ce_idx) {
                        const int* ab = ce_add_data.data() + ce_add_off[gci];
                        const int* ae = ce_add_data.data() + ce_add_off[gci + 1];
                        if (std::binary_search(ab, ae, f)) {
                            overridden_by_ce = true;
                            break;
                        }
                    }
                    if (!overridden_by_ce) {
                        tmp_post_req.push_back(e);
                    }
                }
            }
            for (std::uint32_t pi = pb; pi < pe; ++pi) {
                const int p = pre_data[pi];
                if (!std::binary_search(tmp_touched.begin(), tmp_touched.end(), p)) {
                    tmp_post_req.push_back(p);
                }
            }
            std::sort(tmp_post_req.begin(), tmp_post_req.end());
            tmp_post_req.erase(std::unique(tmp_post_req.begin(), tmp_post_req.end()),
                               tmp_post_req.end());

            touched_data.insert(touched_data.end(), tmp_touched.begin(), tmp_touched.end());
            touched_off[static_cast<std::size_t>(op_idx + 1)] =
                static_cast<std::uint32_t>(touched_data.size());
            post_req_data.insert(post_req_data.end(), tmp_post_req.begin(), tmp_post_req.end());
            post_req_off[static_cast<std::size_t>(op_idx + 1)] =
                static_cast<std::uint32_t>(post_req_data.size());

            if (!tmp_touched.empty()) {
                op_fwd_ok[static_cast<std::size_t>(op_idx)] = 1;
                if (tmp_post_req.empty()) {
                    bwd_empty_post_ops.push_back(op_idx);
                }
            }
        }

        if (bwd_setup_ok) {
            // Build flat CSR bwd_lit_to_ops.
            std::vector<std::uint32_t> bwd_lit_op_off(static_cast<std::size_t>(L) + 1, 0);
            for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                if (!op_fwd_ok[static_cast<std::size_t>(op_idx)]) continue;
                const std::uint32_t qb = post_req_off[static_cast<std::size_t>(op_idx)];
                const std::uint32_t qe = post_req_off[static_cast<std::size_t>(op_idx + 1)];
                for (std::uint32_t qi = qb; qi < qe; ++qi) {
                    ++bwd_lit_op_off[static_cast<std::size_t>(post_req_data[qi] + 1)];
                }
            }
            for (int l = 0; l < L; ++l) {
                bwd_lit_op_off[static_cast<std::size_t>(l + 1)] +=
                    bwd_lit_op_off[static_cast<std::size_t>(l)];
            }
            std::vector<int> bwd_lit_op_data(bwd_lit_op_off.back(), 0);
            {
                std::vector<std::uint32_t> wpos = bwd_lit_op_off;
                for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                    if (!op_fwd_ok[static_cast<std::size_t>(op_idx)]) continue;
                    const std::uint32_t qb = post_req_off[static_cast<std::size_t>(op_idx)];
                    const std::uint32_t qe = post_req_off[static_cast<std::size_t>(op_idx + 1)];
                    for (std::uint32_t qi = qb; qi < qe; ++qi) {
                        const std::size_t q = static_cast<std::size_t>(post_req_data[qi]);
                        bwd_lit_op_data[wpos[q]++] = op_idx;
                    }
                }
            }

            auto run_backward_h2 = [&](const BitMatrix& fwd,
                                       const std::vector<std::uint64_t>& fwd_d,
                                       BitMatrix& bwd,
                                       std::vector<std::uint64_t>& bwd_diag) -> bool {
                bwd = BitMatrix(L, W);
                bwd_diag.assign(static_cast<std::size_t>(W), 0ULL);

                DirtyTracker dt;
                dt.init(L, W);
                DirtyTileTracker tiles;
                tiles.init(L, W);
                const int WW = dt.WW;

                std::vector<std::uint64_t> goal_compat = fwd_d;
                for (int g : goal_lits) {
                    const std::uint64_t* fg = fwd.row(g);
                    for (int w = 0; w < W; ++w) {
                        goal_compat[static_cast<std::size_t>(w)] &= fg[w];
                    }
                }

                bool bwd_has_any_diag = false;

                // Round-0 init: skip redundant dt.mark_cur_word() calls because round-0 ops all first_fire.
                for (int w = 0; w < W; ++w) {
                    std::uint64_t bits = goal_compat[static_cast<std::size_t>(w)];
                    const int base = w << 6;
                    while (bits != 0ULL) {
                        const int b = std::countr_zero(bits);
                        bits &= (bits - 1ULL);
                        const int l = base + b;
                        const std::uint64_t* fl = fwd.row(l);
                        std::uint64_t* bl = bwd.row(l);
                        for (int k = 0; k < W; ++k) {
                            bl[k] = fl[k] & goal_compat[static_cast<std::size_t>(k)];
                        }
                        dt.mark_cur_lit_only(l);
                        bwd_diag[static_cast<std::size_t>(w)] |= (1ULL << b);
                        dt.cur_diag_dirty = true;
                        bwd_has_any_diag = true;
                    }
                }

                std::vector<std::uint8_t> op_queued(static_cast<std::size_t>(num_ops), 0);
                std::vector<std::uint8_t> op_active(static_cast<std::size_t>(num_ops), 0);
                std::vector<int> op_vt_beg(static_cast<std::size_t>(num_ops), -1);
                std::vector<int> op_vt_end(static_cast<std::size_t>(num_ops), 0);
                std::vector<int> vt_pool;
                vt_pool.reserve(static_cast<std::size_t>(num_ops) * 4ULL);
                std::vector<int> dirty_ops;
                dirty_ops.reserve(static_cast<std::size_t>(num_ops));
                std::vector<std::uint64_t> target_mask(static_cast<std::size_t>(W), 0ULL);
                std::vector<std::uint64_t> op_wm(static_cast<std::size_t>(WW), 0ULL);
                std::vector<std::uint64_t> scratch_not_touched(static_cast<std::size_t>(W), ~0ULL);

                const double bwd_start_el = elapsed_h2();
                int bwd_round_num = 0;
                while (true) {
                    ++bwd_round_num;
                    dirty_ops.clear();
                    if (dt.cur_diag_dirty) {
                        for (int op_idx : bwd_empty_post_ops) {
                            if (!op_fwd_ok[static_cast<std::size_t>(op_idx)]) continue;
                            if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                                op_queued[static_cast<std::size_t>(op_idx)] = 1;
                                dirty_ops.push_back(op_idx);
                            }
                        }
                    }
                    for (int l : dt.cur_lits) {
                        const std::uint32_t lb = bwd_lit_op_off[static_cast<std::size_t>(l)];
                        const std::uint32_t le = bwd_lit_op_off[static_cast<std::size_t>(l + 1)];
                        for (std::uint32_t idx = lb; idx < le; ++idx) {
                            const int op_idx = bwd_lit_op_data[idx];
                            if (!op_fwd_ok[static_cast<std::size_t>(op_idx)]) continue;
                            if (!op_queued[static_cast<std::size_t>(op_idx)]) {
                                op_queued[static_cast<std::size_t>(op_idx)] = 1;
                                dirty_ops.push_back(op_idx);
                            }
                        }
                    }
                    if (dirty_ops.empty()) break;

                    for (int op_idx : dirty_ops) {
                        op_queued[static_cast<std::size_t>(op_idx)] = 0;
                    }

                    for (std::size_t di = 0; di < dirty_ops.size(); ++di) {
                        if ((di & 63U) == 0U) {
                            guard.check_periodic();
                            const double el = elapsed_h2();
                            if (el >= time_budget_sec) return false;
                            if (use_v24_ce_bailout && has_ce && bwd_round_num == 1 &&
                                (el - bwd_start_el) > 0.25 * time_budget_sec) {
                                return false;
                            }
                            if (tiles.needs_flush()) {
                                tiles.symmetrize_and_clear(bwd, dt);
                            }
                        }
                        const int op_idx = dirty_ops[di];
                        const std::uint32_t pb = pre_off[static_cast<std::size_t>(op_idx)];
                        const std::uint32_t pe = pre_off[static_cast<std::size_t>(op_idx + 1)];
                        const int* pre_ptr = pre_data.data() + pb;
                        const std::size_t pre_n = static_cast<std::size_t>(pe - pb);

                        const std::uint32_t qb = post_req_off[static_cast<std::size_t>(op_idx)];
                        const std::uint32_t qe = post_req_off[static_cast<std::size_t>(op_idx + 1)];
                        const int* post_ptr = post_req_data.data() + qb;
                        const std::size_t post_n = static_cast<std::size_t>(qe - qb);

                        const std::uint32_t tb = touched_off[static_cast<std::size_t>(op_idx)];
                        const std::uint32_t te = touched_off[static_cast<std::size_t>(op_idx + 1)];
                        const int* touch_ptr = touched_data.data() + tb;
                        const std::size_t touch_n = static_cast<std::size_t>(te - tb);

                        const bool first_fire = !op_active[static_cast<std::size_t>(op_idx)];

                        if (first_fire) {
                            if (!fwd.is_clique(pre_ptr, pre_n)) continue;
                            if (post_n == 0) {
                                if (!bwd_has_any_diag) continue;
                            } else {
                                if (!bwd.is_clique(post_ptr, post_n)) continue;
                            }

                            // Precompute valid_touched once for this operator under immutable `fwd`.
                            const int vtb = static_cast<int>(vt_pool.size());
                            for (std::size_t ti = 0; ti < touch_n; ++ti) {
                                const int tl = touch_ptr[ti];
                                if (((fwd_d[static_cast<std::size_t>(tl >> 6)] >> (tl & 63)) & 1ULL) == 0ULL) {
                                    continue;
                                }
                                bool ok = true;
                                const std::uint64_t* frl = fwd.row(tl);
                                for (std::size_t pi = 0; pi < pre_n; ++pi) {
                                    const int p = pre_ptr[pi];
                                    if (((frl[static_cast<std::size_t>(p >> 6)] >> (p & 63)) & 1ULL) == 0ULL) {
                                        ok = false;
                                        break;
                                    }
                                }
                                if (ok) vt_pool.push_back(tl);
                            }
                            const int vte = static_cast<int>(vt_pool.size());
                            op_vt_beg[static_cast<std::size_t>(op_idx)] = vtb;
                            op_vt_end[static_cast<std::size_t>(op_idx)] = vte;
                            op_active[static_cast<std::size_t>(op_idx)] = 1;
                            if (vtb >= vte) continue;

                            // Mark valid_touched x valid_touched pairs reachable in bwd (subject to fwd).
                            for (int ti = vtb; ti < vte; ++ti) {
                                const int t1 = vt_pool[static_cast<std::size_t>(ti)];
                                const std::uint64_t* ft1 = fwd.row(t1);
                                for (int tj = ti; tj < vte; ++tj) {
                                    const int t2 = vt_pool[static_cast<std::size_t>(tj)];
                                    if (((ft1[static_cast<std::size_t>(t2 >> 6)] >> (t2 & 63)) & 1ULL) != 0ULL) {
                                        mark_pair_reachable(bwd, t1, t2, bwd_diag, dt);
                                    }
                                }
                            }

                            // Full-word persistence scan on first activation.
                            if (post_n == 0) {
                                std::memcpy(target_mask.data(), bwd_diag.data(),
                                            static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                            } else {
                                std::memcpy(target_mask.data(), bwd.row(post_ptr[0]),
                                            static_cast<std::size_t>(W) * sizeof(std::uint64_t));
                                for (std::size_t qi = 1; qi < post_n; ++qi) {
                                    const std::uint64_t* brq = bwd.row(post_ptr[qi]);
                                    for (int w = 0; w < W; ++w) {
                                        target_mask[static_cast<std::size_t>(w)] &= brq[w];
                                    }
                                }
                            }
                            for (std::size_t pi = 0; pi < pre_n; ++pi) {
                                const std::uint64_t* frp = fwd.row(pre_ptr[pi]);
                                for (int w = 0; w < W; ++w) {
                                    target_mask[static_cast<std::size_t>(w)] &= frp[w];
                                }
                            }
                            for (std::size_t ti = 0; ti < touch_n; ++ti) {
                                const int t = touch_ptr[ti];
                                target_mask[static_cast<std::size_t>(t >> 6)] &= ~(1ULL << (t & 63));
                            }
                            for (int ti = vtb; ti < vte; ++ti) {
                                const int tl = vt_pool[static_cast<std::size_t>(ti)];
                                const std::uint64_t* frl = fwd.row(tl);
                                for (int w = 0; w < W; ++w) {
                                    const std::uint64_t val = target_mask[static_cast<std::size_t>(w)] & frl[w];
                                    if (val != 0ULL) {
                                        or_word_deferred(bwd, tl, w, val, bwd_diag, dt, tiles);
                                    }
                                }
                            }
                            continue;
                        }

                        // Incremental sparse word-delta scan on subsequent activations.
                        const int vtb = op_vt_beg[static_cast<std::size_t>(op_idx)];
                        const int vte = op_vt_end[static_cast<std::size_t>(op_idx)];
                        if (vtb >= vte) continue;

                        if (post_n == 0) {
                            if (!dt.cur_diag_dirty) continue;
                            for (int ww = 0; ww < WW; ++ww) {
                                op_wm[static_cast<std::size_t>(ww)] = dt.cur_diag_dw[static_cast<std::size_t>(ww)];
                            }
                        } else {
                            std::fill(op_wm.begin(), op_wm.end(), 0ULL);
                            for (std::size_t qi = 0; qi < post_n; ++qi) {
                                const int q = post_ptr[qi];
                                if (!dt.cur_d[static_cast<std::size_t>(q)]) continue;
                                const std::uint64_t* qdw =
                                    dt.cur_dw.data() + static_cast<std::size_t>(q) * static_cast<std::size_t>(WW);
                                for (int ww = 0; ww < WW; ++ww) {
                                    op_wm[static_cast<std::size_t>(ww)] |= qdw[ww];
                                }
                            }
                        }

                        for (std::size_t ti = 0; ti < touch_n; ++ti) {
                            const int t = touch_ptr[ti];
                            scratch_not_touched[static_cast<std::size_t>(t >> 6)] &= ~(1ULL << (t & 63));
                        }

                        for (int ww = 0; ww < WW; ++ww) {
                            std::uint64_t wm = op_wm[static_cast<std::size_t>(ww)];
                            while (wm != 0ULL) {
                                const int w = (ww << 6) + std::countr_zero(wm);
                                wm &= (wm - 1ULL);
                                std::uint64_t val =
                                    (post_n == 0)
                                        ? bwd_diag[static_cast<std::size_t>(w)]
                                        : bwd.row(post_ptr[0])[w];
                                for (std::size_t qi = 1; qi < post_n && val != 0ULL; ++qi) {
                                    val &= bwd.row(post_ptr[qi])[w];
                                }
                                if (val == 0ULL) continue;
                                val &= scratch_not_touched[static_cast<std::size_t>(w)];
                                if (val == 0ULL) continue;
                                for (std::size_t pi = 0; pi < pre_n; ++pi) {
                                    val &= fwd.row(pre_ptr[pi])[w];
                                    if (val == 0ULL) break;
                                }
                                if (val == 0ULL) continue;
                                for (int ti = vtb; ti < vte; ++ti) {
                                    const int tl = vt_pool[static_cast<std::size_t>(ti)];
                                    const std::uint64_t vl = val & fwd.row(tl)[w];
                                    if (vl != 0ULL) {
                                        or_word_deferred(bwd, tl, w, vl, bwd_diag, dt, tiles);
                                    }
                                }
                            }
                        }

                        for (std::size_t ti = 0; ti < touch_n; ++ti) {
                            const int t = touch_ptr[ti];
                            scratch_not_touched[static_cast<std::size_t>(t >> 6)] = ~0ULL;
                        }
                    }

                    tiles.symmetrize_and_clear(bwd, dt);
                    if (dt.nxt_diag_dirty) bwd_has_any_diag = true;
                    dt.advance_round();
                    if (use_v24_ce_bailout && has_ce && bwd_round_num == 1 &&
                        (!dt.cur_lits.empty() || dt.cur_diag_dirty) &&
                        (elapsed_h2() - bwd_start_el) > 0.25 * time_budget_sec) {
                        return false;
                    }
                }
                return true;
            };

            BitMatrix bwd_reach;
            std::vector<std::uint64_t> bwd_diag;
            if (run_backward_h2(fwd_reach, fwd_diag, bwd_reach, bwd_diag)) {
                if (!bwd_reach.is_clique_with_mask(init_lits, init_mask)) {
                    res.computed = true;
                    res.proved_unsolvable = true;
                    return res;
                }

                bwd_tightened = std::move(bwd_reach);
                bwd_completed = true;

                // Second forward-backward tightening pass: skip completely when N > 8000,
                // never hold 4 matrices live, and preserve Pass 1 (or Pass 2a) on timeout!
                if (N <= 8000 && allow_pass2_mem &&
                    elapsed_h2() < std::min(time_budget_sec * 0.45, 0.80)) {
                    BitMatrix fwd2;
                    std::vector<std::uint64_t> fwd2_diag;
                    if (run_forward_h2(fwd2, fwd2_diag, &bwd_tightened, &bwd_diag)) {
                        if (!fwd2.is_clique(goal_lits)) {
                            res.computed = true;
                            res.proved_unsolvable = true;
                            return res;
                        }
                        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
                            if (op_fwd_ok[static_cast<std::size_t>(op_idx)]) {
                                const std::uint32_t pb = pre_off[static_cast<std::size_t>(op_idx)];
                                const std::uint32_t pe = pre_off[static_cast<std::size_t>(op_idx + 1)];
                                if (!fwd2.is_clique(pre_data.data() + pb,
                                                    static_cast<std::size_t>(pe - pb))) {
                                    op_fwd_ok[static_cast<std::size_t>(op_idx)] = 0;
                                }
                            }
                        }
                        if (elapsed_h2() < time_budget_sec * 0.6) {
                            // Free Pass 1 bwd_tightened BEFORE allocating bwd2 (max 3 matrices live).
                            // fwd2 is already constrained by bwd_tightened, so if bwd2 times out,
                            // falling back to fwd2 is 100% sound and strictly tighter than Pass 1!
                            bwd_tightened = BitMatrix();
                            BitMatrix bwd2;
                            std::vector<std::uint64_t> bwd2_diag;
                            if (run_backward_h2(fwd2, fwd2_diag, bwd2, bwd2_diag)) {
                                if (!bwd2.is_clique_with_mask(init_lits, init_mask)) {
                                    res.computed = true;
                                    res.proved_unsolvable = true;
                                    return res;
                                }
                                bwd_tightened = std::move(bwd2);
                            } else {
                                bwd_tightened = std::move(fwd2);
                            }
                        } else {
                            bwd_tightened = std::move(fwd2);
                        }
                    }
                }
            }
            // If Pass 1 run_backward_h2 timed out, bwd_completed remains false ->
            // cleanly fall back to forward-only compaction + mutex cliques from fwd_reach!
        }
    }

    const bool have_bwd = bwd_completed;
    // CRITICAL SOUNDNESS RULE when has_ce == true:
    // NEVER compact away a forward-reachable fact based on backward-h^2!
    const BitMatrix& fact_reach = (have_bwd && !has_ce) ? bwd_tightened : fwd_reach;
    const BitMatrix& op_reach = have_bwd ? bwd_tightened : fwd_reach;

    // Determine surviving base facts and operators.
    std::vector<int> old_to_new_fact(static_cast<std::size_t>(N), -1);
    std::vector<int> new_to_old_fact;
    new_to_old_fact.reserve(static_cast<std::size_t>(N));
    for (int f = 0; f < N; ++f) {
        if (fact_reach.test(f, f)) {
            old_to_new_fact[static_cast<std::size_t>(f)] = static_cast<int>(new_to_old_fact.size());
            new_to_old_fact.push_back(f);
        }
    }
    const int new_N = static_cast<int>(new_to_old_fact.size());

    std::vector<std::uint8_t> keep_op(static_cast<std::size_t>(num_ops), 0);
    int new_num_ops = 0;
    for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
        if (op_inconsistent[static_cast<std::size_t>(op_idx)]) continue;
        const std::uint32_t pb = pre_off[static_cast<std::size_t>(op_idx)];
        const std::uint32_t pe = pre_off[static_cast<std::size_t>(op_idx + 1)];
        if (!op_reach.is_clique(pre_data.data() + pb, static_cast<std::size_t>(pe - pb))) continue;
        if (have_bwd) {
            const std::uint32_t qb = post_req_off[static_cast<std::size_t>(op_idx)];
            const std::uint32_t qe = post_req_off[static_cast<std::size_t>(op_idx + 1)];
            if (!bwd_tightened.is_clique(post_req_data.data() + qb,
                                         static_cast<std::size_t>(qe - qb))) {
                continue;
            }
        }
        keep_op[static_cast<std::size_t>(op_idx)] = 1;
        ++new_num_ops;
    }

    // Extract maximal mutex cliques (size >= 2) of positive base facts using post-compaction IDs.
    // Strictly use unconstrained forward h^2 (fwd_reach) so dead-end-only pairs are never treated as mutex.
    std::vector<std::vector<int>> cliques;
    if (new_N >= 2) {
        if (N > 4096) {
            // Large-N direct word-wise greedy clique extraction on fwd_reach (ZERO mutex_adj allocation!).
            const int PW = (N + 63) / 64;
            std::vector<std::uint64_t> alive_pos_mask(static_cast<std::size_t>(PW), 0ULL);
            for (int i = 0; i < new_N; ++i) {
                const int old_f = new_to_old_fact[static_cast<std::size_t>(i)];
                alive_pos_mask[static_cast<std::size_t>(old_f >> 6)] |= (1ULL << (old_f & 63));
            }

            const double greedy_stop_time = elapsed_h2() + 0.50;
            std::vector<std::uint8_t> covered(static_cast<std::size_t>(new_N), 0);
            std::vector<std::uint64_t> cand_w(static_cast<std::size_t>(PW), 0ULL);
            std::vector<int> g;

            for (int i = 0; i < new_N; ++i) {
                if ((i & 31) == 0) {
                    guard.check_periodic();
                    if (elapsed_h2() >= greedy_stop_time) break;
                }
                if (covered[static_cast<std::size_t>(i)]) continue;
                const int fi = new_to_old_fact[static_cast<std::size_t>(i)];
                const std::uint64_t* rfi = fwd_reach.row(fi);
                bool has_nbr = false;
                for (int w = 0; w < PW; ++w) {
                    const std::uint64_t m = (~rfi[w]) & alive_pos_mask[static_cast<std::size_t>(w)];
                    cand_w[static_cast<std::size_t>(w)] = m;
                    if (m != 0ULL) has_nbr = true;
                }
                if (!has_nbr) continue;

                g.clear();
                g.push_back(i);
                while (true) {
                    int best_fu = -1;
                    int best_deg = -1;
                    int checked = 0;
                    constexpr int kMaxCandCheck = 8;
                    for (int w = 0; w < PW && checked < kMaxCandCheck; ++w) {
                        std::uint64_t bits = cand_w[static_cast<std::size_t>(w)];
                        const int base = w << 6;
                        while (bits != 0ULL && checked < kMaxCandCheck) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int fu = base + b;
                            ++checked;
                            const std::uint64_t* rfu = fwd_reach.row(fu);
                            int deg = 0;
                            for (int m = 0; m < PW; ++m) {
                                deg += std::popcount(cand_w[static_cast<std::size_t>(m)] & (~rfu[m]));
                            }
                            if (deg > best_deg) {
                                best_deg = deg;
                                best_fu = fu;
                            }
                        }
                    }
                    if (best_fu < 0) break;
                    const int nu = old_to_new_fact[static_cast<std::size_t>(best_fu)];
                    g.push_back(nu);
                    const std::uint64_t* rbest = fwd_reach.row(best_fu);
                    for (int w = 0; w < PW; ++w) {
                        cand_w[static_cast<std::size_t>(w)] &= (~rbest[w]);
                    }
                }
                if (g.size() >= 2) {
                    std::sort(g.begin(), g.end());
                    for (int v : g) covered[static_cast<std::size_t>(v)] = 1;
                    cliques.push_back(g);
                }
            }
            std::sort(cliques.begin(), cliques.end());
            cliques.erase(std::unique(cliques.begin(), cliques.end()), cliques.end());
        } else {
            // Small/medium N (<= 4096): compact mutex_adj + Bron-Kerbosch with greedy fallback.
            const int KW = (new_N + 63) / 64;
            BitMatrix mutex_adj(new_N, KW);
            bool any_edge = false;
            bool adj_ok = true;
            const double adj_stop_time = std::max(time_budget_sec * 0.92, elapsed_h2() + 0.15);
            for (int i = 0; i < new_N; ++i) {
                if ((i & 63) == 0) {
                    guard.check_periodic();
                    if (elapsed_h2() >= adj_stop_time) {
                        adj_ok = false;
                        break;
                    }
                }
                const int fi = new_to_old_fact[static_cast<std::size_t>(i)];
                const std::uint64_t* ri = fwd_reach.row(fi);
                for (int j = i + 1; j < new_N; ++j) {
                    const int fj = new_to_old_fact[static_cast<std::size_t>(j)];
                    if (((ri[static_cast<std::size_t>(fj >> 6)] >> (fj & 63)) & 1ULL) == 0ULL) {
                        mutex_adj.set_symmetric(i, j);
                        any_edge = true;
                    }
                }
            }

            if (adj_ok && any_edge) {
                constexpr std::size_t kMaxCliques = 8192;
                constexpr std::size_t kMaxBkSteps = 80000;
                const double clique_stop_time = std::max(time_budget_sec * 0.85, elapsed_h2() + 0.10);

                std::size_t bk_steps = 0;
                bool bk_stopped = false;
                std::vector<std::uint8_t> covered(static_cast<std::size_t>(new_N), 0);

                struct BitSet {
                    std::vector<std::uint64_t> w;
                    explicit BitSet(int words) : w(static_cast<std::size_t>(words), 0ULL) {}
                    bool empty() const noexcept {
                        for (std::uint64_t x : w) {
                            if (x != 0ULL) return false;
                        }
                        return true;
                    }
                    int count_intersect(const std::uint64_t* row) const noexcept {
                        int c = 0;
                        for (std::size_t i = 0; i < w.size(); ++i) {
                            c += std::popcount(w[i] & row[i]);
                        }
                        return c;
                    }
                    void set(int b) noexcept {
                        w[static_cast<std::size_t>(b >> 6)] |= (1ULL << (b & 63));
                    }
                    void clear(int b) noexcept {
                        w[static_cast<std::size_t>(b >> 6)] &= ~(1ULL << (b & 63));
                    }
                };

                std::vector<int> cur_R;
                auto bron_kerbosch = [&](auto& self, BitSet P, BitSet X) -> void {
                    if (bk_stopped) return;
                    if ((++bk_steps & 255U) == 0U) {
                        guard.check_periodic();
                        if (elapsed_h2() >= clique_stop_time || bk_steps >= kMaxBkSteps ||
                            cliques.size() >= kMaxCliques) {
                            bk_stopped = true;
                            return;
                        }
                    }
                    if (P.empty() && X.empty()) {
                        if (cur_R.size() >= 2) {
                            std::vector<int> g = cur_R;
                            std::sort(g.begin(), g.end());
                            for (int v : g) covered[static_cast<std::size_t>(v)] = 1;
                            cliques.push_back(std::move(g));
                        }
                        return;
                    }

                    int pivot = -1;
                    int best_deg = -1;
                    auto check_pivot_set = [&](const BitSet& bs) {
                        for (int wi = 0; wi < KW; ++wi) {
                            std::uint64_t bits = bs.w[static_cast<std::size_t>(wi)];
                            const int base = wi << 6;
                            while (bits != 0ULL) {
                                const int b = std::countr_zero(bits);
                                bits &= (bits - 1ULL);
                                const int u = base + b;
                                const int deg = P.count_intersect(mutex_adj.row(u));
                                if (deg > best_deg) {
                                    best_deg = deg;
                                    pivot = u;
                                }
                            }
                        }
                    };
                    check_pivot_set(P);
                    check_pivot_set(X);

                    BitSet cands = P;
                    if (pivot >= 0) {
                        const std::uint64_t* rp = mutex_adj.row(pivot);
                        for (int wi = 0; wi < KW; ++wi) {
                            cands.w[static_cast<std::size_t>(wi)] &= ~rp[wi];
                        }
                    }

                    for (int wi = 0; wi < KW; ++wi) {
                        std::uint64_t bits = cands.w[static_cast<std::size_t>(wi)];
                        const int base = wi << 6;
                        while (bits != 0ULL) {
                            const int b = std::countr_zero(bits);
                            bits &= (bits - 1ULL);
                            const int v = base + b;

                            const std::uint64_t* rv = mutex_adj.row(v);
                            BitSet nextP(KW);
                            BitSet nextX(KW);
                            for (int k = 0; k < KW; ++k) {
                                nextP.w[static_cast<std::size_t>(k)] = P.w[static_cast<std::size_t>(k)] & rv[k];
                                nextX.w[static_cast<std::size_t>(k)] = X.w[static_cast<std::size_t>(k)] & rv[k];
                            }
                            cur_R.push_back(v);
                            self(self, std::move(nextP), std::move(nextX));
                            cur_R.pop_back();
                            if (bk_stopped) return;

                            P.clear(v);
                            X.set(v);
                        }
                    }
                };

                BitSet initP(KW);
                BitSet initX(KW);
                for (int i = 0; i < new_N; ++i) {
                    bool has_nbr = false;
                    const std::uint64_t* ri = mutex_adj.row(i);
                    for (int k = 0; k < KW; ++k) {
                        if (ri[k] != 0ULL) {
                            has_nbr = true;
                            break;
                        }
                    }
                    if (has_nbr) initP.set(i);
                }
                if (!initP.empty()) {
                    bron_kerbosch(bron_kerbosch, std::move(initP), std::move(initX));
                }

                if (bk_stopped) {
                    const double greedy_stop_time = std::max(time_budget_sec * 0.95, elapsed_h2() + 0.15);
                    std::vector<std::uint64_t> cand_w(static_cast<std::size_t>(KW));
                    for (int i = 0; i < new_N; ++i) {
                        if ((i & 31) == 0) {
                            guard.check_periodic();
                            if (elapsed_h2() >= greedy_stop_time) break;
                        }
                        if (covered[static_cast<std::size_t>(i)]) continue;
                        const std::uint64_t* ri = mutex_adj.row(i);
                        bool has_nbr = false;
                        for (int k = 0; k < KW; ++k) {
                            cand_w[static_cast<std::size_t>(k)] = ri[k];
                            if (ri[k] != 0ULL) has_nbr = true;
                        }
                        if (!has_nbr) continue;

                        std::vector<int> g;
                        g.push_back(i);
                        while (true) {
                            int best_u = -1;
                            int best_deg = -1;
                            for (int k = 0; k < KW; ++k) {
                                std::uint64_t bits = cand_w[static_cast<std::size_t>(k)];
                                const int base = k << 6;
                                while (bits != 0ULL) {
                                    const int b = std::countr_zero(bits);
                                    bits &= (bits - 1ULL);
                                    const int u = base + b;
                                    const std::uint64_t* ru = mutex_adj.row(u);
                                    int deg = 0;
                                    for (int m = 0; m < KW; ++m) {
                                        deg += std::popcount(cand_w[static_cast<std::size_t>(m)] & ru[m]);
                                    }
                                    if (deg > best_deg) {
                                        best_deg = deg;
                                        best_u = u;
                                    }
                                }
                            }
                            if (best_u < 0) break;
                            g.push_back(best_u);
                            const std::uint64_t* rbest = mutex_adj.row(best_u);
                            for (int k = 0; k < KW; ++k) {
                                cand_w[static_cast<std::size_t>(k)] &= rbest[k];
                            }
                        }
                        if (g.size() >= 2) {
                            std::sort(g.begin(), g.end());
                            for (int v : g) covered[static_cast<std::size_t>(v)] = 1;
                            cliques.push_back(std::move(g));
                        }
                    }
                }

                std::sort(cliques.begin(), cliques.end());
                cliques.erase(std::unique(cliques.begin(), cliques.end()), cliques.end());
            }
        }
    }

    // Extract sound backward-only h^2 dead-end unit literals and literal pairs
    // in canonical post-compaction literal IDs ([0, new_N) = pos, [new_N, 2*new_N) = neg).
    std::vector<int> dead_end_units;
    std::vector<std::pair<int, int>> dead_end_pairs;
    if (have_bwd && new_N >= 1) {
        for (int i = 0; i < new_N; ++i) {
            const int old_f = new_to_old_fact[static_cast<std::size_t>(i)];
            if (fwd_reach.test(old_f, old_f) && !bwd_tightened.test(old_f, old_f)) {
                dead_end_units.push_back(i);
            }
            const int old_nf = comp.neg_lit[static_cast<std::size_t>(old_f)];
            if (old_nf >= 0 && fwd_reach.test(old_nf, old_nf) && !bwd_tightened.test(old_nf, old_nf)) {
                dead_end_units.push_back(new_N + i);
            }
        }
    }
    if (have_bwd && new_N >= 2) {
        constexpr std::size_t kMaxDeadEndPairs = 262144ULL;
        constexpr int kMaxPairsPerLit = 256;
        const double pair_stop_time = std::max(time_budget_sec * 0.92, elapsed_h2() + 0.35);
        const int old_W = fwd_reach.words();
        std::vector<int> lit_pair_count(static_cast<std::size_t>(2 * new_N), 0);
        auto extract_band = [&](bool neg_i, bool neg_j) {
            if ((neg_i || neg_j) && L == N) return;
            for (int i = 0; i < new_N && dead_end_pairs.size() < kMaxDeadEndPairs; ++i) {
                if ((i & 63) == 0) {
                    guard.check_periodic();
                    if (elapsed_h2() >= pair_stop_time) return;
                }
                const int lit_i = i + (neg_i ? new_N : 0);
                if (lit_pair_count[static_cast<std::size_t>(lit_i)] >= kMaxPairsPerLit) continue;
                const int old_fi = new_to_old_fact[static_cast<std::size_t>(i)];
                const int old_i = neg_i ? comp.neg_lit[static_cast<std::size_t>(old_fi)] : old_fi;
                if (old_i < 0) continue;
                // Skip unit dead ends (already exported in dead_end_units).
                if (!bwd_tightened.test(old_i, old_i)) continue;
                const std::uint64_t* rf = fwd_reach.row(old_i);
                const std::uint64_t* rb = bwd_tightened.row(old_i);
                const int w_beg = neg_j ? (N >> 6) : 0;
                const int w_end = neg_j ? old_W : std::min(old_W, (N + 63) >> 6);
                for (int w = w_beg; w < w_end; ++w) {
                    std::uint64_t diff = rf[w] & ~rb[w];
                    while (diff != 0ULL) {
                        const int b = std::countr_zero(diff);
                        diff &= (diff - 1ULL);
                        const int old_l = (w << 6) + b;
                        if (neg_j) {
                            if (old_l < N || old_l >= L) continue;
                        } else {
                            if (old_l >= N) continue;
                        }
                        if (!bwd_tightened.test(old_l, old_l)) continue;
                        const int old_f =
                            neg_j ? comp.neg_lit_to_fact[static_cast<std::size_t>(old_l - N)] : old_l;
                        const int j = old_to_new_fact[static_cast<std::size_t>(old_f)];
                        if (j < 0 || j == i) continue;
                        if (neg_i == neg_j && j <= i) continue;
                        const int lit_j = j + (neg_j ? new_N : 0);
                        if (lit_pair_count[static_cast<std::size_t>(lit_j)] >= kMaxPairsPerLit) {
                            continue;
                        }
                        dead_end_pairs.emplace_back(lit_i, lit_j);
                        ++lit_pair_count[static_cast<std::size_t>(lit_i)];
                        ++lit_pair_count[static_cast<std::size_t>(lit_j)];
                        if (dead_end_pairs.size() >= kMaxDeadEndPairs) return;
                        if (lit_pair_count[static_cast<std::size_t>(lit_i)] >= kMaxPairsPerLit) {
                            break;
                        }
                    }
                    if (lit_pair_count[static_cast<std::size_t>(lit_i)] >= kMaxPairsPerLit) break;
                }
            }
        };
        // Prioritize positive-positive pairs first, then positive-negative, then negative-negative.
        extract_band(false, false);
        if (dead_end_pairs.size() < kMaxDeadEndPairs) extract_band(false, true);
        if (dead_end_pairs.size() < kMaxDeadEndPairs) extract_band(true, true);
    }

    // Check if any compaction (facts, ops, or CEs) is needed.
    // CRITICAL SOUNDNESS RULE: NEVER prune a CE based on backward-h^2; strictly use fwd_reach!
    bool ce_pruned = false;
    if (has_ce) {
        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if (!keep_op[static_cast<std::size_t>(op_idx)]) continue;
            const std::uint32_t cb = op_ce_off[static_cast<std::size_t>(op_idx)];
            const std::uint32_t ce_end = op_ce_off[static_cast<std::size_t>(op_idx + 1)];
            for (std::uint32_t gci = cb; gci < ce_end; ++gci) {
                if (ce_inconsistent[gci]) {
                    ce_pruned = true;
                    break;
                }
                const std::uint32_t ccb = ce_cond_off[gci];
                const std::uint32_t cce = ce_cond_off[gci + 1];
                if (!fwd_reach.is_clique(ce_cond_data.data() + ccb,
                                         static_cast<std::size_t>(cce - ccb))) {
                    ce_pruned = true;
                    break;
                }
            }
            if (ce_pruned) break;
        }
    }

    if (new_N < N || new_num_ops < num_ops || ce_pruned || task.num_facts != N) {
        std::vector<std::string> new_fact_names(static_cast<std::size_t>(new_N));
        for (int ni = 0; ni < new_N; ++ni) {
            new_fact_names[static_cast<std::size_t>(ni)] =
                std::move(task.fact_names[static_cast<std::size_t>(new_to_old_fact[static_cast<std::size_t>(ni)])]);
        }

        WorkingState new_init(new_N);
        for (int ni = 0; ni < new_N; ++ni) {
            if (task.initial_state.test(new_to_old_fact[static_cast<std::size_t>(ni)])) {
                new_init.set(ni);
            }
        }

        auto remap_vec = [&](std::vector<int>& vec) {
            std::size_t w = 0;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                const int f = vec[i];
                if (f >= 0 && f < N) {
                    const int nf = old_to_new_fact[static_cast<std::size_t>(f)];
                    if (nf >= 0) vec[w++] = nf;
                }
            }
            vec.resize(w);
        };

        remap_vec(task.goal_pos);
        remap_vec(task.goal_neg);

        std::vector<GroundOperator> new_ops;
        new_ops.reserve(static_cast<std::size_t>(new_num_ops));
        for (int op_idx = 0; op_idx < num_ops; ++op_idx) {
            if (!keep_op[static_cast<std::size_t>(op_idx)]) continue;
            GroundOperator op = std::move(task.operators[static_cast<std::size_t>(op_idx)]);
            remap_vec(op.pos_pre);
            remap_vec(op.neg_pre);
            remap_vec(op.add_effects);
            remap_vec(op.del_effects);

            if (!op.cond_effects.empty()) {
                const std::uint32_t cb = op_ce_off[static_cast<std::size_t>(op_idx)];
                std::vector<CondEffect> new_ces;
                new_ces.reserve(op.cond_effects.size());
                for (std::size_t ci = 0; ci < op.cond_effects.size(); ++ci) {
                    const std::uint32_t gci = cb + static_cast<std::uint32_t>(ci);
                    if (ce_inconsistent[gci]) continue;
                    const std::uint32_t ccb = ce_cond_off[gci];
                    const std::uint32_t cce = ce_cond_off[gci + 1];
                    if (!fwd_reach.is_clique(ce_cond_data.data() + ccb,
                                             static_cast<std::size_t>(cce - ccb))) {
                        continue;
                    }
                    CondEffect ce = std::move(op.cond_effects[ci]);
                    remap_vec(ce.pos_cond);
                    remap_vec(ce.neg_cond);
                    remap_vec(ce.adds);
                    remap_vec(ce.dels);
                    new_ces.push_back(std::move(ce));
                }
                op.cond_effects = std::move(new_ces);
            }
            new_ops.push_back(std::move(op));
        }

        task.num_base_facts = new_N;
        task.num_facts = new_N;
        task.fact_names = std::move(new_fact_names);
        task.initial_state = std::move(new_init);
        task.operators = std::move(new_ops);
    }

    res.computed = true;
    res.proved_unsolvable = false;
    res.reachable_fact.assign(static_cast<std::size_t>(new_N), true);
    res.reachable_op.assign(task.operators.size(), true);
    res.mutex_groups = std::move(cliques);
    res.dead_end_units = std::move(dead_end_units);
    res.dead_end_pairs = std::move(dead_end_pairs);
    return res;
}

} // namespace

bool is_eligible_for_v30_root_h2(const Task& task) {
    if (task.has_axioms() || task.has_extra_conds()) {
        return false;
    }
    const std::size_t n_ops = task.operators.size();
    if (n_ops <= 160000ULL || task.num_base_facts <= 0) {
        return false;
    }
    if (task.has_conditional_effects()) {
        return n_ops <= 550000ULL && task.num_base_facts <= 32768;
    }
    return n_ops <= 1200000ULL && task.num_base_facts <= 25000;
}

H2Result run_h2_pruning(Task& task,
                        ResourceGuard& guard,
                        double time_budget_sec,
                        bool allow_ce_backward,
                        bool fast_v19,
                        bool scale_v20,
                        bool use_v21_fast_h2,
                        bool use_v22_hygiene,
                        bool use_v24_ce_bailout,
                        bool use_v26_h2,
                        bool use_v28_h2,
                        bool use_v29_h2,
                        bool use_v30_h2) {
    const bool eff_v30_h2 = use_v30_h2 && use_v29_h2;
    if (use_v22_hygiene) {
        std::size_t total_ce_pairs = 0;
        bool ce_pairs_exceeded = false;
        for (const auto& op : task.operators) {
            const std::size_t nce = op.cond_effects.size();
            if (nce > 6325ULL) {
                ce_pairs_exceeded = true;
                break;
            }
            total_ce_pairs += (nce * (nce > 0ULL ? (nce - 1ULL) : 0ULL)) / 2ULL;
            if (total_ce_pairs > 20000000ULL) {
                ce_pairs_exceeded = true;
                break;
            }
        }
        if (ce_pairs_exceeded) {
            if (eff_v30_h2 && !task.has_axioms() && !task.has_extra_conds() &&
                task.has_conditional_effects() && task.num_base_facts > 0 &&
                task.num_base_facts <= 32768 && task.operators.size() <= 550000ULL) {
                return run_projected_non_ce_fwd_h2(task, guard, time_budget_sec);
            }
            return H2Result{};
        }
    }
    const bool use_v21 = fast_v19 && use_v21_fast_h2;
    if (!use_v21) {
        return run_h2_pruning_v20(task, guard, time_budget_sec, allow_ce_backward, fast_v19,
                                  scale_v20, use_v22_hygiene, use_v24_ce_bailout, use_v28_h2);
    }
    return run_h2_pruning_v21(task, guard, time_budget_sec, allow_ce_backward, scale_v20,
                              use_v22_hygiene, use_v24_ce_bailout, use_v26_h2, use_v28_h2,
                              use_v29_h2, eff_v30_h2);
}

} // namespace autoplan
