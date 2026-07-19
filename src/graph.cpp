#include "abfgrh/graph.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

namespace abfgrh {

Graph::Graph(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filepath);
    }
    
    std::string line;
    std::vector<std::pair<NodeId, Edge>> temp_edges;
    NodeId max_node = 0;
    
    while (std::getline(file, line)) {
        // Skip empty lines or comments
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::stringstream ss(line);
        NodeId u, v;
        Weight w;
        if (ss >> u >> v >> w) {
            temp_edges.push_back({u, {v, w}});
            max_node = std::max({max_node, u, v});
        }
    }
    
    num_nodes_ = (max_node == 0 && temp_edges.empty()) ? 0 : max_node + 1;
    num_edges_ = temp_edges.size();
    
    // Sort edges by source node to build CSR
    std::sort(temp_edges.begin(), temp_edges.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    
    row_ptr_.assign(num_nodes_ + 1, 0);
    col_idx_.resize(num_edges_);
    edge_weight_.resize(num_edges_);
    
    size_t edge_idx = 0;
    for (NodeId u = 0; u < num_nodes_; ++u) {
        row_ptr_[u] = edge_idx;
        while (edge_idx < num_edges_ && temp_edges[edge_idx].first == u) {
            col_idx_[edge_idx] = temp_edges[edge_idx].second.target;
            edge_weight_[edge_idx] = temp_edges[edge_idx].second.weight;
            edge_idx++;
        }
    }
    row_ptr_[num_nodes_] = num_edges_;
}

Graph::Graph(size_t num_nodes, const std::vector<std::pair<NodeId, Edge>>& edges) {
    num_nodes_ = num_nodes;
    num_edges_ = edges.size();
    
    std::vector<std::pair<NodeId, Edge>> temp_edges = edges;
    
    // Sort edges by source node to build CSR
    std::sort(temp_edges.begin(), temp_edges.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    
    row_ptr_.assign(num_nodes_ + 1, 0);
    col_idx_.resize(num_edges_);
    edge_weight_.resize(num_edges_);
    
    size_t edge_idx = 0;
    for (NodeId u = 0; u < num_nodes_; ++u) {
        row_ptr_[u] = edge_idx;
        while (edge_idx < num_edges_ && temp_edges[edge_idx].first == u) {
            col_idx_[edge_idx] = temp_edges[edge_idx].second.target;
            edge_weight_[edge_idx] = temp_edges[edge_idx].second.weight;
            edge_idx++;
        }
    }
    row_ptr_[num_nodes_] = num_edges_;
}

size_t Graph::get_out_degree(NodeId u) const {
    if (u >= num_nodes_) return 0;
    return row_ptr_[u + 1] - row_ptr_[u];
}

std::vector<Edge> Graph::get_outgoing_edges(NodeId u) const {
    std::vector<Edge> edges;
    if (u >= num_nodes_) return edges;
    for (size_t i = row_ptr_[u]; i < row_ptr_[u + 1]; ++i) {
        edges.push_back({col_idx_[i], edge_weight_[i]});
    }
    return edges;
}

double Graph::estimate_diameter() const {
    return 10.0;
}

} // namespace abfgrh
