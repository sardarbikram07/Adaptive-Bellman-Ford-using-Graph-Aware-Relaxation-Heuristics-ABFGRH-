#include "abfgrh/scheduler.hpp"
#include <cmath>
#include <algorithm>
#include <iostream>

#include "abfgrh/graph.hpp"

namespace abfgrh {

AdaptiveQueue::AdaptiveQueue(size_t num_nodes, const Graph& g) {
    active_bitset_.assign(num_nodes, false);
    distances_.assign(num_nodes, INF);
    rps_.assign(num_nodes, 0.0);
    
    // Precompute out-degree square roots to avoid std::sqrt during push
    rps_divisors_.resize(num_nodes, 1.0);
    for (size_t i = 0; i < num_nodes; ++i) {
        rps_divisors_[i] = std::sqrt(static_cast<double>(g.get_out_degree(static_cast<NodeId>(i)))) + 1.0;
    }
}

void AdaptiveQueue::push(NodeId u, Weight dist, Weight prev_dist, size_t out_degree) {
    // Calculate Relaxation Potential Score (RPS) using cached divisor
    double diff = (prev_dist == INF) ? 100.0 : (prev_dist - dist);
    double rps_u = diff / rps_divisors_[u];
    rps_[u] = rps_u;

    if (active_bitset_[u]) {
        // Node is already active, update running sum and distance value
        q_sum_ -= distances_[u];
        distances_[u] = dist;
        q_sum_ += dist;
        pq_.push({dist, u});
    } else {
        // New active node
        active_bitset_[u] = true;
        distances_[u] = dist;
        q_sum_ += dist;
        q_count_++;
        pq_.push({dist, u});
        
        // Push into double-ended queue using SLF + RPS priority
        if (deque_.empty()) {
            deque_.push_back(u);
        } else {
            NodeId front_val = deque_.front();
            if (dist < distances_[front_val] || rps_u > rps_[front_val]) {
                deque_.push_front(u);
            } else {
                deque_.push_back(u);
            }
        }
    }
}

NodeId AdaptiveQueue::pop(QueuePolicy policy) {
    if (is_empty()) return NIL;
    
    NodeId u = NIL;
    
    if (policy == QueuePolicy::PRIORITY_HEAP) {
        // O(log N) pop from priority queue instead of linear scan and deque erase
        while (!pq_.empty()) {
            auto [dist, val] = pq_.top();
            pq_.pop();
            if (active_bitset_[val] && dist <= distances_[val]) {
                u = val;
                break;
            }
        }
    } else if (policy == QueuePolicy::SEQUENTIAL_FIFO) {
        while (!deque_.empty()) {
            NodeId val = deque_.front();
            deque_.pop_front();
            if (active_bitset_[val]) {
                u = val;
                break;
            }
        }
    } else { // RPS_PRIORITIZED_DEQUE (with LLL)
        size_t attempts = 0;
        size_t max_attempts = deque_.size();
        while (attempts < max_attempts && !deque_.empty()) {
            NodeId front_val = deque_.front();
            if (!active_bitset_[front_val]) {
                deque_.pop_front();
                continue;
            }
            
            double mean = get_mean();
            if (deque_.size() > 1 && distances_[front_val] > mean) {
                // Large Label Last (LLL): move to back
                deque_.pop_front();
                deque_.push_back(front_val);
                attempts++;
            } else {
                u = front_val;
                deque_.pop_front();
                break;
            }
        }
        
        // Fallback if LLL looped completely or deque has inactive nodes
        if (u == NIL) {
            while (!deque_.empty()) {
                NodeId val = deque_.front();
                deque_.pop_front();
                if (active_bitset_[val]) {
                    u = val;
                    break;
                }
            }
        }
    }
    
    if (u != NIL) {
        active_bitset_[u] = false;
        q_sum_ -= distances_[u];
        q_count_--;
    }
    return u;
}

QueuePolicy select_policy(size_t q_count, double density, size_t total_nodes) {
    if (q_count < 64) {
        return QueuePolicy::PRIORITY_HEAP;
    }
    if (static_cast<double>(q_count) / total_nodes > 0.15 && density > 8.0) {
        return QueuePolicy::SEQUENTIAL_FIFO;
    }
    return QueuePolicy::RPS_PRIORITIZED_DEQUE;
}

} // namespace abfgrh
