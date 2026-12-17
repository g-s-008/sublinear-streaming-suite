#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace streaming {

class MisraGries {
public:
    explicit MisraGries(size_t k) : k_(k) {}

    void update(uint64_t item) {
        auto it = counters_.find(item);
        if (it != counters_.end()) {
            it->second++;
        } else if (counters_.size() < k_ - 1) {
            counters_[item] = 1;
        } else {
            // Decrement all counters and erase those that hit 0
            for (auto iter = counters_.begin(); iter != counters_.end(); ) {
                if (--(iter->second) == 0) {
                    iter = counters_.erase(iter);
                } else {
                    ++iter;
                }
            }
        }
    }

    uint64_t query(uint64_t item) const {
        auto it = counters_.find(item);
        return (it != counters_.end()) ? it->second : 0;
    }

    size_t memory_bytes() const {
        // Approximate memory footprint of active map entries
        return counters_.size() * (sizeof(uint64_t) * 2 + sizeof(void*));
    }

private:
    size_t k_;
    std::unordered_map<uint64_t, uint64_t> counters_;
};

} // namespace streaming