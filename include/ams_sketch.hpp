#pragma once
#include "hash_family.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace streaming {

class AMSSketch {
public:
    AMSSketch(size_t depth, size_t width, uint64_t seed = 99)
        : depth_(depth), width_(width), counters_(depth * width, 0) {
        hashes_.reserve(depth * width);
        for (size_t i = 0; i < depth * width; ++i) {
            hashes_.emplace_back(4, seed + i * 7919ULL); // 4-wise independent
        }
    }

    void update(uint64_t item, int64_t count = 1) {
        for (size_t i = 0; i < counters_.size(); ++i) {
            int64_t sign = (hashes_[i](item) & 1ULL) ? 1 : -1;
            counters_[i] += sign * count;
        }
    }

    double estimate() const {
        std::vector<double> row_means(depth_, 0.0);
        for (size_t r = 0; r < depth_; ++r) {
            double sum_sq = 0.0;
            for (size_t c = 0; c < width_; ++c) {
                double z = static_cast<double>(counters_[r * width_ + c]);
                sum_sq += z * z;
            }
            row_means[r] = sum_sq / static_cast<double>(width_);
        }
        std::sort(row_means.begin(), row_means.end());
        return row_means[depth_ / 2];
    }

    size_t memory_bytes() const { return counters_.size() * sizeof(int64_t); }

private:
    size_t depth_;
    size_t width_;
    std::vector<int64_t> counters_;
    std::vector<KWiseHash> hashes_;
};

} // namespace streaming