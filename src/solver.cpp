#include "abfgrh/solver.hpp"
#include "abfgrh/scheduler.hpp"
#include <chrono>
#include <queue>
#include <cmath>
#include <iostream>

namespace abfgrh {

// --- Dijkstra Solver ---
SolverResult DijkstraSolver::solve(const Graph& g, NodeId source, MetricsTracker& metrics) {
    auto start = std::chrono::high_resolution_clock::now();
    SolverResult result;
    size_t n = g.get_num_nodes();
    result.distances.assign(n, INF);
    result.parents.assign(n, NIL);
    result.has_negative_cycle = false;
    
    if (source >= n) {
        auto end = std::chrono::high_resolution_clock::now();
        metrics.solve_time = end - start;
        return result;
    }
    
    using PQElement = std::pair<Weight, NodeId>;
    std::priority_queue<PQElement, std::vector<PQElement>, std::greater<PQElement>> pq;
    
    result.distances[source] = 0.0;
    pq.push({0.0, source});
    metrics.queue_operations++;
    
    const auto& row_ptr = g.get_row_ptr();
    const auto& col_idx = g.get_col_idx();
    const auto& edge_weight = g.get_edge_weight();
    
    while (!pq.empty()) {
        auto [dist, u] = pq.top();
        pq.pop();
        metrics.queue_operations++;
        metrics.iteration_count++;
        
        if (dist > result.distances[u]) continue;
        
        size_t start_idx = row_ptr[u];
        size_t end_idx = row_ptr[u + 1];
        for (size_t i = start_idx; i < end_idx; ++i) {
            NodeId target = col_idx[i];
            Weight weight = edge_weight[i];
            metrics.relaxation_count++;
            if (result.distances[u] + weight < result.distances[target]) {
                result.distances[target] = result.distances[u] + weight;
                result.parents[target] = u;
                pq.push({result.distances[target], target});
                metrics.queue_operations++;
            }
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    metrics.solve_time = end - start;
    return result;
}

// --- Bellman-Ford Solver ---
SolverResult BellmanFordSolver::solve(const Graph& g, NodeId source, MetricsTracker& metrics) {
    auto start = std::chrono::high_resolution_clock::now();
    SolverResult result;
    size_t n = g.get_num_nodes();
    result.distances.assign(n, INF);
    result.parents.assign(n, NIL);
    result.has_negative_cycle = false;
    
    if (source >= n) {
        auto end = std::chrono::high_resolution_clock::now();
        metrics.solve_time = end - start;
        return result;
    }
    
    result.distances[source] = 0.0;
    
    const auto& row_ptr = g.get_row_ptr();
    const auto& col_idx = g.get_col_idx();
    const auto& edge_weight = g.get_edge_weight();
    
    // V-1 relaxation passes
    for (size_t i = 0; i < n - 1; ++i) {
        metrics.iteration_count++;
        bool any_update = false;
        for (NodeId u = 0; u < n; ++u) {
            if (result.distances[u] == INF) continue;
            size_t start_idx = row_ptr[u];
            size_t end_idx = row_ptr[u + 1];
            for (size_t idx = start_idx; idx < end_idx; ++idx) {
                NodeId target = col_idx[idx];
                Weight weight = edge_weight[idx];
                metrics.relaxation_count++;
                if (result.distances[u] + weight < result.distances[target]) {
                    result.distances[target] = result.distances[u] + weight;
                    result.parents[target] = u;
                    any_update = true;
                }
            }
        }
        if (!any_update) break; // Terminate early if stable
    }
    
    // V-th pass to check for negative cycles
    for (NodeId u = 0; u < n; ++u) {
        if (result.distances[u] == INF) continue;
        size_t start_idx = row_ptr[u];
        size_t end_idx = row_ptr[u + 1];
        for (size_t idx = start_idx; idx < end_idx; ++idx) {
            NodeId target = col_idx[idx];
            Weight weight = edge_weight[idx];
            metrics.cycle_checks++;
            if (result.distances[u] + weight < result.distances[target]) {
                result.has_negative_cycle = true;
                break;
            }
        }
        if (result.has_negative_cycle) break;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    metrics.solve_time = end - start;
    return result;
}

// --- SPFA Solver ---
SolverResult SPFASolver::solve(const Graph& g, NodeId source, MetricsTracker& metrics) {
    auto start = std::chrono::high_resolution_clock::now();
    SolverResult result;
    size_t n = g.get_num_nodes();
    result.distances.assign(n, INF);
    result.parents.assign(n, NIL);
    result.has_negative_cycle = false;
    
    if (source >= n) {
        auto end = std::chrono::high_resolution_clock::now();
        metrics.solve_time = end - start;
        return result;
    }
    
    std::queue<NodeId> q;
    std::vector<bool> in_queue(n, false);
    std::vector<size_t> count(n, 0);
    
    result.distances[source] = 0.0;
    q.push(source);
    metrics.queue_operations++;
    in_queue[source] = true;
    
    const auto& row_ptr = g.get_row_ptr();
    const auto& col_idx = g.get_col_idx();
    const auto& edge_weight = g.get_edge_weight();
    
    while (!q.empty()) {
        NodeId u = q.front();
        q.pop();
        metrics.queue_operations++;
        metrics.iteration_count++;
        in_queue[u] = false;
        
        size_t start_idx = row_ptr[u];
        size_t end_idx = row_ptr[u + 1];
        for (size_t i = start_idx; i < end_idx; ++i) {
            NodeId target = col_idx[i];
            Weight weight = edge_weight[i];
            metrics.relaxation_count++;
            if (result.distances[u] + weight < result.distances[target]) {
                result.distances[target] = result.distances[u] + weight;
                result.parents[target] = u;
                
                if (!in_queue[target]) {
                    q.push(target);
                    metrics.queue_operations++;
                    in_queue[target] = true;
                    count[target]++;
                    
                    metrics.cycle_checks++;
                    if (count[target] >= n) {
                        result.has_negative_cycle = true;
                        // Empty queue to terminate
                        std::queue<NodeId> empty_q;
                        std::swap(q, empty_q);
                        break;
                    }
                }
            }
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    metrics.solve_time = end - start;
    return result;
}

// --- ABFGRH Solver ---
SolverResult ABFGRHSolver::solve(const Graph& g, NodeId source, MetricsTracker& metrics) {
    auto start = std::chrono::high_resolution_clock::now();
    SolverResult result;
    size_t n = g.get_num_nodes();
    result.distances.assign(n, INF);
    result.parents.assign(n, NIL);
    result.has_negative_cycle = false;
    
    if (source >= n) {
        auto end = std::chrono::high_resolution_clock::now();
        metrics.solve_time = end - start;
        return result;
    }
    
    std::vector<uint32_t> update_counts(n, 0);
    result.distances[source] = 0.0;
    
    AdaptiveQueue Q(n, g);
    Q.push(source, 0.0, INF, g.get_out_degree(source));
    metrics.queue_operations++;
    
    double diam = g.estimate_diameter();
    double density = static_cast<double>(g.get_num_edges()) / n;
    
    const auto& row_ptr = g.get_row_ptr();
    const auto& col_idx = g.get_col_idx();
    const auto& edge_weight = g.get_edge_weight();
    
    struct LocalNode {
        NodeId id;
        Weight dist;
        uint32_t depth;
    };
    // Pre-allocated flat queue for local multi-hop search (avoids heap allocations)
    std::vector<LocalNode> local_q;
    local_q.reserve(1024);
    
    try {
        while (!Q.is_empty()) {
            metrics.iteration_count++;
            QueuePolicy policy = select_policy(Q.size(), density, n);
            NodeId u = Q.pop(policy);
            if (u == NIL) break;
            metrics.queue_operations++;
            
            size_t k_u = compute_k_u(u, diam, g);
            
            // Perform k-bounded Local Multi-hop search (DJP)
            local_q.clear();
            local_q.push_back({u, result.distances[u], 0});
            metrics.queue_operations++;
            
            size_t head = 0;
            while (head < local_q.size()) {
                auto [curr, q_dist, depth] = local_q[head++];
                metrics.queue_operations++;
                
                // Skip if this is an obsolete state (already relaxed with smaller distance)
                if (q_dist > result.distances[curr]) continue;
                if (depth >= k_u) continue;
                
                size_t start_idx = row_ptr[curr];
                size_t end_idx = row_ptr[curr + 1];
                for (size_t i = start_idx; i < end_idx; ++i) {
                    NodeId target = col_idx[i];
                    Weight weight = edge_weight[i];
                    metrics.relaxation_count++;
                    if (result.distances[curr] + weight < result.distances[target]) {
                        Weight prev_val = result.distances[target];
                        result.distances[target] = result.distances[curr] + weight;
                        result.parents[target] = curr;
                        
                        // Subtree-Aware Cycle Detection (SAICD)
                        update_counts[target]++;
                        uint32_t cnt = update_counts[target];
                        if ((cnt > 8 && (cnt & (cnt - 1)) == 0) || (cnt >= 16 && cnt % 16 == 0)) {
                            metrics.cycle_checks++;
                            if (is_cycle_present_saicd(result.parents, target)) {
                                throw NegativeCycleException("Negative cycle detected by SAICD at node: " + std::to_string(target));
                            }
                        }
                        
                        // Push to local search queue if depth limit is not reached
                        if (depth + 1 < k_u) {
                            local_q.push_back({target, result.distances[target], depth + 1});
                            metrics.queue_operations++;
                        } else {
                            // Boundary node: push to global queue
                            Q.push(target, result.distances[target], prev_val, g.get_out_degree(target));
                            metrics.queue_operations++;
                        }
                    }
                }
            }
        }
    } catch (const NegativeCycleException&) {
        result.has_negative_cycle = true;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    metrics.solve_time = end - start;
    return result;
}

bool ABFGRHSolver::is_cycle_present_saicd(const std::vector<NodeId>& parents, NodeId updated_node) {
    NodeId slow = updated_node;
    NodeId fast = updated_node;
    
    while (fast != NIL) {
        if (slow == NIL) break;
        slow = parents[slow];
        
        NodeId f1 = parents[fast];
        if (f1 == NIL) break;
        fast = parents[f1];
        
        if (slow == fast && slow != NIL) {
            return true;
        }
    }
    return false;
}

size_t ABFGRHSolver::compute_k_u(NodeId u, double diameter, const Graph& g) {
    size_t deg = g.get_out_degree(u);
    double val = alpha_ * diameter / (deg + 1.0);
    size_t k = static_cast<size_t>(std::floor(val));
    if (k < 1) k = 1;
    if (k > k_max_) k = k_max_;
    return k;
}

} // namespace abfgrh
