# API Documentation Reference

This document provides a technical C++ API reference for the core components of the **Adaptive Bellman-Ford using Graph-Aware Relaxation Heuristics (ABFGRH)** solver library. All components reside under the `abfgrh` namespace.

---

## 1. Type Aliases and Constants

Defined in [common.hpp](file:///d:/Desktop/DSAProject/include/abfgrh/common.hpp):

### Type Aliases
*   `using NodeId = uint32_t;`
    Type definition for vertex/node identifiers.
*   `using Weight = double;`
    Type definition for edge weights and path distances.

### Constants
*   `constexpr Weight INF = std::numeric_limits<Weight>::infinity();`
    Represents an unreachable vertex distance (infinity).
*   `constexpr NodeId NIL = std::numeric_limits<NodeId>::max();`
    Represents a null parent/predecessor or uninitialized vertex identifier.

### Structures
*   `struct Edge`
    ```cpp
    struct Edge {
        NodeId target;
        Weight weight;
    };
    ```
    *   `target`: Destination node of the directed edge.
    *   `weight`: Weight value of the edge.
*   `struct SolverResult`
    ```cpp
    struct SolverResult {
        std::vector<Weight> distances;
        std::vector<NodeId> parents;
        bool has_negative_cycle;
    };
    ```
    *   `distances`: Flat vector containing SSSP shortest path distances from source to all nodes.
    *   `parents`: Predecessor map vector mapping each vertex to its parent on the shortest-path tree (contains `NIL` if source or unreachable).
    *   `has_negative_cycle`: True if a negative cycle was detected during traversal, causing distance results to be unstable/invalid.

---

## 2. Graph Storage Representation

### `class Graph`
Defined in [graph.hpp](file:///d:/Desktop/DSAProject/include/abfgrh/graph.hpp). Represents the graph using Compressed Sparse Row (CSR) storage format.

*   `Graph() = default;`
    Constructs an empty graph.
*   `explicit Graph(const std::string& filepath);`
    Parses a space-separated or comma-separated edge list file (e.g. SNAP or CSV).
*   `Graph(size_t num_nodes, const std::vector<std::pair<NodeId, Edge>>& temp_edges);`
    Constructs a graph programmatically using a vector of source-edge pairs.
*   `size_t get_num_nodes() const noexcept;`
    Returns the total number of nodes in the graph.
*   `size_t get_num_edges() const noexcept;`
    Returns the total number of directed edges in the graph.
*   `size_t get_out_degree(NodeId u) const;`
    Returns the number of outgoing edges starting from vertex `u`.
*   `std::vector<Edge> get_outgoing_edges(NodeId u) const;`
    Returns a copy vector listing all outgoing edges from vertex `u`.
*   `double estimate_diameter() const;`
    Estimates the diameter parameter of the graph (used to tune $k$-hop search depth bounds).
*   `const std::vector<size_t>& get_row_ptr() const noexcept;`
    Returns the row index pointer array of the CSR representation.
*   `const std::vector<NodeId>& get_col_idx() const noexcept;`
    Returns the column index array (target nodes) of the CSR representation.
*   `const std::vector<Weight>& get_edge_weight() const noexcept;`
    Returns the edge weight array of the CSR representation.

---

## 3. SSSP Solvers

### `class SSSPSolver` (Abstract Base)
Defined in [solver.hpp](file:///d:/Desktop/DSAProject/include/abfgrh/solver.hpp).

*   `virtual ~SSSPSolver() = default;`
    Polymorphic virtual destructor.
*   `virtual SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) = 0;`
    Computes SSSP distances from `source` node on `g` and logs runtime counters to `metrics`.

### Concrete Solver Subclasses
All subclasses override the `solve` interface method:
*   `class DijkstraSolver`
    Priority-queue-based Dijkstra implementation. **Note**: Yields incorrect results or loops indefinitely on graphs containing negative edge weights.
*   `class BellmanFordSolver`
    Standard Bellman-Ford O(VE) baseline solver featuring early-termination optimizations on acyclic graphs.
*   `class SPFASolver`
    Shortest Path Faster Algorithm queue-based relaxation solver.
*   `class ABFGRHSolver`
    Proposed Adaptive Bellman-Ford solver.
    *   **Constructor**: `ABFGRHSolver(double alpha = 0.5, size_t k_max = 2);`
        *   `alpha`: Tuning coefficient determining local $k$-hop search bounds.
        *   `k_max`: Maximum permissible $k$-hop search depth (prevents excessive local sweeps).

---

## 4. Diagnostics and Metrics

### `class MetricsTracker`
Defined in [metrics.hpp](file:///d:/Desktop/DSAProject/include/abfgrh/metrics.hpp). Contains atomic counters to profile algorithm execution steps.

*   `MetricsTracker();`
    Initializes all metrics to zero.
*   `void reset();`
    Resets all counts and timers.
*   `void print_summary() const;`
    Prints execution metrics to standard output.
*   **Member Variables**:
    *   `std::atomic<size_t> relaxation_count;`
        Number of edge relaxation attempts.
    *   `std::atomic<size_t> cycle_checks;`
        Number of active cycle check evaluations.
    *   `std::atomic<size_t> iteration_count;`
        Number of global loop iterations or queue pop sweeps.
    *   `std::atomic<size_t> queue_operations;`
        Number of queue push/pop elements processed.
    *   `std::chrono::high_resolution_clock::duration solve_time;`
        High-resolution wall-clock duration of the solver execution.

---

## 5. Queue Scheduling

Defined in [scheduler.hpp](file:///d:/Desktop/DSAProject/include/abfgrh/scheduler.hpp).

### `enum class QueuePolicy`
Specifies the scheduler queue popping strategy:
*   `PRIORITY_HEAP`: Pops the vertex with the minimum distance.
*   `SEQUENTIAL_FIFO`: Standard unprioritized sequential FIFO popping.
*   `RPS_PRIORITIZED_DEQUE`: Pops from a double-ended queue prioritized by Relaxation Potential Score (RPS) and Large Label Last (LLL) heuristics.

### `class AdaptiveQueue`
A multi-strategy hybrid queue.
*   `AdaptiveQueue(size_t num_nodes, const Graph& g);`
    Initializes queue structures and precomputes degree coefficients.
*   `void push(NodeId u, Weight dist, Weight prev_dist, size_t out_degree);`
    Pushes node `u` using SLF + RPS insertion metrics.
*   `NodeId pop(QueuePolicy policy);`
    Pops node according to the active scheduling policy.
*   `bool is_empty() const noexcept;`
    Returns true if there are no active nodes in the queue.
*   `size_t size() const noexcept;`
    Returns the number of active nodes.
*   `double get_mean() const noexcept;`
    Returns the running average distance of all active nodes.

### Helper Function
*   `QueuePolicy select_policy(size_t q_count, double density, size_t total_nodes);`
    Determines the optimal queue scheduling policy based on the current queue size, graph density, and total vertices.
