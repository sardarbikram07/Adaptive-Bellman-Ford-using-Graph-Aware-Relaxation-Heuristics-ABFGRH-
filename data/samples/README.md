# Sample Graphs Suite

This directory contains lightweight sample graph datasets to verify and test the Single-Source Shortest Path (SSSP) solvers (Dijkstra, Bellman-Ford, SPFA, Adaptive Bellman-Ford).

## Format Specifications
All files are formatted in standard SNAP space-separated text format:
*   Lines starting with `#` are comments or header annotations and are ignored by the parser.
*   Each data line specifies a directed edge in the format:
    ```text
    source_node_id target_node_id weight
    ```
*   `source_node_id` and `target_node_id` are 0-indexed integers.
*   `weight` is a floating-point value.

---

## File Manifest

### 1. `pos_sample.txt`
*   **Description**: A directed graph containing only positive-weight edges.
*   **Nodes**: 4, **Edges**: 5
*   **Purpose**: Verify Dijkstra, Bellman-Ford, SPFA, and ABF correctness on standard positive networks. All solvers should yield identical distances.
*   **Expected Distances from Source (Node 0)**:
    *   Node 0: `0.0`
    *   Node 1: `3.0` (path: `0 -> 2 -> 1`)
    *   Node 2: `1.0` (path: `0 -> 2`)
    *   Node 3: `6.0` (path: `0 -> 2 -> 1 -> 3` or `0 -> 2 -> 3`)

### 2. `neg_sample.txt`
*   **Description**: A directed graph containing negative-weight edges but **no negative-weight cycles**.
*   **Nodes**: 5, **Edges**: 9
*   **Purpose**: Test solver compatibility on negative edge weights. Dijkstra will fail or produce incorrect results on this graph, while Bellman-Ford, SPFA, and ABF will converge to the correct values.
*   **Expected Distances from Source (Node 0)**:
    *   Node 0: `0.0`
    *   Node 1: `2.0` (path: `0 -> 2 -> 3 -> 1`)
    *   Node 2: `7.0` (path: `0 -> 2`)
    *   Node 3: `4.0` (path: `0 -> 2 -> 3`)
    *   Node 4: `-2.0` (path: `0 -> 2 -> 3 -> 1 -> 4`)

### 3. `cycle_sample.txt`
*   **Description**: A directed graph containing a **negative-weight cycle** (`1 -> 2 -> 3 -> 1` with a weight sum of `-4.0`).
*   **Nodes**: 4, **Edges**: 4
*   **Purpose**: Verify cycle detection. All SSSP solvers (except Dijkstra, which may run indefinitely or fail) should detect the negative cycle. Adaptive Bellman-Ford uses SAICD to detect it instantly in a fraction of a millisecond.
