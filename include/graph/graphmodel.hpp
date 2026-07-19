#pragma once

#include <vector>
#include <string>
#include <utility>

namespace abfgrh {

struct VisualEdge {
    int u;
    int v;
    double weight;
};

struct VisualNode {
    int id;
    double x; // Normalized coordinate [0.0, 1.0]
    double y; // Normalized coordinate [0.0, 1.0]
};

class GraphModel {
public:
    GraphModel();

    void clear();

    int vertex_count() const { return static_cast<int>(m_vertices.size()); }
    int edge_count() const { return static_cast<int>(m_edges.size()); }
    const std::vector<VisualNode>& vertices() const { return m_vertices; }
    const std::vector<VisualEdge>& edges() const { return m_edges; }

    bool load_from_txt(const std::string& filepath);
    bool load_from_csv(const std::string& filepath);
    bool load_from_json(const std::string& filepath);

    bool save_to_txt(const std::string& filepath) const;
    bool save_to_csv(const std::string& filepath) const;
    bool save_to_json(const std::string& filepath) const;

    // Generators
    void generate_sparse(int vertices, double neg_pct, unsigned int seed);
    void generate_dense(int vertices, double neg_pct, unsigned int seed);
    void generate_grid(int rows, int cols, double neg_pct, unsigned int seed);
    void generate_scale_free(int vertices, double neg_pct, unsigned int seed);
    void generate_road(int vertices, double neg_pct, unsigned int seed);
    void generate_random(int vertices, int edges, double neg_pct, bool allow_cycles, unsigned int seed);

private:
    void generate_node_coords_layout();

    std::vector<VisualNode> m_vertices;
    std::vector<VisualEdge> m_edges;
};

} // namespace abfgrh
