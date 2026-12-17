#pragma once
#include "hash_family.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace streaming {

class HyperLogLog {
public:
    explicit HyperLogLog(uint8_t p = 10) : p_(p), m_(1ULL << p), registers_(m_, 0) {
        if (p < 4 || p > 16) {
            throw std::invalid_argument("Precision p must be in [4, 16]");
        }
        if (m_ == 16) alpha_m_ = 0.673;
        else if (m_ == 32) alpha_m_ = 0.697;
        else if (m_ == 64) alpha_m_ = 0.709;
        else alpha_m_ = 0.7213 / (1.0 + 1.079 / static_cast<double>(m_));
    }

    void update(uint64_t item) {
        uint64_t h = splitmix64(item);
        uint64_t idx = h >> (64 - p_);
        uint64_t w = h << p_;
        uint8_t rho = (w == 0) ? static_cast<uint8_t>(64 - p_ + 1)
                               : static_cast<uint8_t>(__builtin_clzll(w) + 1);
        if (rho > registers_[idx]) {
            registers_[idx] = rho;
        }
    }

    double estimate() const {
        double sum = 0.0;
        size_t zeros = 0;
        for (uint8_t r : registers_) {
            sum += std::ldexp(1.0, -static_cast<int>(r)); // 2^(-r)
            if (r == 0) ++zeros;
        }
        double raw = alpha_m_ * static_cast<double>(m_) * static_cast<double>(m_) / sum;

        // Small-range linear counting correction
        if (raw <= 2.5 * static_cast<double>(m_) && zeros > 0) {
            return static_cast<double>(m_) * std::log(static_cast<double>(m_) / static_cast<double>(zeros));
        }
        return raw;
    }

    size_t memory_bytes() const { return registers_.size() * sizeof(uint8_t); }
    size_t num_registers() const { return m_; }

private:
    uint8_t p_;
    size_t m_;
    double alpha_m_;
    std::vector<uint8_t> registers_;
};

} // namespace streaming