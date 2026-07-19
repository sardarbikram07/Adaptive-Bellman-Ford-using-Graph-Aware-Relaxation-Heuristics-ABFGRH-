#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include <algorithm>
#include <atomic>
#include <new>
#include <cstdlib>

#include "abfgrh/graph.hpp"
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"

// ---------------------------------------------------------------------------
// Global Heap Memory Tracking Overrides
// ---------------------------------------------------------------------------
std::atomic<size_t> g_current_allocated{0};
std::atomic<size_t> g_peak_allocated{0};
bool g_track_allocations = false;

constexpr size_t HEADER_SIZE = 16;

void* operator new(size_t size) {
    char* p = (char*)std::malloc(size + HEADER_SIZE);
    if (!p) throw std::bad_alloc();
    
    *(size_t*)p = size;
    size_t is_tracked = g_track_allocations ? 1 : 0;
    *((size_t*)p + 1) = is_tracked;
    
    if (is_tracked) {
        size_t prev = g_current_allocated.fetch_add(size) + size;
        size_t peak = g_peak_allocated.load();
        while (prev > peak && !g_peak_allocated.compare_exchange_weak(peak, prev)) {
            // Loop until peak is updated
        }
    }
    return (void*)(p + HEADER_SIZE);
}

void operator delete(void* p) noexcept {
    if (!p) return;
    char* header_ptr = (char*)p - HEADER_SIZE;
    size_t size = *(size_t*)header_ptr;
    size_t is_tracked = *((size_t*)header_ptr + 1);
    
    if (is_tracked) {
        g_current_allocated.fetch_sub(size);
    }
    std::free(header_ptr);
}

void operator delete(void* p, size_t) noexcept {
    operator delete(p);
}

void* operator new[](size_t size) {
    return operator new(size);
}

void operator delete[](void* p) noexcept {
    operator delete(p);
}

void operator delete[](void* p, size_t) noexcept {
    operator delete(p);
}

// ---------------------------------------------------------------------------
// Structures & Parsing
// ---------------------------------------------------------------------------
struct GraphMetadata {
    int id;
    std::string category;
    std::string size;
    int nodes;
    int edges;
    bool allow_negative;
    bool has_cycle;
    std::string text_path;
    std::string csv_path;
};

struct StatsSummary {
    double mean;
    double median;
    double variance;
    double std_dev;
    double ci_lower;
    double ci_upper;
};

struct SolverStats {
    std::string name;
    StatsSummary runtime;
    size_t peak_mem_bytes;
    size_t iterations;
    size_t relaxations;
    double accuracy_percent;
    bool has_negative_cycle;
    bool inapplicable;
};

std::vector<GraphMetadata> parse_manifest(const std::string& manifest_path) {
    std::vector<GraphMetadata> list;
    std::ifstream file(manifest_path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open manifest file: " << manifest_path << std::endl;
        return list;
    }
    std::string line;
    if (!std::getline(file, line)) return list;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string field;
        GraphMetadata meta;
        
        std::getline(ss, field, ',');
        meta.id = std::stoi(field);
        std::getline(ss, meta.category, ',');
        std::getline(ss, meta.size, ',');
        std::getline(ss, field, ',');
        meta.nodes = std::stoi(field);
        std::getline(ss, field, ',');
        meta.edges = std::stoi(field);
        
        std::getline(ss, field, ',');
        meta.allow_negative = (field == "True" || field == "1" || field == "true");
        std::getline(ss, field, ',');
        meta.has_cycle = (field == "True" || field == "1" || field == "true");
        
        std::getline(ss, meta.text_path, ',');
        std::getline(ss, meta.csv_path, ',');
        
        std::replace(meta.text_path.begin(), meta.text_path.end(), '\\', '/');
        std::replace(meta.csv_path.begin(), meta.csv_path.end(), '\\', '/');
        
        list.push_back(meta);
    }
    return list;
}

// ---------------------------------------------------------------------------
// Statistical Calculations
// ---------------------------------------------------------------------------
StatsSummary compute_stats(std::vector<double>& values) {
    StatsSummary stats = {0, 0, 0, 0, 0, 0};
    size_t n = values.size();
    if (n == 0) return stats;
    
    // Mean
    double sum = 0.0;
    for (double val : values) {
        sum += val;
    }
    stats.mean = sum / n;
    
    // Median
    std::vector<double> sorted = values;
    std::sort(sorted.begin(), sorted.end());
    if (n % 2 == 0) {
        stats.median = (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
    } else {
        stats.median = sorted[n / 2];
    }
    
    // Variance (Sample)
    if (n > 1) {
        double sq_sum = 0.0;
        for (double val : values) {
            sq_sum += (val - stats.mean) * (val - stats.mean);
        }
        stats.variance = sq_sum / (n - 1);
        stats.std_dev = std::sqrt(stats.variance);
        
        // 95% Confidence Interval for n=30, t-value critical is 2.045
        double margin_of_error = 2.045 * (stats.std_dev / std::sqrt(static_cast<double>(n)));
        stats.ci_lower = stats.mean - margin_of_error;
        stats.ci_upper = stats.mean + margin_of_error;
    } else {
        stats.variance = 0.0;
        stats.std_dev = 0.0;
        stats.ci_lower = stats.mean;
        stats.ci_upper = stats.mean;
    }
    
    return stats;
}

// ---------------------------------------------------------------------------
// Trial Run Execution
// ---------------------------------------------------------------------------
template <typename SolverType>
SolverStats run_statistical_trials(const abfgrh::Graph& g, abfgrh::NodeId source, const abfgrh::SolverResult& ref_res, bool is_inapplicable, const std::string& solver_name, int num_trials) {
    SolverStats solver_stats;
    solver_stats.name = solver_name;
    solver_stats.inapplicable = is_inapplicable;
    
    if (is_inapplicable) return solver_stats;
    
    std::vector<double> runtimes;
    runtimes.reserve(num_trials);
    
    SolverType solver;
    abfgrh::SolverResult res;
    abfgrh::MetricsTracker metrics;
    
    // Run the trials
    for (int t = 0; t < num_trials; ++t) {
        g_current_allocated = 0;
        g_peak_allocated = 0;
        metrics.reset();
        
        auto start_wall = std::chrono::high_resolution_clock::now();
        g_track_allocations = true;
        res = solver.solve(g, source, metrics);
        g_track_allocations = false;
        auto end_wall = std::chrono::high_resolution_clock::now();
        
        double wall_us = std::chrono::duration_cast<std::chrono::nanoseconds>(end_wall - start_wall).count() / 1000.0;
        runtimes.push_back(wall_us);
    }
    
    solver_stats.runtime = compute_stats(runtimes);
    solver_stats.peak_mem_bytes = g_peak_allocated.load();
    solver_stats.iterations = metrics.iteration_count.load();
    solver_stats.relaxations = metrics.relaxation_count.load();
    solver_stats.has_negative_cycle = res.has_negative_cycle;
    
    // Accuracy
    if (ref_res.has_negative_cycle) {
        solver_stats.accuracy_percent = res.has_negative_cycle ? 100.0 : 0.0;
    } else if (res.has_negative_cycle) {
        solver_stats.accuracy_percent = 0.0;
    } else {
        size_t n = g.get_num_nodes();
        size_t match_count = 0;
        for (size_t i = 0; i < n; ++i) {
            double r_dist = ref_res.distances[i];
            double s_dist = res.distances[i];
            if (r_dist == abfgrh::INF && s_dist == abfgrh::INF) {
                match_count++;
            } else if (r_dist != abfgrh::INF && s_dist != abfgrh::INF) {
                if (std::abs(r_dist - s_dist) < 1e-6) {
                    match_count++;
                }
            }
        }
        solver_stats.accuracy_percent = ((double)match_count / n) * 100.0;
    }
    
    return solver_stats;
}

int main() {
    std::string manifest_path = "data/manifest.csv";
    std::cout << "Reading manifest: " << manifest_path << std::endl;
    auto meta_list = parse_manifest(manifest_path);
    if (meta_list.empty()) {
        std::cerr << "Error: No graphs found in manifest." << std::endl;
        return 1;
    }
    
    // Select representing dataset: first graph instance of size/category (run = 0)
    std::vector<GraphMetadata> experimental_set;
    for (const auto& meta : meta_list) {
        // manifest text path names match "graph_{category}_{size}_0.txt" for run = 0
        if (meta.text_path.find("_0.txt") != std::string::npos) {
            experimental_set.push_back(meta);
        }
    }
    
    std::cout << "Starting statistical runs on " << experimental_set.size() << " datasets...\n";
    std::cout << "Trials per dataset: 30\n";
    
    std::string out_csv_path = "statistical_results.csv";
    std::ofstream csv_file(out_csv_path);
    if (!csv_file.is_open()) {
        std::cerr << "Error: Could not open output CSV file: " << out_csv_path << std::endl;
        return 1;
    }
    
    // Write headers
    csv_file << "graph_id,category,size,nodes,edges,solver,"
             << "mean_us,median_us,variance,std_dev,ci_lower,ci_upper,"
             << "peak_mem_bytes,iterations,relaxations,accuracy_pct,detected_neg_cycle\n";
    
    int num_trials = 30;
    size_t processed = 0;
    
    for (const auto& meta : experimental_set) {
        g_track_allocations = false;
        if (!std::filesystem::exists(meta.text_path)) {
            std::cerr << "Warning: Graph file not found: " << meta.text_path << ". Skipping.\n";
            continue;
        }
        
        abfgrh::Graph g(meta.text_path);
        
        // Scan for negative weights
        bool has_neg_weights = false;
        for (double w : g.get_edge_weight()) {
            if (w < 0.0) {
                has_neg_weights = true;
                break;
            }
        }
        
        // Ground truth calculation
        abfgrh::SolverResult ref_res;
        abfgrh::MetricsTracker m_ref;
        if (has_neg_weights) {
            abfgrh::BellmanFordSolver bf;
            ref_res = bf.solve(g, 0, m_ref);
        } else {
            abfgrh::DijkstraSolver dijkstra;
            ref_res = dijkstra.solve(g, 0, m_ref);
        }
        
        // Run statistical trials
        auto s_dijkstra = run_statistical_trials<abfgrh::DijkstraSolver>(g, 0, ref_res, has_neg_weights, "Dijkstra", num_trials);
        auto s_bf = run_statistical_trials<abfgrh::BellmanFordSolver>(g, 0, ref_res, false, "Bellman-Ford", num_trials);
        auto s_spfa = run_statistical_trials<abfgrh::SPFASolver>(g, 0, ref_res, false, "SPFA", num_trials);
        auto s_abf = run_statistical_trials<abfgrh::ABFGRHSolver>(g, 0, ref_res, false, "Adaptive Bellman-Ford", num_trials);
        
        auto write_stats_row = [&](const SolverStats& s) {
            if (s.inapplicable) {
                csv_file << meta.id << "," << meta.category << "," << meta.size << ","
                         << meta.nodes << "," << meta.edges << "," << s.name << ","
                         << "N/A,N/A,N/A,N/A,N/A,N/A,N/A,N/A,N/A,N/A,N/A\n";
            } else {
                csv_file << meta.id << "," << meta.category << "," << meta.size << ","
                         << meta.nodes << "," << meta.edges << "," << s.name << ","
                         << std::fixed << std::setprecision(4)
                         << s.runtime.mean << "," << s.runtime.median << ","
                         << s.runtime.variance << "," << s.runtime.std_dev << ","
                         << s.runtime.ci_lower << "," << s.runtime.ci_upper << ","
                         << s.peak_mem_bytes << "," << s.iterations << ","
                         << s.relaxations << "," << s.accuracy_percent << ","
                         << (s.has_negative_cycle ? "true" : "false") << "\n";
            }
        };
        
        write_stats_row(s_dijkstra);
        write_stats_row(s_bf);
        write_stats_row(s_spfa);
        write_stats_row(s_abf);
        
        processed++;
        std::cout << "Processed " << processed << " / " << experimental_set.size() << " datasets...\n";
    }
    
    std::cout << "\n===================================================\n";
    std::cout << "Statistical Experiments Complete!\n";
    std::cout << "Results saved to: " << out_csv_path << "\n";
    std::cout << "===================================================\n";
    
    return 0;
}
