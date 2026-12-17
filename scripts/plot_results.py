import pandas as pd
import matplotlib.pyplot as plt

plt.style.use("seaborn-v0_8-whitegrid")

# Plot 1: Frequency Estimation (Memory vs. Relative Error at alpha = 1.2)
df_freq = pd.read_csv("results/frequency_benchmark.csv")
sub = df_freq[df_freq["alpha"] == 1.2]

fig, ax = plt.subplots(figsize=(7, 4.5))
for algo, grp in sub.groupby("algorithm"):
    grp = grp.sort_values("memory_bytes")
    ax.plot(grp["memory_bytes"] / 1024, grp["top50_mean_rel_err"] * 100, marker="o", label=algo)

ax.set_xscale("log")
ax.set_xlabel("Memory Footprint (KB)")
ax.set_ylabel("Top-50 Mean Relative Error (%)")
ax.set_title("Frequency Estimation on Zipfian Stream ($\\alpha = 1.2$, $N = 5\\times 10^5$)")
ax.legend()
plt.tight_layout()
plt.savefig("results/frequency_pareto.png", dpi=200)
plt.close()

# Plot 2: HyperLogLog & AMS Empirical Error vs. Theoretical Bound
df_mom = pd.read_csv("results/moments_benchmark.csv")

fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))
for idx, (algo, title) in enumerate([("HyperLogLog", "HyperLogLog ($F_0$)"), ("AMS-F2", "AMS Sketch ($F_2$)")]):
    grp = df_mom[df_mom["algorithm"] == algo].sort_values("memory_bytes")
    axes[idx].plot(grp["memory_bytes"], grp["rel_error"] * 100, marker="o", label="Empirical Rel. Error")
    axes[idx].plot(grp["memory_bytes"], grp["theory_std_err"] * 100, linestyle="--", marker="s", label="Theoretical Std. Error")
    axes[idx].set_xscale("log")
    axes[idx].set_xlabel("Memory (Bytes)")
    axes[idx].set_ylabel("Relative Error (%)")
    axes[idx].set_title(title)
    axes[idx].legend()

plt.tight_layout()
plt.savefig("results/moments_error.png", dpi=200)
plt.close()
print("Saved plots to results/frequency_pareto.png and results/moments_error.png")