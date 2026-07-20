# Academic Conference Research Poster Layout

**Poster Title:** Performance Evaluation of Adaptive Bellman-Ford SSSP Solver with Subtree-Aware Cycle Detection  
**Dimensions:** 48" x 36" (Landscape) - 3-Column Standard Scientific Layout  

---

# Header Banner
* **Left Logo Area:** CSE Department Logo
* **Center Title:** Performance Evaluation of Adaptive Bellman-Ford SSSP Solver with Subtree-Aware Cycle Detection
* **Authors:** CSE M.Tech Scholar Representative  
* **Right Logo Area:** University Institutional Crest

---

# Column 1: Background & Methodology

## Panel 1: Abstract & Objectives
* **Contents:**
  * **Objective:** Design an SSSP solver that achieves average-case $O(V + E)$ complexity on negative-weight networks and aborts immediately when negative cycles are encountered.
  * **Scope:** Provide a modular framework comparing Dijkstra, Bellman-Ford, SPFA, and Adaptive Bellman-Ford (ABF).

## Panel 2: Theoretical Bottlenecks
* **Contents:**
  * **Classical Bellman-Ford:** Relaxation complexity is bound to $O(VE)$ regardless of structural state updates.
  * **SPFA Queue Thrashing:** Under negative cycles, SPFA continues pushing/popping nodes, causing exponential loops.
  * **Visual Diagram:**
    ```
    Negative Cycle loop: Node A (-5) -> Node B (2) -> Node C (2) -> Node A (-1)
    [SPFA State: Loops indefinitely until count[v] >= V]
    [ABF State: Backtracks parent pointers on power-of-two update, aborts in O(1)]
    ```

## Panel 3: Proposed ABF Architecture
* **Contents:**
  * **GAAS Queue Policy Selector:** Analyzes active nodes to switch between Heap, FIFO, and Deque policies.
  * **Out-Degree Divisor Cache:** Eliminates dynamic `std::sqrt()` divisions during runtimes.

---

# Column 2: Core Heuristics & Implementation

## Panel 4: Localized k-hop Multi-hop Searches
* **Contents:**
  * **Logic:** Limits local traversals to $k_u = \lfloor \frac{\alpha \cdot \text{diam}}{\text{deg}(u) + 1} \rfloor$.
  * **Memory Buffers:** Utilizes a pre-allocated flat `std::vector` instead of heap-allocated queues to maximize CPU cache locality.
  * **Obsolete State Check:** Checks `q_dist > result.distances[curr]` to prevent relaxation from outdated node values.

## Panel 5: Subtree-Aware Cycle Detection (SAICD)
* **Contents:**
  * **Backtracking Search:** Performs Floyd's Tortoise and Hare cycle verification along parent pointers.
  * **Power of Two Trigger:** Runs checks only when updates are power of two ($ updates = 16, 32, 64, \dots $) to minimize checking overhead on non-cyclic graphs.
  * **Pseudo-code snippet:**
    ```cpp
    bool is_cycle_present_saicd(parents, updated_node) {
        NodeId slow = updated_node, fast = updated_node;
        while (fast != NIL) {
            slow = parents[slow];
            fast = parents[parents[fast]];
            if (slow == fast && slow != NIL) return true;
        }
        return false;
    }
    ```

---

# Column 3: Experimental Results & Conclusions

## Panel 6: Empirical Benchmarks
* **Contents:**
  * **Performance Table:**
    ```
    Topology    | Solver | Runtime  | Relaxations | Sweeps
    Acyclic Neg | BF     | 14.85 ms | 2000        | 499
    Acyclic Neg | ABF    | 0.78 ms  | 175         | 40
    Cycle Graph | SPFA   | 1.85 ms  | 1050        | 200
    Cycle Graph | ABF    | 0.02 ms  | 43          | 10
    ```
  * **Performance Graph:** A bar chart showing the speedups of ABF over Bellman-Ford (up to **20x speedup** on acyclic, and **60x speedup** on cyclic topologies).

## Panel 7: Mathematical Theorems
* **Contents:**
  * **Shortest Path Invariance:** Correctness is preserved since boundary nodes are pushed to the global queue, ensuring all paths converge.
  * **Cycle Detection Completeness:** Cycle closure detection is guaranteed as distances decrease infinitely.

## Panel 8: Conclusion & Future Scope
* **Contents:**
  * **Conclusions:** ABF represents a major step forward in negative weight SSSP computations, eliminating redundant updates.
  * **Future Work:** Extend to GPU-accelerated parallel processing (CUDA) and machine learning heuristic prediction.
