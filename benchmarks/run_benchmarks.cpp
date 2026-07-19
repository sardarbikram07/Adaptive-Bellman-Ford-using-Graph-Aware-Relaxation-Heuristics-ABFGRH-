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

#if defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#else
#include <time.h>
#endif

// ---------------------------------------------------------------------------
// Global Heap Memory Tracking Overrides
// ---------------------------------------------------------------------------
std::atomic<size_t> g_current_allocated{0};
std::atomic<size_t> g_peak_allocated{0};
bool g_track_allocations = false;

// 16-byte header ensures returned memory matches 16-byte alignment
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
// Thread CPU Time Utility
// ---------------------------------------------------------------------------
double get_cpu_time_us() {
#if defined(_WIN32)
    FILETIME creation_time, exit_time, kernel_time, user_time;
    if (GetThreadTimes(GetCurrentThread(), &creation_time, &exit_time, &kernel_time, &user_time)) {
        ULARGE_INTEGER kernel, user;
        kernel.LowPart = kernel_time.dwLowDateTime;
        kernel.HighPart = kernel_time.dwHighDateTime;
        user.LowPart = user_time.dwLowDateTime;
        user.HighPart = user_time.dwHighDateTime;
        return (double)(kernel.QuadPart + user.QuadPart) / 10.0; // Convert 100-ns intervals to us
    }
    return 0.0;
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0) {
        return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
    }
    return 0.0;
#endif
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

struct RunStats {
    double wall_time_us = 0.0;
    double cpu_time_us = 0.0;
    size_t peak_mem_bytes = 0;
    size_t iterations = 0;
    size_t relaxations = 0;
    double accuracy_percent = 0.0;
    bool has_negative_cycle = false;
    bool inapplicable = false;
};

std::vector<GraphMetadata> parse_manifest(const std::string& manifest_path) {
    std::vector<GraphMetadata> list;
    std::ifstream file(manifest_path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open manifest file: " << manifest_path << std::endl;
        return list;
    }
    std::string line;
    // Skip header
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
        
        // Clean up Windows backslashes if present
        std::replace(meta.text_path.begin(), meta.text_path.end(), '\\', '/');
        std::replace(meta.csv_path.begin(), meta.csv_path.end(), '\\', '/');
        
        list.push_back(meta);
    }
    return list;
}

// ---------------------------------------------------------------------------
// Benchmarking Logic
// ---------------------------------------------------------------------------
template <typename SolverType>
RunStats run_solver_bench(const abfgrh::Graph& g, abfgrh::NodeId source, const abfgrh::SolverResult& ref_res, bool is_inapplicable) {
    RunStats stats;
    if (is_inapplicable) {
        stats.inapplicable = true;
        return stats;
    }
    
    SolverType solver;
    abfgrh::MetricsTracker metrics;
    
    // Reset heap memory tracking
    g_current_allocated = 0;
    g_peak_allocated = 0;
    
    double start_cpu = get_cpu_time_us();
    auto start_wall = std::chrono::high_resolution_clock::now();
    
    g_track_allocations = true;
    abfgrh::SolverResult res = solver.solve(g, source, metrics);
    g_track_allocations = false;
    
    auto end_wall = std::chrono::high_resolution_clock::now();
    double end_cpu = get_cpu_time_us();
    
    stats.wall_time_us = std::chrono::duration_cast<std::chrono::nanoseconds>(end_wall - start_wall).count() / 1000.0;
    stats.cpu_time_us = end_cpu - start_cpu;
    
    // Clamp CPU time to logical limits
    if (stats.cpu_time_us < 0) stats.cpu_time_us = 0;
    if (stats.cpu_time_us > stats.wall_time_us) stats.cpu_time_us = stats.wall_time_us;
    
    stats.peak_mem_bytes = g_peak_allocated.load();
    stats.iterations = metrics.iteration_count.load();
    stats.relaxations = metrics.relaxation_count.load();
    stats.has_negative_cycle = res.has_negative_cycle;
    
    // Evaluate accuracy against reference solver
    if (ref_res.has_negative_cycle) {
        stats.accuracy_percent = res.has_negative_cycle ? 100.0 : 0.0;
    } else if (res.has_negative_cycle) {
        stats.accuracy_percent = 0.0;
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
        stats.accuracy_percent = ((double)match_count / n) * 100.0;
    }
    
    return stats;
}

void print_help() {
    std::cout << "Usage: abfgrh_benchmark_runner [options]\n"
              << "Options:\n"
              << "  --limit <N>       Limit benchmarking to the first N graphs\n"
              << "  --category <cat>  Filter by category (sparse, dense, scale_free, grid, road, neg_edge, neg_cycle)\n"
              << "  --size <sz>       Filter by size (small, medium, large)\n"
              << "  --help            Print this help message\n";
}

int main(int argc, char* argv[]) {
    int limit = -1;
    std::string category_filter = "";
    std::string size_filter = "";
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--limit" && i + 1 < argc) {
            limit = std::stoi(argv[++i]);
        } else if (arg == "--category" && i + 1 < argc) {
            category_filter = argv[++i];
        } else if (arg == "--size" && i + 1 < argc) {
            size_filter = argv[++i];
        } else if (arg == "--help") {
            print_help();
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            print_help();
            return 1;
        }
    }
    
    std::string manifest_path = "data/manifest.csv";
    std::cout << "Reading manifest: " << manifest_path << std::endl;
    auto meta_list = parse_manifest(manifest_path);
    if (meta_list.empty()) {
        std::cerr << "Error: No graphs found to benchmark." << std::endl;
        return 1;
    }
    
    std::vector<GraphMetadata> filtered_list;
    for (const auto& meta : meta_list) {
        if (!category_filter.empty() && meta.category != category_filter) continue;
        if (!size_filter.empty() && meta.size != size_filter) continue;
        filtered_list.push_back(meta);
    }
    
    if (limit > 0 && limit < (int)filtered_list.size()) {
        filtered_list.resize(limit);
    }
    
    std::cout << "Benchmarking " << filtered_list.size() << " graphs...\n";
    
    std::string out_csv_path = "benchmark_results.csv";
    std::ofstream csv_file(out_csv_path);
    if (!csv_file.is_open()) {
        std::cerr << "Error: Could not open output CSV file: " << out_csv_path << std::endl;
        return 1;
    }
    
    // Write CSV headers
    csv_file << "graph_id,category,size,nodes,edges,solver,"
             << "runtime_us,cpu_time_us,peak_mem_bytes,iterations,relaxations,accuracy_pct,detected_neg_cycle\n";
    
    size_t processed = 0;
    auto start_bench_time = std::chrono::high_resolution_clock::now();
    
    for (const auto& meta : filtered_list) {
        // Suppress allocation tracking while loading graph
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
        
        // Solve with reference solver to get ground truth
        abfgrh::SolverResult ref_res;
        abfgrh::MetricsTracker m_ref;
        if (has_neg_weights) {
            // Bellman-Ford as reference for graphs with negative weights
            abfgrh::BellmanFordSolver bf;
            ref_res = bf.solve(g, 0, m_ref);
        } else {
            // Dijkstra as reference for positive weight graphs
            abfgrh::DijkstraSolver dijkstra;
            ref_res = dijkstra.solve(g, 0, m_ref);
        }
        
        // Run benchmarks for each solver
        auto stats_dijkstra = run_solver_bench<abfgrh::DijkstraSolver>(g, 0, ref_res, has_neg_weights);
        auto stats_bf = run_solver_bench<abfgrh::BellmanFordSolver>(g, 0, ref_res, false);
        auto stats_spfa = run_solver_bench<abfgrh::SPFASolver>(g, 0, ref_res, false);
        auto stats_abf = run_solver_bench<abfgrh::ABFGRHSolver>(g, 0, ref_res, false);
        
        // Helper to output to CSV
        auto write_csv_row = [&](const std::string& solver_name, const RunStats& stats) {
            if (stats.inapplicable) {
                csv_file << meta.id << "," << meta.category << "," << meta.size << ","
                         << meta.nodes << "," << meta.edges << "," << solver_name << ","
                         << "N/A,N/A,N/A,N/A,N/A,N/A,N/A\n";
            } else {
                csv_file << meta.id << "," << meta.category << "," << meta.size << ","
                         << meta.nodes << "," << meta.edges << "," << solver_name << ","
                         << std::fixed << std::setprecision(2)
                         << stats.wall_time_us << "," << stats.cpu_time_us << ","
                         << stats.peak_mem_bytes << "," << stats.iterations << ","
                         << stats.relaxations << "," << stats.accuracy_percent << ","
                         << (stats.has_negative_cycle ? "true" : "false") << "\n";
            }
        };
        
        write_csv_row("Dijkstra", stats_dijkstra);
        write_csv_row("Bellman-Ford", stats_bf);
        write_csv_row("SPFA", stats_spfa);
        write_csv_row("Adaptive Bellman-Ford", stats_abf);
        
        processed++;
        if (processed % 50 == 0 || processed == filtered_list.size()) {
            std::cout << "Processed " << processed << " / " << filtered_list.size() << " graphs...\n";
        }
    }
    
    auto end_bench_time = std::chrono::high_resolution_clock::now();
    double total_bench_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_bench_time - start_bench_time).count() / 1000.0;
    
    std::cout << "\n===================================================\n";
    std::cout << "Benchmarking Complete!\n";
    std::cout << "Total processed: " << processed << " graphs\n";
    std::cout << "Total time     : " << total_bench_duration << " seconds\n";
    std::cout << "Results saved to: " << out_csv_path << "\n";
    std::cout << "===================================================\n";
    
    return 0;
}
