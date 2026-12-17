#pragma once
#include "hash_family.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace streaming {

class CountMinSketch {
public:
    CountMinSketch(double epsilon, double delta, bool conservative_update = false, uint64_t seed = 42)
        : width_(static_cast<size_t>(std::ceil(std::exp(1.0) / epsilon))),
          depth_(static_cast<size_t>(std::ceil(std::log(1.0 / delta)))),
          conservative_(conservative_update),
          table_(depth_ * width_, 0) {
        hashes_.reserve(depth_);
        for (size_t i = 0; i < depth_; ++i) {
            hashes_.emplace_back(2, seed + i * 1337ULL); // 2-wise independent
        }
    }

    void update(uint64_t item, uint64_t count = 1) {
        if (!conservative_) {
            for (size_t r = 0; r < depth_; ++r) {
                size_t col = hashes_[r](item) % width_;
                table_[r * width_ + col] += count;
            }
        } else {
            // Conservative update: only raise counters that are below (min_val + count)
            uint64_t min_val = std::numeric_limits<uint64_t>::max();
            std::vector<size_t> cols(depth_);
            for (size_t r = 0; r < depth_; ++r) {
                cols[r] = hashes_[r](item) % width_;
                min_val = std::min(min_val, table_[r * width_ + cols[r]]);
            }
            uint64_t target = min_val + count;
            for (size_t r = 0; r < depth_; ++r) {
                uint64_t& cell = table_[r * width_ + cols[r]];
                if (cell < target) cell = target;
            }
        }
    }

    uint64_t query(uint64_t item) const {
        uint64_t res = std::numeric_limits<uint64_t>::max();
        for (size_t r = 0; r < depth_; ++r) {
            size_t col = hashes_[r](item) % width_;
            res = std::min(res, table_[r * width_ + col]);
        }
        return res;
    }

    size_t memory_bytes() const {
        return table_.size() * sizeof(uint64_t);
    }

    size_t width() const { return width_; }
    size_t depth() const { return depth_; }

private:
    size_t width_;
    size_t depth_;
    bool conservative_;
    std::vector<uint64_t> table_;
    std::vector<KWiseHash> hashes_;
};

} // namespace streaming