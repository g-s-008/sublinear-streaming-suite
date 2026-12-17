# Sublinear Streaming & Sketching Suite (C++17)

A header-only **C++17** library and empirical benchmarking framework for **sublinear-space streaming algorithms**. This project implements foundational randomized and deterministic sketches using exact $k$-wise independent polynomial hashing over the Mersenne prime field $\mathbb{Z}_{2^{61}-1}$ and evaluates their empirical accuracy against theoretical concentration bounds on skewed Zipfian data streams.

---

## Repository Structure

```text
sublinear-streaming-suite/
├── include/
│   ├── hash_family.hpp     # k-wise independent polynomial hashing (mod 2^61 - 1) & SplitMix64
│   ├── count_min.hpp       # Count-Min Sketch (Standard & Conservative Update)
│   ├── misra_gries.hpp     # Deterministic Heavy Hitters (Misra-Gries summary)
│   ├── hyperloglog.hpp     # Distinct Elements (F0) estimator with linear counting correction
│   └── ams_sketch.hpp      # Alon-Matias-Szegedy (Tug-of-War) F2 estimator (median-of-means)
├── src/
│   └── benchmark.cpp       # Zipfian stream generator, exact ground-truth verifier & CSV exporter
├── scripts/
│   └── plot_results.py     # Generates memory-accuracy Pareto and theory-vs-empirical plots
├── results/
│   ├── frequency_benchmark.csv
│   ├── moments_benchmark.csv
│   ├── frequency_pareto.png
│   └── moments_error.png
├── Makefile
└── README.md
```

---

## Mathematical Foundations & Hashing

Theoretical guarantees for streaming sketches rely on bounded-independence hash families rather than heuristic hash functions like `std::hash`:

* **$k$-wise Independent Polynomial Hashing (`KWiseHash`):** Evaluates $h(x) = \left(\sum_{i=0}^{k-1} a_i x^i\right) \bmod P$ via Horner's method over the Mersenne prime $P = 2^{61} - 1$. Modular multiplication is accelerated using 128-bit integer arithmetic (`unsigned __int128`) and bit-shifting without expensive division instructions.
  * Used with $k = 2$ for **Count-Min Sketch** (pairwise independence).
  * Used with $k = 4$ for **AMS Sketch** (4-wise independence, required to bound the variance of $Z^2$).
* **SplitMix64 (`splitmix64`):** Used in **HyperLogLog** to ensure uniform 64-bit mixing for leading-zero bit-pattern statistics.

---

## Implemented Algorithms

| Algorithm | Target Problem | Hash Requirement | Space Complexity | Theoretical Guarantee |
| :--- | :--- | :--- | :--- | :--- |
| **Count-Min Sketch** | Point Frequency ($f_x$) | 2-wise independent | $O\left(\frac{1}{\epsilon} \ln \frac{1}{\delta}\right)$ | $\hat{f}_x \le f_x + \epsilon \|f\|_1$ w.p. $\ge 1 - \delta$ |
| **Count-Min (Conservative Update)** | Point Frequency ($f_x$) | 2-wise independent | $O\left(\frac{1}{\epsilon} \ln \frac{1}{\delta}\right)$ | Same worst-case bound; only increments minimum counters to reduce collision noise |
| **Misra-Gries** | Heavy Hitters | Deterministic map | $O(k)$ counters | $f_x - \frac{N}{k} \le \hat{f}_x \le f_x$ (never overestimates) |
| **HyperLogLog** | Distinct Elements ($F_0$) | Uniform 64-bit | $m = 2^p$ bytes | Relative std. error $\approx \frac{1.04}{\sqrt{m}}$ |
| **AMS (Tug-of-War) Sketch** | Second Moment ($F_2$) | 4-wise independent | $O\left(\frac{1}{\epsilon^2} \ln \frac{1}{\delta}\right)$ | $|\hat{F}_2 - F_2| \le \epsilon F_2$ w.p. $\ge 1 - \delta$ |

---

## Experimental Methodology

All algorithms are benchmarked in `src/benchmark.cpp` against exact `std::unordered_map` ground-truth counts on synthetic **Zipfian streams** ($N = 5 \times 10^5$ arrivals over a universe of $U = 5 \times 10^4$ items):

1. **Frequency Estimation Benchmark:**
   * Sweeps Zipfian skew $\alpha \in \{0.8, 1.2, 1.6\}$ and error parameter $\epsilon \in \{0.01, 0.005, 0.002, 0.001\}$ at fixed failure probability $\delta = 0.01$.
   * Evaluates **Top-50 Mean Relative Error** alongside exact memory footprint (bytes) and the theoretical additive bound $\epsilon N$.
2. **Moment Estimation ($F_0$ & $F_2$) Benchmark:**
   * **HyperLogLog:** Sweeps register precision $p \in \{6, 8, 10, 12, 14\}$ ($m \in [64, 16384]$ bytes) and compares empirical relative error against $1.04 / \sqrt{m}$.
   * **AMS Sketch:** Sweeps width $w \in \{16, 32, 64, 128, 256\}$ at depth $d = 5$ (median-of-means) and compares empirical relative error against $\sqrt{2 / w}$.

---

## Empirical Results & Key Observations

### 1. Frequency Estimation: Memory vs. Relative Error
![Frequency Pareto](results/frequency_pareto.png)

* **Conservative Update Dominance:** Across identical memory budgets, **Count-Min (CU)** consistently achieves substantially lower relative error than standard Count-Min by preventing heavy-hitter collisions from inflating non-minimum counters.
* **Skew Sensitivity:** On heavy-tailed Zipfian streams ($\alpha \ge 1.2$), empirical errors are orders of magnitude tighter than worst-case Markov/Chernoff bounds because most probability mass concentrates on a small set of heavy hitters.

### 2. Moment Estimation ($F_0$ & $F_2$): Empirical vs. Theoretical Bounds
![Moments Error](results/moments_error.png)

* **HyperLogLog ($F_0$):** Tracks the $1.04/\sqrt{m}$ theoretical standard error curve closely, achieving $<1\%$ relative error in just a few kilobytes of RAM.
* **AMS Sketch ($F_2$):** Demonstrates the $O(1/\sqrt{w})$ convergence rate predicted by Chebyshev's inequality with 4-wise independent $\{-1, +1\}$ sign hashes and median-of-means amplification.

---

## Build & Reproduce

### Prerequisites
* `g++` (GCC 9+ with C++17 and `__int128` support)
* Python 3 with `pandas` and `matplotlib`

### Run Benchmarks & Generate Plots
```bash
# Compile with -O3 and execute the benchmark suite
make run

# Generate plots from results/*.csv
python3 scripts/plot_results.py
```

Alternatively, compile directly without `make`:
```bash
g++ -O3 -std=c++17 -Wall -Wextra -Iinclude src/benchmark.cpp -o benchmark && ./benchmark
python3 scripts/plot_results.py
```

---

## References
1. G. Cormode and S. Muthukrishnan, *"An Improved Data Stream Summary: The Count-Min Sketch and its Applications,"* Journal of Algorithms, 2005.
2. J. Misra and D. Gries, *"Finding Repeated Elements,"* Science of Computer Programming, 1982.
3. P. Flajolet, É. Fusy, O. Gandouet, and F. Meunier, *"HyperLogLog: the analysis of a near-optimal cardinality estimation algorithm,"* AofA, 2007.
4. N. Alon, Y. Matias, and M. Szegedy, *"The Space Complexity of Approximating the Frequency Moments,"* STOC, 1996.