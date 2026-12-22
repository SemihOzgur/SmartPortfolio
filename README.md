# SmartPortfolio

**Multi-Constrained Financial Portfolio & Maximum Profit Window Optimization Engine**

SmartPortfolio is an academic, pure-**C17** desktop algorithm laboratory built with **GTK4** and **Cairo** (zero Python, zero C++, zero JavaScript, zero external algorithm libraries). It implements every algorithm from scratch in C, visualizes real execution steps, and empirically benchmarks runtime, auxiliary memory consumption, operation counts, and solution quality on identical datasets.

> **Disclaimer:** SmartPortfolio is strictly an academic and experimental algorithm analysis platform. It does not execute real trades and does not provide financial or investment advice.

---

## Implemented Modules & Algorithms (Pure C17)

### Module A — Capital-Constrained Portfolio Optimization
| Algorithm | Paradigm | Time Complexity | Auxiliary Space | Solution Type |
|---|---|---|---|---|
| **0/1 Knapsack** | Bottom-Up Dynamic Programming (`1D dp[W]` + 1-bit/cell `BitMatrix` backtracking) | $O(nW)$ | $O(W + nW/8)$ | Exact Optimal (0/1 integer model) |
| **Fractional Knapsack (Return/Cost)** | Greedy (manual Merge Sort by $v_i / p_i$) | $O(n \log n)$ | $O(n)$ | Exact Optimal (fractional model) |
| **Risk-Aware Greedy (Return/Risk)** | Greedy Heuristic (sorted by $v_i / \text{risk}_i$) | $O(n \log n)$ | $O(n)$ | Risk-adjusted Heuristic |
| **0/1 Greedy Heuristic** | Greedy under strict 0/1 constraint ($x_i \in \{0,1\}$) | $O(n \log n)$ | $O(n)$ | Heuristic — computes exact **Optimality Gap (%)** vs. 0/1 DP |

$$\text{Optimality Gap (\%)} = \frac{V_{\text{DP}} - V_{\text{Greedy01}}}{V_{\text{DP}}} \times 100$$

### Module B — Maximum Profit Window (Historical Price Series)
Converts price series $P = [p_0, \dots, p_{m-1}]$ into daily differences $d_k = p_{k+1} - p_k$ and finds optimal buy/sell days $(L, R+1)$ with optional fixed or percentage commission reporting:
- **Kadane's Algorithm:** $O(n)$ time, $O(1)$ auxiliary memory, single-pass scanning.
- **Divide and Conquer:** $O(n \log n)$ time, $O(\log n)$ recursion stack; independently cross-verifies Kadane's exact maximum profit.

### Module C — High-Performance Financial Record Sorting
Benchmarks and visualizes sorting on `100` to `50,000` financial records across `volume`, `risk_score`, `expected_return`, and `price`:
- **Merge Sort:** Guaranteed $O(n \log n)$ worst-case, **stable**, $O(n)$ auxiliary heap buffer.
- **Quick Sort:** 3-way Dutch National Flag partition, selectable pivot (**Median-of-Three**, **Random Pivot**, or **Last Element**), tail-call eliminated $O(\log n)$ worst-case stack, **in-place** (`0` bytes aux heap).

### Module D — Benchmark Laboratory & Reporting
- Monotonic high-resolution timing (`clock_gettime(CLOCK_MONOTONIC)`) on macOS & Linux.
- Dedicated `memory_tracker` separating **algorithm auxiliary peak heap memory** from **input data memory** and verifying zero memory leaks.
- Warmup + $\ge 5$ repeated runs reporting **Min / Mean / Max** times on reproducible seeded datasets (executed off the GTK UI thread so rendering never contaminates measurements).
- Exports results to **CSV** and generates multi-page vector **PDF reports** via Cairo's built-in `cairo-pdf` surface.

### Academic Presentation Mode
- Built-in **Algorithm Guide** with side-by-side theoretical complexity matrix.
- **"How It Works?" (Nasil Calisir?)** modal windows on every module showing paradigm, pseudocode matching the exact C implementation, step-by-step worked examples, real step animation recorded directly from the C core (`AlgoTracer`), advantages, disadvantages, and usage guidance.

---

## Project Architecture

```text
SmartPortfolio/
├── CMakeLists.txt
├── include/
│   ├── core/        # status, memory_tracker, bitset, algo_trace
│   ├── models/      # asset, price_data, portfolio_result, subarray_result, sort_result
│   ├── algorithms/  # knapsack_dp, fractional_knapsack, greedy_01, kadane, divide_conquer, merge_sort, quick_sort, algo_catalog
│   ├── benchmark/   # timer, benchmark
│   ├── data/        # prng (Xoshiro256**), generator, csv_reader, exporter (CSV + Cairo PDF)
│   └── ui/          # app_state, theme, charts, explain_dialog, views
├── src/             # Pure C17 implementations separated into core, models, algorithms, benchmark, data, ui
├── assets/styles/   # Dark financial terminal GTK4 CSS (#10141C / #1A2230 / #3B82F6 / #22C55E / #EF4444)
├── data/            # Sample BIST/crypto assets CSV and historical price series CSV
└── tests/           # CTest unit & cross-verification suites
```

---

## Prerequisites & Build Instructions

### macOS (Apple Silicon / Intel via Homebrew)
```bash
brew install cmake pkg-config gtk4
```

### Linux (Ubuntu / Debian)
```bash
sudo apt update && sudo apt install build-essential cmake pkg-config libgtk-4-dev libcairo2-dev
```

### Configure, Build & Run Tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

### Launch Applications
```bash
# Launch the GTK4 + Cairo Desktop Application
./build/smartportfolio

# Run the full 100 -> 50,000 CLI Benchmark Suite and export CSV + PDF report
./build/smartportfolio_bench --export
```

---

## Verification & Quality Guarantees
- **0/1 DP Exactness:** Cross-verified against exhaustive brute-force solver on random datasets.
- **Subarray Exactness:** Kadane and Divide & Conquer verified to produce identical maximum profit across small, all-negative, and 15,000-day series.
- **Sorting Verification:** Verified monotonicity across 50,000 records plus explicit stability verification for Merge Sort.
- **Zero Auxiliary Leaks:** Every test suite asserts `sp_mem_get_stats().current_bytes == 0` after each algorithm run.
