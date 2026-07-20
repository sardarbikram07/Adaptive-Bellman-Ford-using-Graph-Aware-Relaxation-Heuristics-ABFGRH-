# Developer and Architecture Guide

This guide is designed for developers who wish to understand the internal architecture, algorithms, and heuristics of the **Adaptive Bellman-Ford using Graph-Aware Relaxation Heuristics (ABFGRH)** project, or extend the codebase.

---

## 1. Architectural System Overview

The project is structured into three decoupled layers:
1.  **Core Library (`abfgrh_lib`)**:
    *   `abfgrh/graph.hpp`/`graph.cpp`: Represents graph data using a cache-friendly CSR format.
    *   `abfgrh/solver.hpp`/`solver.cpp`: Decoupled solvers executing SSSP (Dijkstra, Bellman-Ford, SPFA, ABF).
    *   `abfgrh/scheduler.hpp`/`scheduler.cpp`: Adaptive scheduling queue policy structures.
    *   `abfgrh/metrics.hpp`/`metrics.cpp`: Diagnostic metrics tracking.
2.  **Benchmarking & CLI Utilities**:
    *   `benchmarks/`: Automated tools executing statistical runs (N=30) and parsing records.
    *   `scripts/`: Dataset generation and graph plotting utilities.
3.  **Graphical Interface (`abfgrh_gui`)**:
    *   `src/pages/`, `include/pages/`: Modular page views managed via a central QStackedWidget sidebar navigation layout in `mainwindow.cpp`.

---

## 2. Core Heuristics and Algorithms

Adaptive Bellman-Ford (ABF) implements three core graph-aware heuristics to minimize redundant computation:

### A. Compressed Sparse Row (CSR) Graph Storage
Standard adjacency list representations involve fragmented heap-allocated nodes, leading to severe CPU cache thrashes during edge sweeps. The `Graph` class utilizes the CSR format, storing all topology details in three flat contiguous vectors:
*   `edge_weight_`: Contiguous array of all edge weights.
*   `col_idx_`: Target node identifiers matching each edge.
*   `row_ptr_`: Pointers mapping the start index of outgoing edges for each node.
*   **Performance Impact**: Outgoing edge sweeps map directly to linear memory reads, maximizing L1/L2 data cache hits.

### B. Graph-Aware Adaptive Scheduler (GAAS)
Rather than relying on a static FIFO queue (like SPFA) or a binary heap (like Dijkstra), the solver utilizes an `AdaptiveQueue` that dynamically switches its popping strategy depending on graph properties and queue congestion metrics:
1.  **Heap Priority Queue (Dijkstra-style)**: Chosen when queue size is very small ($q < 64$). Selects the node with the absolute minimum distance to prevent redundant relaxations.
2.  **Parallel FIFO (Bellman-Ford/SPFA-style)**: Selected when queue density is high (active nodes exceed 15% of total nodes and average degree $> 8.0$). Uses a simple fast FIFO queue to maximize relaxation throughput.
3.  **RPS-Prioritized Deque with Large Label Last (LLL)**: Selected for general sparse settings. Nodes are ordered based on their **Relaxation Potential Score (RPS)**:
    $$\text{RPS}_u = \frac{\Delta d_u}{\sqrt{\text{deg}_u} + 1}$$
    Where $\Delta d_u$ is the reduction in distance at node $u$ and $\text{deg}_u$ is its out-degree. Nodes with higher relaxation potentials are prioritized. If the popped node's distance exceeds the running average of active queue items, it is moved to the back (LLL heuristic).

### C. Subtree-Aware Cycle Detection (SAICD)
To prevent the thrashes associated with counting iterations up to $V$ (standard SPFA), SAICD performs a fast back-track cycle check using Floyd's Tortoise and Hare cycle-finding algorithm:
*   A parent tree is maintained during relaxations (`result.parents`).
*   When a node $target$ undergoes consecutive relaxations, if its relaxation count exceeds 8 and represents a power of two ($16, 32, 64, \dots$), a cycle backtracking search is triggered.
*   By traversing the parent pointers using a slow/fast pointer check, SAICD detects cycle closures in $O(1)$ amortized backtrack steps, terminating immediately:
    ```cpp
    bool is_cycle_present_saicd(const std::vector<NodeId>& parents, NodeId updated_node);
    ```

### D. Localized $k$-hop Bounded Search
Popping nodes from a global queue incurs thread synchronization/indexing overhead. ABF defines a localized multi-hop search limit $k_u$ for each popped node:
$$k_u = \text{clamp}\left( \left\lfloor \frac{\alpha \cdot \text{Diameter}}{\text{deg}_u + 1} \right\rfloor, 1, k_{\text{max}} \right)$$
Starting from the popped node, a local Dijkstra-like traversal is executed within a search depth of $k_u$ using a pre-allocated flat vector (`local_q`). Relaxations within the $k$-hop boundary bypass the global queue completely. Nodes at the $k_u$ boundary are pushed back to the global queue.

---

## 3. Extending the Codebase

### A. How to Add a New SSSP Solver
1.  **Define Interface**: Create your class inheriting from `abfgrh::SSSPSolver` in `include/abfgrh/solver.hpp`:
    ```cpp
    class MyCustomSolver : public SSSPSolver {
    public:
        SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) override;
    };
    ```
2.  **Implement Solver**: Write the implementation in `src/solver.cpp`.
3.  **Integrate with GUI**:
    *   Open `src/pages/algorithmspage.cpp` and add the option to the selection widgets.
    *   Open `src/pages/benchmarkpage.cpp` and update the test loop to execute your solver.

### B. How to Add a New Page to the GUI Dashboard
1.  **Create Page Class**: Inherit from `QWidget` in `include/pages/mypage.hpp` and `src/pages/mypage.cpp`.
2.  **Register Target**: Add your header and source files to the `abfgrh_gui` list in `CMakeLists.txt`.
3.  **Integrate into Sidebar**:
    *   In `include/mainwindow.hpp`, add your page member pointer: `MyPage* myPage;`.
    *   In `src/mainwindow.cpp` constructor:
        ```cpp
        myPage = new MyPage(this);
        contentStackedWidget->addWidget(myPage);
        ```
    *   Add a corresponding list item to the sidebar navigation tree and hook up its click signal to switch the stacked widget index.
