#include "successor_generator.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace autoplan {

namespace {

struct VarVal {
    int var = 0;
    int val = 0;
};

struct OpBuildItem {
    int op_id = 0;
    std::uint32_t cursor = 0;
};

} // namespace

SuccessorGenerator::SuccessorGenerator(const Task& task, const FDREncoder& fdr)
    : task_(&task), fdr_(&fdr) {
    const int num_ops = static_cast<int>(task.operators.size());
    if (num_ops == 0) return;

    const int num_base = task.num_base_facts;
    const int num_vars = fdr.num_vars();

    std::vector<std::vector<VarVal>> op_pres(static_cast<std::size_t>(num_ops));
    std::vector<std::uint8_t> op_needs_residual(static_cast<std::size_t>(num_ops), 0);
    std::vector<int> var_pre_count(static_cast<std::size_t>(std::max(0, num_vars)), 0);

    std::vector<OpBuildItem> items;
    items.reserve(static_cast<std::size_t>(num_ops));

    std::vector<VarVal> raw_pre;
    std::vector<int> tmp_pos;

    for (int op_id = 0; op_id < num_ops; ++op_id) {
        const GroundOperator& op = task.operators[static_cast<std::size_t>(op_id)];
        bool needs_residual = (op.extra_cond >= 0);
        bool impossible = false;

        raw_pre.clear();
        tmp_pos.clear();

        for (int f : op.pos_pre) {
            tmp_pos.push_back(f);
            if (f < 0 || f >= num_base) {
                needs_residual = true;
            } else {
                raw_pre.push_back(VarVal{fdr.fact_to_var(f), fdr.fact_to_val(f)});
            }
        }

        if (!op.neg_pre.empty() && !tmp_pos.empty()) {
            std::sort(tmp_pos.begin(), tmp_pos.end());
            tmp_pos.erase(std::unique(tmp_pos.begin(), tmp_pos.end()), tmp_pos.end());
        }

        for (int f : op.neg_pre) {
            if (!tmp_pos.empty() && std::binary_search(tmp_pos.begin(), tmp_pos.end(), f)) {
                impossible = true;
                break;
            }
            if (f < 0 || f >= num_base) {
                needs_residual = true;
            } else {
                const int v = fdr.fact_to_var(f);
                if (fdr.var_domain_size(v) == 2 && fdr.var_none_val(v) == 0) {
                    raw_pre.push_back(VarVal{v, 0});
                } else {
                    needs_residual = true;
                }
            }
        }
        if (impossible) continue;

        if (!raw_pre.empty()) {
            std::sort(raw_pre.begin(), raw_pre.end(), [](const VarVal& a, const VarVal& b) {
                if (a.var != b.var) return a.var < b.var;
                return a.val < b.val;
            });
            std::size_t w = 0;
            for (std::size_t i = 0; i < raw_pre.size(); ++i) {
                if (w > 0 && raw_pre[w - 1].var == raw_pre[i].var) {
                    if (raw_pre[w - 1].val != raw_pre[i].val) {
                        impossible = true;
                        break;
                    }
                    continue; // duplicate (var, val)
                }
                raw_pre[w++] = raw_pre[i];
            }
            if (impossible) continue;
            raw_pre.resize(w);

            for (const VarVal& vv : raw_pre) {
                ++var_pre_count[static_cast<std::size_t>(vv.var)];
            }
        }

        op_pres[static_cast<std::size_t>(op_id)] = std::move(raw_pre);
        op_needs_residual[static_cast<std::size_t>(op_id)] = needs_residual ? 1 : 0;
        items.push_back(OpBuildItem{op_id, 0});
    }

    if (items.empty()) return;

    // Order FDR variables: most-constrained first (descending pre count, tie-break smaller domain).
    std::vector<int> var_rank(static_cast<std::size_t>(std::max(0, num_vars)), 0);
    if (num_vars > 0) {
        std::vector<int> order(static_cast<std::size_t>(num_vars));
        for (int v = 0; v < num_vars; ++v) order[static_cast<std::size_t>(v)] = v;
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            const int ca = var_pre_count[static_cast<std::size_t>(a)];
            const int cb = var_pre_count[static_cast<std::size_t>(b)];
            if (ca != cb) return ca > cb;
            const int da = fdr.var_domain_size(a);
            const int db = fdr.var_domain_size(b);
            if (da != db) return da < db;
            return a < b;
        });
        for (int r = 0; r < num_vars; ++r) {
            var_rank[static_cast<std::size_t>(order[static_cast<std::size_t>(r)])] = r;
        }

        for (const OpBuildItem& it : items) {
            auto& pre = op_pres[static_cast<std::size_t>(it.op_id)];
            if (pre.size() > 1) {
                std::sort(pre.begin(), pre.end(), [&](const VarVal& a, const VarVal& b) {
                    return var_rank[static_cast<std::size_t>(a.var)] <
                           var_rank[static_cast<std::size_t>(b.var)];
                });
            }
        }
    }

    struct GroupRange {
        int val = 0;
        std::size_t begin = 0;
        std::size_t end = 0;
    };

    struct BuildTask {
        int node_idx = 0;
        std::size_t begin = 0;
        std::size_t end = 0;
    };

    nodes_.emplace_back(); // root node 0
    std::vector<BuildTask> work;
    work.push_back(BuildTask{0, 0, items.size()});
    std::vector<GroupRange> groups;
    std::vector<SparseChild> children;

    while (!work.empty()) {
        const BuildTask task_item = work.back();
        work.pop_back();
        const int node_idx = task_item.node_idx;
        const std::size_t begin = task_item.begin;
        const std::size_t end = task_item.end;

        // Partition satisfied operators (cursor == pre.size()) to [begin, rem_begin).
        auto mid_it = std::partition(items.begin() + static_cast<std::ptrdiff_t>(begin),
                                     items.begin() + static_cast<std::ptrdiff_t>(end),
                                     [&](const OpBuildItem& it) {
                                         return it.cursor == op_pres[static_cast<std::size_t>(it.op_id)].size();
                                     });
        const std::size_t rem_begin = static_cast<std::size_t>(mid_it - items.begin());

        const int d_begin = static_cast<int>(direct_ops_.size());
        const int r_begin = static_cast<int>(residual_ops_.size());
        for (std::size_t i = begin; i < rem_begin; ++i) {
            const int op_id = items[i].op_id;
            if (op_needs_residual[static_cast<std::size_t>(op_id)]) {
                residual_ops_.push_back(op_id);
            } else {
                direct_ops_.push_back(op_id);
            }
        }
        nodes_[static_cast<std::size_t>(node_idx)].direct_begin = d_begin;
        nodes_[static_cast<std::size_t>(node_idx)].direct_end = static_cast<int>(direct_ops_.size());
        nodes_[static_cast<std::size_t>(node_idx)].res_begin = r_begin;
        nodes_[static_cast<std::size_t>(node_idx)].res_end = static_cast<int>(residual_ops_.size());

        if (rem_begin == end) {
            continue;
        }

        // Choose split_var with smallest var_rank among next untested precondition of remaining ops.
        int split_var = -1;
        int best_rank = num_vars + 1;
        for (std::size_t i = rem_begin; i < end; ++i) {
            const OpBuildItem& it = items[i];
            const int v = op_pres[static_cast<std::size_t>(it.op_id)][it.cursor].var;
            const int r = var_rank[static_cast<std::size_t>(v)];
            if (r < best_rank) {
                best_rank = r;
                split_var = v;
            }
        }

        // Partition remaining ops into dont_care [rem_begin, match_begin) and matching [match_begin, end).
        auto match_it = std::partition(items.begin() + static_cast<std::ptrdiff_t>(rem_begin),
                                       items.begin() + static_cast<std::ptrdiff_t>(end),
                                       [&](const OpBuildItem& it) {
                                           return op_pres[static_cast<std::size_t>(it.op_id)][it.cursor].var != split_var;
                                       });
        const std::size_t match_begin = static_cast<std::size_t>(match_it - items.begin());

        // Sort matching items by required value for split_var and advance cursor.
        std::sort(items.begin() + static_cast<std::ptrdiff_t>(match_begin),
                  items.begin() + static_cast<std::ptrdiff_t>(end),
                  [&](const OpBuildItem& a, const OpBuildItem& b) {
                      return op_pres[static_cast<std::size_t>(a.op_id)][a.cursor].val <
                             op_pres[static_cast<std::size_t>(b.op_id)][b.cursor].val;
                  });

        groups.clear();
        std::size_t gi = match_begin;
        while (gi < end) {
            const int val = op_pres[static_cast<std::size_t>(items[gi].op_id)][items[gi].cursor].val;
            std::size_t gj = gi;
            while (gj < end &&
                   op_pres[static_cast<std::size_t>(items[gj].op_id)][items[gj].cursor].val == val) {
                ++items[gj].cursor;
                ++gj;
            }
            groups.push_back(GroupRange{val, gi, gj});
            gi = gj;
        }

        int dc_child = -1;
        if (rem_begin < match_begin) {
            dc_child = static_cast<int>(nodes_.size());
            nodes_.emplace_back();
        }

        children.clear();
        children.reserve(groups.size());
        for (const GroupRange& gr : groups) {
            const int c_idx = static_cast<int>(nodes_.size());
            nodes_.emplace_back();
            children.push_back(SparseChild{gr.val, c_idx});
        }

        // Push matching children then dont_care child onto worklist (LIFO processes dont_care first).
        for (std::size_t i = groups.size(); i-- > 0ULL;) {
            work.push_back(BuildTask{children[i].child, groups[i].begin, groups[i].end});
        }
        if (dc_child >= 0) {
            work.push_back(BuildTask{dc_child, rem_begin, match_begin});
        }

        Node& node = nodes_[static_cast<std::size_t>(node_idx)];
        node.split_var = split_var;
        node.dont_care_child = dc_child;

        const int D = fdr.var_domain_size(split_var);
        if (D <= 16 || static_cast<int>(children.size()) * 2 >= D) {
            node.is_dense = true;
            node.child_count = D;
            node.child_begin = static_cast<int>(child_lut_pool_.size());
            child_lut_pool_.resize(static_cast<std::size_t>(node.child_begin + D), -1);
            for (const SparseChild& sc : children) {
                if (sc.val >= 0 && sc.val < D) {
                    child_lut_pool_[static_cast<std::size_t>(node.child_begin + sc.val)] = sc.child;
                }
            }
        } else {
            node.is_dense = false;
            node.child_count = static_cast<int>(children.size());
            node.child_begin = static_cast<int>(child_sparse_pool_.size());
            child_sparse_pool_.insert(child_sparse_pool_.end(), children.begin(), children.end());
        }
    }
}

void SuccessorGenerator::generate_applicable(const std::uint64_t* packed,
                                             const WorkingState& ws,
                                             std::vector<int>& out_ops) const {
    out_ops.clear();
    if (nodes_.empty() || !task_ || !fdr_) return;

    constexpr int kSmallStackCap = 256;
    int small_stack[kSmallStackCap];
    std::vector<int> overflow_stack;
    int sp = 0;
    small_stack[sp++] = 0;

    auto push_node = [&](int child) {
        if (child < 0) return;
        if (sp < kSmallStackCap && overflow_stack.empty()) {
            small_stack[sp++] = child;
        } else {
            overflow_stack.push_back(child);
        }
    };

    while (sp > 0 || !overflow_stack.empty()) {
        int node_idx = 0;
        if (!overflow_stack.empty()) {
            node_idx = overflow_stack.back();
            overflow_stack.pop_back();
        } else {
            node_idx = small_stack[--sp];
        }

        const Node& node = nodes_[static_cast<std::size_t>(node_idx)];
        if (node.direct_end > node.direct_begin) {
            out_ops.insert(out_ops.end(),
                           direct_ops_.begin() + node.direct_begin,
                           direct_ops_.begin() + node.direct_end);
        }
        for (int ri = node.res_begin; ri < node.res_end; ++ri) {
            const int op_id = residual_ops_[static_cast<std::size_t>(ri)];
            if (task_->is_applicable(task_->operators[static_cast<std::size_t>(op_id)], ws)) {
                out_ops.push_back(op_id);
            }
        }

        if (node.split_var < 0) continue;

        push_node(node.dont_care_child);

        const int val = fdr_->read_var_packed(packed, node.split_var);
        if (node.is_dense) {
            if (val >= 0 && val < node.child_count) {
                push_node(child_lut_pool_[static_cast<std::size_t>(node.child_begin + val)]);
            }
        } else {
            const SparseChild* arr = child_sparse_pool_.data() + node.child_begin;
            const int n = node.child_count;
            if (n <= 8) {
                for (int i = 0; i < n; ++i) {
                    if (arr[i].val == val) {
                        push_node(arr[i].child);
                        break;
                    }
                    if (arr[i].val > val) break;
                }
            } else {
                int lo = 0;
                int hi = n - 1;
                while (lo <= hi) {
                    const int mid = lo + ((hi - lo) >> 1);
                    const int mv = arr[mid].val;
                    if (mv == val) {
                        push_node(arr[mid].child);
                        break;
                    }
                    if (mv < val) {
                        lo = mid + 1;
                    } else {
                        hi = mid - 1;
                    }
                }
            }
        }
    }
}

} // namespace autoplan
