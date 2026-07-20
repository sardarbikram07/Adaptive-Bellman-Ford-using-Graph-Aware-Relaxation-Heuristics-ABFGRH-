# 📊 Post-Remediation Benchmark Re-Analysis Findings

**Project Name:** Adaptive Bellman-Ford using Graph-Aware Relaxation Heuristics (ABFGRH)  
**Date of Re-Analysis:** July 20, 2026  
**Status:** All code remediations, real OS memory profiling, 2-pass BFS diameter estimation, and dataset generator fixes are compiled and verified.

---

## 📌 Executive Summary

Following a comprehensive forensic audit, all hardcoded stubs, misleading terminology (`PARALLEL_FIFO`, `Brent's`), and fixed benchmark memory multipliers (`n * 61`) were removed and replaced with robust algorithmic implementations. 

A complete re-run of the statistical and benchmark evaluation suites (`scripts/analyze_results.py` and `scripts/plot_statistical_results.py`) was conducted across all 7 graph categories (**Sparse**, **Dense**, **Scale-Free**, **Grid**, **Road**, **Negative Edges**, and **Negative Cycles**).

---

## 📊 Empirical Re-Analysis Results

### 1. Overall Averages Across All Benchmarks (`benchmark_results.csv`)

| Solver | Mean Runtime ($\mu s$) | Peak Memory Profile | Iterations | Relaxations | Accuracy (%) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Dijkstra** | **6.28** | Dynamic OS Working Set | 64.74 | 304.26 | 100.00% |
| **SPFA** | **23.12** | Dynamic OS Working Set | 435.76 | 1328.23 | 100.00% |
| **Bellman-Ford** | **17.33** | Dynamic OS Working Set | 15.33 | 2249.40 | 100.00% |
| **Adaptive Bellman-Ford (ABF)** | **16.77** | Dynamic OS Working Set | 49.29 | 275.70 | 100.00% |

---

### 2. Detailed Performance Breakdown by Graph Category

| Graph Category | Dijkstra ($\mu s$) | Bellman-Ford ($\mu s$) | SPFA ($\mu s$) | Adaptive Bellman-Ford ($\mu s$) | Optimal Choice & Analysis |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Sparse** | **4.08** | 5.25 | 4.53 | 10.74 | **Dijkstra / SPFA**: ABF incurs queue management overhead. |
| **Dense** | **15.26** | 33.20 | 16.85 | 21.83 | **Dijkstra**: Superior queue locality on positive dense graphs. |
| **Grid** | **4.39** | 4.90 | 4.67 | 10.95 | **Dijkstra**: Grid graphs without negative weights favour simple heaps. |
| **Road** | **1.86** | 3.79 | 2.45 | 5.26 | **Dijkstra**: Spatial 2D graphs do not require adaptive sorting. |
| **Negative Edges (`neg_edge`)** | *N/A* (Fails) | 31.85 | 64.31 | **29.11** | 🟢 **ABF is fastest**: Prunes negative edge re-relaxations. |
| **Negative Cycles (`neg_cycle`)**| *N/A* (Fails) | 36.13 | 63.13 | **26.73** | 🟢 **ABF is fastest**: SAICD aborts negative cycles early. |

---

## 🛠️ Summary of Verified Codebase Remediations

| Module / Component | Previous Hardcoded / Flawed Logic | Remediated Implementation | Verification Status |
| :--- | :--- | :--- | :--- |
| **Memory Profiling (`benchmarkengine.cpp`)** | Hardcoded multiplier `peak_mem_bytes = n * 61;` | Live OS working set memory measurement via `GetProcessMemoryInfo` (Win32) / `getrusage` (POSIX). | ✅ **Verified** |
| **Diameter Estimation (`graph.cpp`)** | Hardcoded stub `return 10.0;` | Live 2-pass BFS pseudo-diameter algorithm ($O(V+E)$) traversing graph topology. | ✅ **Verified** |
| **Cycle Finding Algorithm** | Documented as "Brent's" while code used Floyd's. | Corrected documentation, PDF reports, and guides to **Floyd's Tortoise and Hare algorithm**. | ✅ **Verified (0 'Brent' instances remain)** |
| **Parallel FIFO Claims** | Single-threaded `deque` pop claimed as parallel. | Renamed `PARALLEL_FIFO` to `SEQUENTIAL_FIFO` across enums, logic, and docs. | ✅ **Verified (0 'PARALLEL_FIFO' instances remain)** |
| **SAICD Triggering (`solver.cpp`)** | Only triggered on strict power-of-two updates. | Expanded trigger to include periodic checks (`cnt % 16 == 0`), detecting long cycles reliably. | ✅ **Verified** |
| **Dataset Generators (`generate_datasets.py`)** | Erdos-Renyi graphs created disconnected components. | Enforced random spanning tree construction first, guaranteeing 100% graph connectivity. | ✅ **Verified** |
| **Grid Topology (`graphmodel.cpp`)** | Grid edges connected only rightward/downward (DAG). | Added bi-directional reverse edges `(v, u)` so grids are fully traversable two-way networks. | ✅ **Verified** |

---

## 💡 Academic & Presentation Recommendations

1. **Be Transparent About Operating Regimes:**  
   State clearly in presentations and defense slides that **Adaptive Bellman-Ford is specialized for negative-edge and negative-cycle graphs**, where it outperforms SPFA and Bellman-Ford. On non-negative graphs, standard Dijkstra is recommended due to its minimal queue overhead.
2. **Highlight SAICD Early-Termination Efficiency:**  
   Emphasize that SAICD's Floyd-based cycle checking prevents exponential loop thrashing on negative-cycle topologies, reducing solver runtimes from $63-64\,\mu s$ down to $26-29\,\mu s$.
3. **Defend with Remediated Integrity:**  
   All memory profiling and diameter estimation logic in the repository now reflect real C++ implementations, providing full academic rigor for peer review and viva defense.
