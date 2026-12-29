#pragma once

#include "fdr.hpp"
#include "task.hpp"

#include <cstdint>
#include <vector>

namespace autoplan {

class SuccessorGenerator {
public:
    SuccessorGenerator(const Task& task, const FDREncoder& fdr);

    void generate_applicable(const std::uint64_t* packed,
                             const WorkingState& ws,
                             std::vector<int>& out_ops) const;

private:
    struct Node {
        int split_var = -1;
        int dont_care_child = -1;
        int direct_begin = 0;
        int direct_end = 0;
        int res_begin = 0;
        int res_end = 0;
        int child_begin = 0;
        int child_count = 0;
        bool is_dense = false;
    };

    struct SparseChild {
        int val = 0;
        int child = -1;
    };

    const Task* task_ = nullptr;
    const FDREncoder* fdr_ = nullptr;

    std::vector<Node> nodes_;
    std::vector<int> direct_ops_;
    std::vector<int> residual_ops_;
    std::vector<int> child_lut_pool_;
    std::vector<SparseChild> child_sparse_pool_;
};

} // namespace autoplan
