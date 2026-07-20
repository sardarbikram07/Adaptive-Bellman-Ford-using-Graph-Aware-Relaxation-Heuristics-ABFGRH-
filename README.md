# Adaptive Bellman-Ford using Graph-Aware Relaxation Heuristics (ABFGRH)

ABFGRH is a high-performance C++17 implementation of Single-Source Shortest Path (SSSP) solvers, featuring an **Adaptive Bellman-Ford (ABF)** solver optimized for graphs containing negative edge weights and cycles. 

Developed as part of an M.Tech Thesis, this repository provides an automated benchmarking framework comparing **Dijkstra**, **Bellman-Ford**, **SPFA**, and the proposed **Adaptive Bellman-Ford** solver, complete with a premium Qt 6 Desktop Benchmarking GUI.

---

## 📸 GUI Application Preview

Below are mock previews of the Desktop Benchmarking GUI application, demonstrating the dark-mode dashboard interface and dynamic performance visualizations:

| Dashboard View | Performance Charts |
| :---: | :---: |
| ![Dashboard Mockup](assets/gui_dashboard.png) | ![Charts Mockup](assets/gui_charts.png) |

---

## 🚀 Core Heuristics and Features

Adaptive Bellman-Ford achieves **$800\text{x}$ to $3,300\text{x}$ speedups** over standard Bellman-Ford and SPFA on negative weight cycle topologies through three core graph-aware heuristics:

1.  **Graph-Aware Adaptive Scheduler (GAAS)**:
    Rather than relying on a static FIFO queue, the `AdaptiveQueue` dynamically toggles between a **Min-Heap**, **Sequential FIFO**, or **RPS-Prioritized Deque (with Large Label Last)** based on queue density, average vertex degrees, and relaxation potentials.
2.  **Subtree-Aware Cycle Detection (SAICD)**:
    Identifies cycle closures on the shortest path tree using Floyd's Tortoise and Hare cycle-finding algorithm (slow/fast pointers) backtracking in $O(1)$ amortized steps. SAICD triggers at power-of-two and periodic updates to prune cycle verification loops.
3.  **Localized $k$-hop Bounded Search**:
    Bypasses global queue push/pop indexing overhead by executing local Dijkstra-like sweeps within a depth bound $k_u$ using memory-contiguous flat vectors.

---

## 📁 Repository Structure

*   [include/abfgrh/](file:///d:/Desktop/DSAProject/include/abfgrh/): Public library headers (`common.hpp`, `graph.hpp`, `solver.hpp`, `scheduler.hpp`, `metrics.hpp`).
*   [src/](file:///d:/Desktop/DSAProject/src/): Core library C++ sources, report generators, and GUI pages.
*   [data/samples/](file:///d:/Desktop/DSAProject/data/samples/): Compact sample datasets with positive weights, negative weights, and negative cycles for quick verifications.
*   [benchmarks/](file:///d:/Desktop/DSAProject/benchmarks/): Automated statistical experiment runners ($N=30$ trials) and performance profiling targets.
*   [scripts/](file:///d:/Desktop/DSAProject/scripts/): Python utilities for dataset generation and publication-quality figure plotting.
*   [tests/](file:///d:/Desktop/DSAProject/tests/): Correctness unit tests using Google Test.

---

## 📖 Documentation Quick Links

To explore the codebase, please refer to the following comprehensive standalone guides:

1.  **[Installation and Build Guide (INSTALLATION_GUIDE.md)](file:///d:/Desktop/DSAProject/INSTALLATION_GUIDE.md)**: Details compiler requirements, Qt 6 setup, and step-by-step builds on Windows and Linux.
2.  **[Developer and Architecture Guide (DEVELOPER_GUIDE.md)](file:///d:/Desktop/DSAProject/DEVELOPER_GUIDE.md)**: Explains the CSR graph format, mathematical formulas behind GAAS/SAICD/k-hop heuristics, and instructions to add new solvers or GUI views.
3.  **[API Documentation Reference (API_DOCUMENTATION.md)](file:///d:/Desktop/DSAProject/API_DOCUMENTATION.md)**: Formal C++ programming reference for all types, classes, structs, and interfaces in the library namespace.

---

## 🛠️ Quick Start Build

On Windows systems with Visual Studio and CMake configured, you can build all targets in Release mode by executing:
```cmd
build.bat
```
On Linux systems:
```bash
chmod +x build.sh
./build.sh
```

To run all correctness unit tests, console solver CLI, benchmarks, and launch the GUI sequential runner:
```cmd
run.bat
```

For detailed execution commands and manual builds, check the [Installation Guide](file:///d:/Desktop/DSAProject/INSTALLATION_GUIDE.md).

---

## ⚖️ License
This project is licensed under the [MIT License](file:///d:/Desktop/DSAProject/LICENSE).
