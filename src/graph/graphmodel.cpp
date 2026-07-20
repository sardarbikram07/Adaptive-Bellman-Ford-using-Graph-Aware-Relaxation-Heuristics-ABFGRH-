#include "graph/graphmodel.hpp"
#include <random>
#include <cmath>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QTextStream>

namespace abfgrh {

GraphModel::GraphModel() {
    clear();
}

void GraphModel::clear() {
    m_vertices.clear();
    m_edges.clear();
}

void GraphModel::generate_node_coords_layout() {
    int n = static_cast<int>(m_vertices.size());
    if (n == 0) return;

    // Use a Force-Directed layout style or a Circle layout for preview drawing
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> dist(0.1, 0.9);

    if (n <= 30) {
        // Circle layout for small graphs
        for (int i = 0; i < n; ++i) {
            double angle = 2.0 * M_PI * i / n;
            m_vertices[i].x = 0.5 + 0.35 * std::cos(angle);
            m_vertices[i].y = 0.5 + 0.35 * std::sin(angle);
        }
    } else {
        // Grid/Random layout for larger graphs
        for (int i = 0; i < n; ++i) {
            m_vertices[i].x = dist(rng);
            m_vertices[i].y = dist(rng);
        }
    }
}

bool GraphModel::load_from_txt(const std::string& filepath) {
    clear();
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    std::string line;
    int max_vertex = -1;
    std::vector<VisualEdge> edges;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::stringstream ss(line);
        int u, v;
        double w;
        if (ss >> u >> v >> w) {
            edges.push_back({u, v, w});
            max_vertex = std::max({max_vertex, u, v});
        }
    }

    if (max_vertex == -1) return false;

    for (int i = 0; i <= max_vertex; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }
    m_edges = edges;
    generate_node_coords_layout();
    return true;
}

bool GraphModel::load_from_csv(const std::string& filepath) {
    clear();
    std::ifstream file(filepath);
    if (!file.is_open()) return false;

    std::string line;
    int max_vertex = -1;
    std::vector<VisualEdge> edges;

    // Skip header if it exists
    if (std::getline(file, line)) {
        // Check if header
        if (line.find("source") == std::string::npos && line.find("src") == std::string::npos) {
            // Not a header, process it
            std::stringstream ss(line);
            std::string su, sv, sw;
            if (std::getline(ss, su, ',') && std::getline(ss, sv, ',') && std::getline(ss, sw, ',')) {
                int u = std::stoi(su);
                int v = std::stoi(sv);
                double w = std::stod(sw);
                edges.push_back({u, v, w});
                max_vertex = std::max({max_vertex, u, v});
            }
        }
    }

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string su, sv, sw;
        if (std::getline(ss, su, ',') && std::getline(ss, sv, ',') && std::getline(ss, sw, ',')) {
            int u = std::stoi(su);
            int v = std::stoi(sv);
            double w = std::stod(sw);
            edges.push_back({u, v, w});
            max_vertex = std::max({max_vertex, u, v});
        }
    }

    if (max_vertex == -1) return false;

    for (int i = 0; i <= max_vertex; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }
    m_edges = edges;
    generate_node_coords_layout();
    return true;
}

bool GraphModel::load_from_json(const std::string& filepath) {
    clear();
    QFile file(QString::fromStdString(filepath));
    if (!file.open(QIODevice::ReadOnly)) return false;

    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) return false;

    QJsonObject obj = doc.object();
    if (!obj.contains("nodes") || !obj.contains("edges")) return false;

    QJsonArray nodesArr = obj["nodes"].toArray();
    QJsonArray edgesArr = obj["edges"].toArray();

    for (int i = 0; i < nodesArr.size(); ++i) {
        QJsonObject nodeObj = nodesArr[i].toObject();
        int id = nodeObj["id"].toInt();
        double x = nodeObj.contains("x") ? nodeObj["x"].toDouble() : 0.0;
        double y = nodeObj.contains("y") ? nodeObj["y"].toDouble() : 0.0;
        m_vertices.push_back({id, x, y});
    }

    for (int i = 0; i < edgesArr.size(); ++i) {
        QJsonObject edgeObj = edgesArr[i].toObject();
        int u = edgeObj["source"].toInt();
        int v = edgeObj["target"].toInt();
        double w = edgeObj["weight"].toDouble();
        m_edges.push_back({u, v, w});
    }

    if (m_vertices.empty() && !m_edges.empty()) {
        // Try reconstruct from edges
        int max_vertex = -1;
        for (const auto& e : m_edges) {
            max_vertex = std::max({max_vertex, e.u, e.v});
        }
        for (int i = 0; i <= max_vertex; ++i) {
            m_vertices.push_back({i, 0.0, 0.0});
        }
        generate_node_coords_layout();
    } else if (m_vertices.size() > 0 && m_vertices[0].x == 0.0 && m_vertices[0].y == 0.0) {
        generate_node_coords_layout();
    }

    return true;
}

bool GraphModel::save_to_txt(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;
    file << "# Source Target Weight\n";
    for (const auto& e : m_edges) {
        file << e.u << " " << e.v << " " << e.weight << "\n";
    }
    return true;
}

bool GraphModel::save_to_csv(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;
    file << "source,target,weight\n";
    for (const auto& e : m_edges) {
        file << e.u << "," << e.v << "," << e.weight << "\n";
    }
    return true;
}

bool GraphModel::save_to_json(const std::string& filepath) const {
    QJsonObject root;
    QJsonArray nodesArr;
    for (const auto& n : m_vertices) {
        QJsonObject nodeObj;
        nodeObj["id"] = n.id;
        nodeObj["x"] = n.x;
        nodeObj["y"] = n.y;
        nodesArr.append(nodeObj);
    }

    QJsonArray edgesArr;
    for (const auto& e : m_edges) {
        QJsonObject edgeObj;
        edgeObj["source"] = e.u;
        edgeObj["target"] = e.v;
        edgeObj["weight"] = e.weight;
        edgesArr.append(edgeObj);
    }

    root["nodes"] = nodesArr;
    root["edges"] = edgesArr;

    QJsonDocument doc(root);
    QFile file(QString::fromStdString(filepath));
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(doc.toJson());
    return true;
}

// Helper for generating weights
static double make_weight(std::mt19937& rng, double neg_pct) {
    std::uniform_real_distribution<double> coin(0.0, 100.0);
    std::uniform_real_distribution<double> dist_pos(1.0, 50.0);
    std::uniform_real_distribution<double> dist_neg(-20.0, -1.0);
    if (coin(rng) < neg_pct) {
        return std::round(dist_neg(rng) * 10.0) / 10.0;
    } else {
        return std::round(dist_pos(rng) * 10.0) / 10.0;
    }
}

void GraphModel::generate_sparse(int vertices, double neg_pct, unsigned int seed) {
    clear();
    if (vertices <= 0) return;
    for (int i = 0; i < vertices; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }

    std::mt19937 rng(seed);
    // Tree first to ensure connectivity
    for (int i = 1; i < vertices; ++i) {
        std::uniform_int_distribution<int> parent_dist(0, i - 1);
        int parent = parent_dist(rng);
        m_edges.push_back({parent, i, make_weight(rng, neg_pct)});
    }

    // Add some random edges (sparse: total edges ~ 1.5 * V)
    int extra = vertices / 2;
    std::uniform_int_distribution<int> node_dist(0, vertices - 1);
    for (int i = 0; i < extra; ++i) {
        int u = node_dist(rng);
        int v = node_dist(rng);
        if (u != v) {
            m_edges.push_back({u, v, make_weight(rng, neg_pct)});
        }
    }
    generate_node_coords_layout();
}

void GraphModel::generate_dense(int vertices, double neg_pct, unsigned int seed) {
    clear();
    if (vertices <= 0) return;
    for (int i = 0; i < vertices; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }

    std::mt19937 rng(seed);
    // For dense, we add a lot of edges. E = V * (V-1) * density (e.g. 30%)
    double density = 0.3;
    for (int i = 0; i < vertices; ++i) {
        for (int j = 0; j < vertices; ++j) {
            if (i == j) continue;
            std::uniform_real_distribution<double> coin(0.0, 1.0);
            if (coin(rng) < density) {
                m_edges.push_back({i, j, make_weight(rng, neg_pct)});
            }
        }
    }
    generate_node_coords_layout();
}

void GraphModel::generate_grid(int rows, int cols, double neg_pct, unsigned int seed) {
    clear();
    int vertices = rows * cols;
    if (vertices <= 0) return;

    for (int i = 0; i < vertices; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }

    std::mt19937 rng(seed);

    // Lay out nodes in a grid in coords
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int id = r * cols + c;
            m_vertices[id].x = 0.1 + 0.8 * ((double)c / std::max(1, cols - 1));
            m_vertices[id].y = 0.1 + 0.8 * ((double)r / std::max(1, rows - 1));
        }
    }

    // Connect neighbors (bi-directionally)
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int u = r * cols + c;
            // Horizontal neighbor
            if (c + 1 < cols) {
                int v = r * cols + (c + 1);
                m_edges.push_back({u, v, make_weight(rng, neg_pct)});
                m_edges.push_back({v, u, make_weight(rng, neg_pct)});
            }
            // Vertical neighbor
            if (r + 1 < rows) {
                int v = (r + 1) * cols + c;
                m_edges.push_back({u, v, make_weight(rng, neg_pct)});
                m_edges.push_back({v, u, make_weight(rng, neg_pct)});
            }
        }
    }
}

void GraphModel::generate_scale_free(int vertices, double neg_pct, unsigned int seed) {
    clear();
    if (vertices <= 0) return;
    for (int i = 0; i < vertices; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }

    std::mt19937 rng(seed);
    // Barabasi-Albert model
    int m0 = 3;
    if (vertices <= m0) {
        generate_dense(vertices, neg_pct, seed);
        return;
    }

    // Initial clique
    for (int i = 0; i < m0; ++i) {
        for (int j = i + 1; j < m0; ++j) {
            m_edges.push_back({i, j, make_weight(rng, neg_pct)});
            m_edges.push_back({j, i, make_weight(rng, neg_pct)});
        }
    }

    // Add nodes one by one with preferential attachment
    std::vector<int> degrees(vertices, 0);
    for (const auto& e : m_edges) {
        degrees[e.u]++;
        degrees[e.v]++;
    }

    for (int i = m0; i < vertices; ++i) {
        // Select attachment targets based on degree
        int attachments = 0;
        int max_attempts = 100;
        while (attachments < m0 && max_attempts-- > 0) {
            int total_deg = 0;
            for (int k = 0; k < i; ++k) total_deg += degrees[k];
            if (total_deg == 0) {
                // Connect to a random node
                std::uniform_int_distribution<int> rand_node(0, i - 1);
                int target = rand_node(rng);
                m_edges.push_back({i, target, make_weight(rng, neg_pct)});
                degrees[i]++;
                degrees[target]++;
                attachments++;
                continue;
            }

            std::uniform_int_distribution<int> deg_dist(0, total_deg - 1);
            int roll = deg_dist(rng);
            int running_sum = 0;
            int target = 0;
            for (int k = 0; k < i; ++k) {
                running_sum += degrees[k];
                if (roll < running_sum) {
                    target = k;
                    break;
                }
            }

            // Check if already connected
            auto it = std::find_if(m_edges.begin(), m_edges.end(), [&](const VisualEdge& e) {
                return (e.u == i && e.v == target) || (e.u == target && e.v == i);
            });
            if (it == m_edges.end()) {
                m_edges.push_back({i, target, make_weight(rng, neg_pct)});
                degrees[i]++;
                degrees[target]++;
                attachments++;
            }
        }
    }

    generate_node_coords_layout();
}

void GraphModel::generate_road(int vertices, double neg_pct, unsigned int seed) {
    clear();
    if (vertices <= 0) return;
    for (int i = 0; i < vertices; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }

    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> coord_dist(0.05, 0.95);

    // Place vertices randomly in space
    for (int i = 0; i < vertices; ++i) {
        m_vertices[i].x = coord_dist(rng);
        m_vertices[i].y = coord_dist(rng);
    }

    // Connect nodes based on spatial proximity (geometric graph)
    double radius = 1.8 / std::sqrt(vertices); // threshold radius
    for (int i = 0; i < vertices; ++i) {
        std::vector<std::pair<double, int>> neighbors;
        for (int j = i + 1; j < vertices; ++j) {
            double dx = m_vertices[i].x - m_vertices[j].x;
            double dy = m_vertices[i].y - m_vertices[j].y;
            double dist = std::sqrt(dx*dx + dy*dy);
            if (dist < radius) {
                neighbors.push_back({dist, j});
            }
        }
        // Limit degree to mimic roads
        std::sort(neighbors.begin(), neighbors.end());
        int count = std::min(4, (int)neighbors.size());
        for (int k = 0; k < count; ++k) {
            int neighbor = neighbors[k].second;
            double dx = m_vertices[i].x - m_vertices[neighbor].x;
            double dy = m_vertices[i].y - m_vertices[neighbor].y;
            double w = std::sqrt(dx*dx + dy*dy) * 100.0; // scale weight by distance
            // Apply neg_pct
            std::uniform_real_distribution<double> coin(0.0, 100.0);
            if (coin(rng) < neg_pct) {
                w = -w * 0.3; // moderate negative road weight
            }
            m_edges.push_back({i, neighbor, std::round(w * 10.0) / 10.0});
            // Bi-directional with slightly different weight to make it asymmetric
            m_edges.push_back({neighbor, i, std::round((w + make_weight(rng, 0) * 0.1) * 10.0) / 10.0});
        }
    }
}

void GraphModel::generate_random(int vertices, int edges, double neg_pct, bool allow_cycles, unsigned int seed) {
    clear();
    if (vertices <= 0) return;
    for (int i = 0; i < vertices; ++i) {
        m_vertices.push_back({i, 0.0, 0.0});
    }

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> node_dist(0, vertices - 1);

    int edges_added = 0;
    int max_attempts = edges * 5;
    while (edges_added < edges && max_attempts-- > 0) {
        int u = node_dist(rng);
        int v = node_dist(rng);
        if (u == v) continue;

        // For acyclic, only connect u -> v if u < v (prevent cycles)
        if (!allow_cycles && u > v) {
            std::swap(u, v);
        }

        // Check if edge already exists
        auto it = std::find_if(m_edges.begin(), m_edges.end(), [&](const VisualEdge& e) {
            return e.u == u && e.v == v;
        });

        if (it == m_edges.end()) {
            m_edges.push_back({u, v, make_weight(rng, neg_pct)});
            edges_added++;
        }
    }
    generate_node_coords_layout();
}

} // namespace abfgrh
