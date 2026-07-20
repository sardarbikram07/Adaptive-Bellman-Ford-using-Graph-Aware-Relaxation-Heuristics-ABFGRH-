# SSSP Thesis Viva & Examiner Q&A Guide

This guide compiles high-probability examiner questions, technical defense arguments, and detailed answers for your M.Tech thesis defense.

---

## Part 1: Algorithmic & Complexity Questions

### Q1: What is the primary difference between your proposed Adaptive Bellman-Ford (ABF) and the standard Bellman-Ford algorithm?
* **Answer:**  
  Standard Bellman-Ford executes a fixed $V-1$ relaxation passes over all edges $E$, leading to rigid $O(VE)$ complexity. In contrast, ABF introduces adaptive heuristics:
  1. **GAAS Scheduling:** Dynamically selects active node queue policies (Heap, FIFO, Deque) based on queue density.
  2. **Localized k-hop Bounded Search:** Restricts local searches to a depth $k_u$, preventing redundant node propagations from queuing globally.
  3. **Subtree-Aware Cycle Detection (SAICD):** Evaluates cycle closures along parent pointers in $O(1)$ amortized time, aborting immediately upon encountering negative cycles.

### Q2: Why does Dijkstra fail on negative-weight edges, and how does your algorithm handle negative weights?
* **Answer:**  
  Dijkstra operates on the greedy assumption that once a node is popped from the priority queue, its shortest path distance is finalized. This holds only for non-negative weights. Negative weights violate this assumption because a longer path of vertices might have a smaller cumulative weight. 
  Our ABF algorithm handles negative weights by allowing nodes to be re-queued and re-relaxed when a shorter path is discovered, similar to Bellman-Ford/SPFA, while using localized bounding searches to limit the frequency of these re-relaxations.

### Q3: How do you mathematically prove that restricting the local search depth to $k_u$ maintains correctness?
* **Answer:**  
  Correctness is preserved because the restriction only *defers* edge relaxations; it does not discard them. When a local traversal reaches the boundary depth $k_u$, the boundary node is pushed into the global queue $Q$. Since all nodes in $Q$ are eventually popped and relaxed, any deferred paths are guaranteed to be evaluated in a subsequent sweep. Because the algorithm continues until $Q$ is empty, all shortest-path distances converge to their optimal values (Bellman Optimality Principle).

### Q4: SPFA has an average time complexity of $O(E)$, but its worst-case is $O(VE)$. Under what conditions does SPFA degenerate, and how does ABF mitigate this?
* **Answer:**  
  SPFA degenerates on high-density graphs with negative edge weights and cycle structures. Nodes inside a negative cycle are pushed and popped repeatedly, causing exponential queue growth.
  ABF mitigates this through **SAICD**. By tracking update counts and verifying cycle closures using Floyd's Tortoise and Hare cycle-finding backtracking algorithm along parent pointers, ABF detects negative cycles within microseconds of their closure and aborts immediately, avoiding SPFA's endless loops.

---

## Part 2: Software Engineering & Optimization Questions

### Q5: How did you profile the SSSP solvers, and what bottlenecks did you identify?
* **Answer:**  
  We profiled our initial SSSP implementations and identified three major bottlenecks:
  1. **Heap Allocations in Loops:** Instantiating `std::queue` inside the local multi-hop search loop caused frequent heap allocations/deallocations.
  2. **Linear Queue Scans:** Popping from `AdaptiveQueue` using a heap policy performed slow $O(N)$ linear scans and $O(N)$ `deque::erase` operations.
  3. **RPS Floating-Point Overhead:** Computing `std::sqrt()` dynamically for out-degree divisor checks in every queue push added instruction latency.

### Q6: What optimizations did you implement to resolve these bottlenecks?
* **Answer:**  
  1. **Flat Vector Search Queues:** Pre-allocated a contiguous `std::vector` outside the solver loop, reducing heap allocations to zero during multi-hop traversals.
  2. **Heap-popping with Lazy Deletion:** Implemented `std::priority_queue` in `AdaptiveQueue` to fetch the minimum node in $O(\log N)$ time, skipping obsolete entries lazily.
  3. **Cached Divisors:** Precomputed and cached all out-degree square root divisors in the queue constructor, eliminating runtime floating-point `std::sqrt` calls.

### Q7: How did you track peak memory allocations thread-safely in the benchmark engine?
* **Answer:**  
  We utilized OS-level process working set profiling via `GetProcessMemoryInfo` (Windows `PSAPI`) and `getrusage` (POSIX). By capturing process memory snapshots before and after solver execution runs across trials, we track dynamic heap allocation deltas without introducing global `operator new` heap tracking overhead or DLL allocation instability.

---

## Part 3: Examiners' Critical Questions & Defenses

### Q8: What if the graph diameter estimate is incorrect? Does it break the algorithm?
* **Answer (Defense):**  
  No. The graph diameter is only used as a heuristic scaling factor to compute $k_u$. If the estimate is too large or too small, it only affects the efficiency of the local search bounds (making them search too deep or too shallow). The algorithm still converges to the correct shortest paths because the global queue handles any deferred relaxations.

### Q9: Why did you choose Floyd's Tortoise and Hare cycle-finding algorithm for SAICD?
* **Answer (Defense):**  
  Floyd's algorithm provides $O(1)$ auxiliary memory cycle verification by traversing the parent tree using two pointers (`slow` advancing 1 step and `fast` advancing 2 steps). Since parent pointers form a deterministic tree directed toward the source, any cycle closure guarantees pointer intersection within $O(C)$ steps, where $C$ is the cycle length.

### Q10: How do you verify that your benchmark runtimes are not affected by GUI thread latency?
* **Answer (Defense):**  
  All benchmarks are executed on a dedicated background worker thread (`QThread`). We measure thread execution times using the Win32 `GetThreadTimes()` API to query actual thread CPU cycles, separating CPU time from wall-clock time and GUI thread sleep intervals.
