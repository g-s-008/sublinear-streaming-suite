#pragma once
#include <cstdint>
#include <random>
#include <vector>

namespace streaming {

// Mersenne prime P = 2^61 - 1
constexpr uint64_t MERSENNE_P = (1ULL << 61) - 1;

// Fast (a * b) % (2^61 - 1) using 128-bit arithmetic
inline uint64_t mul_mod_p(uint64_t a, uint64_t b) {
    unsigned __int128 prod = static_cast<unsigned __int128>(a) * b;
    uint64_t res = static_cast<uint64_t>(prod & MERSENNE_P) + static_cast<uint64_t>(prod >> 61);
    return (res >= MERSENNE_P) ? (res - MERSENNE_P) : res;
}

inline uint64_t add_mod_p(uint64_t a, uint64_t b) {
    uint64_t res = a + b;
    return (res >= MERSENNE_P) ? (res - MERSENNE_P) : res;
}

// k-wise independent polynomial hash family over Z_P
class KWiseHash {
public:
    KWiseHash(size_t k, uint64_t seed) : coeffs_(k) {
        std::mt19937_64 rng(seed);
        std::uniform_int_distribution<uint64_t> dist(1, MERSENNE_P - 1);
        for (size_t i = 0; i < k; ++i) {
            coeffs_[i] = dist(rng);
        }
    }

    // Evaluates polynomial via Horner's method
    uint64_t operator()(uint64_t x) const {
        uint64_t val = x % MERSENNE_P;
        uint64_t res = coeffs_.back();
        for (int i = static_cast<int>(coeffs_.size()) - 2; i >= 0; --i) {
            res = add_mod_p(mul_mod_p(res, val), coeffs_[i]);
        }
        return res;
    }

private:
    std::vector<uint64_t> coeffs_;
};

// Fast 64-bit SplitMix64 mixer (used for HyperLogLog bit-uniformity)
inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

} // namespace streaming