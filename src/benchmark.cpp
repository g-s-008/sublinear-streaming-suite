#include "ams_sketch.hpp"
#include "count_min.hpp"
#include "hyperloglog.hpp"
#include "misra_gries.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <unordered_map>
#include <vector>

using namespace streaming;

// Generate a Zipfian stream with parameter alpha over [1, universe]
std::vector<uint64_t> generate_zipf_stream(size_t n, size_t universe, double alpha, uint64_t seed) {
    std::vector<double> cdf(universe);
    double sum = 0.0;
    for (size_t i = 0; i < universe; ++i) {
        sum += 1.0 / std::pow(static_cast<double>(i + 1), alpha);
        cdf[i] = sum;
    }
    for (double& v : cdf) v /= sum;

    std::mt19937_64 rng(seed);
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    std::vector<uint64_t> stream(n);
    for (size_t i = 0; i < n; ++i) {
        double u = dist(rng);
        auto it = std::lower_bound(cdf.begin(), cdf.end(), u);
        stream[i] = static_cast<uint64_t>(std::distance(cdf.begin(), it)) + 1;
    }
    return stream;
}

int main() {
    const size_t N = 500000;
    const size_t U = 50000;
    const double delta = 0.01;

    // Experiment 1: Frequency Estimation (Count-Min vs CM-CU vs Misra-Gries)
    std::ofstream freq_out("results/frequency_benchmark.csv");
    freq_out << "alpha,algorithm,epsilon,memory_bytes,top50_mean_rel_err,theory_bound_err\n";

    std::vector<double> alphas = {0.8, 1.2, 1.6};
    std::vector<double> epsilons = {0.01, 0.005, 0.002, 0.001};

    for (double alpha : alphas) {
        std::cout << "Running frequency benchmark for Zipf alpha=" << alpha << "...\n";
        auto stream = generate_zipf_stream(N, U, alpha, 42);

        std::unordered_map<uint64_t, uint64_t> exact;
        for (uint64_t x : stream) exact[x]++;

        // Sort top-50 heavy hitters for evaluation
        std::vector<std::pair<uint64_t, uint64_t>> items(exact.begin(), exact.end());
        std::sort(items.begin(), items.end(), [](auto& a, auto& b) { return a.second > b.second; });
        size_t eval_k = std::min<size_t>(50, items.size());

        for (double eps : epsilons) {
            CountMinSketch cm(eps, delta, false, 101);
            CountMinSketch cm_cu(eps, delta, true, 101);
            size_t mg_k = static_cast<size_t>(std::ceil(1.0 / eps));
            MisraGries mg(mg_k);

            for (uint64_t x : stream) {
                cm.update(x);
                cm_cu.update(x);
                mg.update(x);
            }

            double err_cm = 0.0, err_cu = 0.0, err_mg = 0.0;
            for (size_t i = 0; i < eval_k; ++i) {
                uint64_t id = items[i].first;
                double true_f = static_cast<double>(items[i].second);
                err_cm += std::abs(static_cast<double>(cm.query(id)) - true_f) / true_f;
                err_cu += std::abs(static_cast<double>(cm_cu.query(id)) - true_f) / true_f;
                err_mg += std::abs(static_cast<double>(mg.query(id)) - true_f) / true_f;
            }
            err_cm /= eval_k;
            err_cu /= eval_k;
            err_mg /= eval_k;

            double avg_top50_f = 0.0;
            for (size_t i = 0; i < eval_k; ++i) avg_top50_f += items[i].second;
            avg_top50_f /= eval_k;
            double theory_rel = (eps * N) / avg_top50_f;

            freq_out << alpha << ",CountMin," << eps << "," << cm.memory_bytes() << "," << err_cm << "," << theory_rel << "\n";
            freq_out << alpha << ",CountMin-CU," << eps << "," << cm_cu.memory_bytes() << "," << err_cu << "," << theory_rel << "\n";
            freq_out << alpha << ",MisraGries," << eps << "," << mg.memory_bytes() << "," << err_mg << "," << theory_rel << "\n";
        }
    }
    freq_out.close();

    // Experiment 2: Distinct Elements (HyperLogLog) & Second Moment (AMS)
    std::ofstream mom_out("results/moments_benchmark.csv");
    mom_out << "algorithm,param,memory_bytes,exact_value,estimated_value,rel_error,theory_std_err\n";

    std::cout << "Running F0 (HyperLogLog) and F2 (AMS) benchmarks...\n";
    auto stream = generate_zipf_stream(N, U, 1.0, 123);
    std::unordered_map<uint64_t, uint64_t> exact;
    for (uint64_t x : stream) exact[x]++;

    double exact_f0 = static_cast<double>(exact.size());
    double exact_f2 = 0.0;
    for (auto& [k, v] : exact) exact_f2 += static_cast<double>(v) * static_cast<double>(v);

    for (uint8_t p = 6; p <= 14; p += 2) {
        HyperLogLog hll(p);
        for (uint64_t x : stream) hll.update(x);
        double est = hll.estimate();
        double rel_err = std::abs(est - exact_f0) / exact_f0;
        double theory = 1.04 / std::sqrt(static_cast<double>(hll.num_registers()));
        mom_out << "HyperLogLog," << static_cast<int>(p) << "," << hll.memory_bytes() << ","
                << exact_f0 << "," << est << "," << rel_err << "," << theory << "\n";
    }

    for (size_t width : {16, 32, 64, 128, 256}) {
        AMSSketch ams(5, width, 77);
        for (uint64_t x : stream) ams.update(x);
        double est = ams.estimate();
        double rel_err = std::abs(est - exact_f2) / exact_f2;
        double theory = std::sqrt(2.0 / static_cast<double>(width));
        mom_out << "AMS-F2," << width << "," << ams.memory_bytes() << ","
                << exact_f2 << "," << est << "," << rel_err << "," << theory << "\n";
    }
    mom_out.close();

    std::cout << "Done! Results saved to results/.\n";
    return 0;
}