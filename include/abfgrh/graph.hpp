#pragma once
#include "common.hpp"
#include <string>
#include <vector>

namespace abfgrh {

class Graph {
public:
    Graph() = default;
    explicit Graph(const std::string& filepath); // Parses SNAP/DIMACS formats
    Graph(size_t num_nodes, const std::vector<std::pair<NodeId, Edge>>& temp_edges);

    size_t get_num_nodes() const noexcept { return num_nodes_; }
    size_t get_num_edges() const noexcept { return num_edges_; }
    size_t get_out_degree(NodeId u) const;
    
    // Returns edge listings for u (target, weight)
    std::vector<Edge> get_outgoing_edges(NodeId u) const;
    
    double estimate_diameter() const;
    
    const std::vector<size_t>& get_row_ptr() const noexcept { return row_ptr_; }
    const std::vector<NodeId>& get_col_idx() const noexcept { return col_idx_; }
    const std::vector<Weight>& get_edge_weight() const noexcept { return edge_weight_; }

private:
    std::vector<size_t> row_ptr_;
    std::vector<NodeId> col_idx_;
    std::vector<Weight> edge_weight_;
    size_t num_nodes_{0};
    size_t num_edges_{0};
};

} // namespace abfgrh
