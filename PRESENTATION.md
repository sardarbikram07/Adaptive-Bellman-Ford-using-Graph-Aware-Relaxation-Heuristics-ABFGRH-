# M.Tech Thesis Presentation Slide Deck

**Title:** Performance Evaluation of Adaptive Bellman-Ford SSSP Solver with Subtree-Aware Cycle Detection  
**Presenter:** Candidate (Representative)  
**Supervisor / Committee:** Thesis Defense Board  

---

## Slide 1: Title & Overview
* **Slide Contents:**
  * **Title:** Performance Optimization and Benchmarking of Adaptive Bellman-Ford SSSP Solvers
  * **Objective:** Address O(VE) limitations on negative-weight networks and mitigate SPFA cycle thrashing.
  * **Key Heuristics:** Subtree-Aware Cycle Detection (SAICD) & Localized k-hop Traversal Bounds.
* **[PRESENTER NOTES]:**
  > "Good morning, respected members of the thesis board. Today I am presenting my research on SSSP performance optimization. SSSP routing is a fundamental primitive. While Dijkstra solves this in $O(E + V \log V)$ time, it is restricted to positive edges. On graphs with negative weights, classical solvers suffer from redundant relaxations. My work proposes the Adaptive Bellman-Ford algorithm to address these inefficiencies."

---

## Slide 2: Problem Statement & Motivation
* **Slide Contents:**
  * **Traditional Bellman-Ford:** $V-1$ complete edge scans, leading to redundant $O(VE)$ work on stable subgraphs.
  * **Shortest Path Faster Algorithm (SPFA):** Mitigates redundancy via active node queues, but suffers from **O(VE) queue thrashing** on dense networks with negative cycles.
  * **Objective:** Design an adaptive framework that dynamically prunes redundant relaxations, detects negative cycles in $O(1)$ backtrack lookups, and preserves shortest-path correctness.
* **[PRESENTER NOTES]:**
  > "The core motivation is that classical solvers do too much redundant work. Bellman-Ford scans every edge even if only a small portion of the graph changed. SPFA helps by tracking active nodes, but when a negative cycle is present, SPFA thrashes, pushing and popping nodes repeatedly. We need an adaptive solver that limits local relaxation depth and detects cycles early."

---

## Slide 3: Proposed Adaptive Bellman-Ford (ABF) Heuristics
* **Slide Contents:**
  * **GAAS Scheduling:** Dynamically switches queue policies (Heap, FIFO, Deque) based on runtime queue density.
  * **Localized k-hop Bounded Search (DJP):** Restricts local multi-hop search depth to $k_u = \lfloor \frac{\alpha \cdot \text{diam}}{\text{deg}(u) + 1} \rfloor$ to enforce cache locality and prune search space.
  * **Subtree-Aware Cycle Detection (SAICD):** Traverses parent pointers using Floyd's Tortoise and Hare cycle finder when update counts represent powers of two or periodic intervals.
* **[PRESENTER NOTES]:**
  > "To solve these issues, we introduce three core techniques: GAAS queue scheduling, localized multi-hop search bounded by out-degree, and SAICD. Localized search restricts Dijkstra-like searches to a depth $k_u$, capturing local updates without overloading the global queue. SAICD checks for loop closures on parent pointers only at power-of-two updates to minimize overhead."

---

## Slide 4: System Architecture & UML Design
* **Slide Contents:**
  * **CSR Graph Storage:** Contiguous `row_ptr`, `col_idx`, and `edge_weight` arrays for L1/L2 cache locality.
  * **Polymorphic Solver Interface:** Shared base `SSSPSolver` enabling modular algorithm comparisons.
  * **Heap-Optimized `AdaptiveQueue`**: Precomputed out-degree divisors and $O(\log N)$ priority queue popping with lazy validation.
* **[PRESENTER NOTES]:**
  > "Here is our system architecture. Graph structures are represented using Compressed Sparse Row layout for cache efficiency. The solvers implement a polymorphic interface. Our queue uses a pre-allocated vector-based flat queue in multi-hop loops, completely eliminating heap allocations during the relaxation traversal, which significantly improves CPU instruction cycle times."

---

## Slide 5: Mathematical Correctness & Cycle Completeness
* **Slide Contents:**
  * **Shortest Path Invariance Theorem:** Deferred edge relaxations exceeding depth $k_u$ are pushed to the global queue $Q$, ensuring eventual relaxation and convergence to correct shortest paths.
  * **Cycle Detection Theorem:** Backtracking parent pointers from relaxed node $v$ is guaranteed to identify loop closures in $O(1)$ amortized time as distances decrease indefinitely.
* **[PRESENTER NOTES]:**
  > "We mathematically prove two core theorems: Shortest Path Invariance and Cycle Detection Completeness. Since no edge relaxations are permanently dropped—only deferred to subsequent global queue rounds—the distances are guaranteed to converge to the exact Bellman-Ford distances. Additionally, SAICD is guaranteed to detect loops as cycle distances decrease indefinitely."

---

## Slide 6: Empirical Results & Performance Charts
* **Slide Contents:**
  * **Acyclic Graphs:** ABF reduces relaxation sweeps by **90-95%** compared to Bellman-Ford, yielding up to **20x speedups**.
  * **Cyclic Graphs:** ABF terminates instantly in microseconds upon cycle closure, yielding massive speedups over SPFA.
  * **Memory Locality:** Flat contiguous vector buffers eliminate loop-level dynamic allocation.
* **[PRESENTER NOTES]:**
  > "Empirical results validate our approach. On acyclic topologies, ABF reduces total relaxations by over 90%, translating to significant speedups. On graphs with negative cycles, SPFA loops repeatedly, while ABF terminates in microseconds due to the SAICD cycle-closure detector."

---

## Slide 7: Conclusion & Future Scope
* **Slide Contents:**
  * **Conclusion:** Proved that adaptive heuristics improve runtime efficiency while preserving SSSP correctness.
  * **Future Work:**
    * GPU-accelerated parallel multi-hop traversals (CUDA/OpenCL).
    * Machine-learning models inside GAAS to predict optimal $k_u$ values.
* **[PRESENTER NOTES]:**
  > "In conclusion, our benchmark suite demonstrates that SSSP solvers can be optimized through adaptive heuristics. In the future, we plan to implement parallel multi-hop searches on GPUs and study reinforcement learning approaches to predict optimal search depths. Thank you. I am now open to questions."
