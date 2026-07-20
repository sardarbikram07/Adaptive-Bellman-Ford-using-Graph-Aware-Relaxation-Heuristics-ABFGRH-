#pragma once
#include "common.hpp"
#include <queue>
#include <deque>
#include <vector>

namespace abfgrh {

class Graph; // Forward declaration

enum class QueuePolicy {
    PRIORITY_HEAP,
    SEQUENTIAL_FIFO,
    RPS_PRIORITIZED_DEQUE
};

class AdaptiveQueue {
public:
    /**
     * @brief Constructor for the Adaptive Queue.
     * @param num_nodes The total number of nodes in the graph.
     * @param g Reference to the active graph for precomputing properties.
     */
    AdaptiveQueue(size_t num_nodes, const Graph& g);

    /**
     * @brief Pushes a node into the adaptive queue.
     * @param u The node identifier.
     * @param dist The current distance estimate.
     * @param prev_dist The previous distance estimate.
     * @param out_degree The out-degree of the node u.
     */
    void push(NodeId u, Weight dist, Weight prev_dist, size_t out_degree);

    /**
     * @brief Pops a node according to the specified queue policy.
     * @param policy The scheduling policy decided by GAAS.
     * @return The popped NodeId, or NIL if empty.
     */
    NodeId pop(QueuePolicy policy);
    
    /**
     * @brief Checks if the queue is empty.
     */
    bool is_empty() const noexcept { return q_count_ == 0; }

    /**
     * @brief Returns the number of elements in the queue.
     */
    size_t size() const noexcept { return q_count_; }

    /**
     * @brief Returns the running average distance of active vertices.
     */
    double get_mean() const noexcept { return q_count_ > 0 ? q_sum_ / q_count_ : 0.0; }

private:
    std::deque<NodeId> deque_;
    std::priority_queue<std::pair<Weight, NodeId>, std::vector<std::pair<Weight, NodeId>>, std::greater<std::pair<Weight, NodeId>>> pq_;
                        
    std::vector<bool> active_bitset_;
    std::vector<Weight> distances_;
    std::vector<double> rps_;
    std::vector<double> rps_divisors_;
    double q_sum_{0.0};
    size_t q_count_{0};
};

/**
 * @brief Selects the optimal queue policy based on runtime stats (GAAS).
 */
QueuePolicy select_policy(size_t q_count, double density, size_t total_nodes);

} // namespace abfgrh
