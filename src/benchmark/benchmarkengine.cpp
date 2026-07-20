#include "benchmark/benchmarkengine.hpp"
#include "utils/logger.hpp"
#include <QThread>
#include <random>
#include <chrono>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <time.h>
#endif

#include "abfgrh/graph.hpp"
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"

size_t get_process_memory_bytes() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;
    }
    return 0;
#else
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<size_t>(usage.ru_maxrss) * 1024;
    }
    return 0;
#endif
}

// Thread CPU Time Utility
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

namespace abfgrh {

BenchmarkEngine::BenchmarkEngine(QObject* parent) : QObject(parent), m_running(false), m_stop_requested(false) {}

BenchmarkEngine::~BenchmarkEngine() {
    stop_benchmark();
}

void BenchmarkEngine::start_benchmark(const GraphModel& graph, int trials, bool run_bf, bool run_abf, bool run_spfa, bool run_dijkstra) {
    if (m_running) return;

    m_running = true;
    m_stop_requested = false;

    // Use QThread to run simulation in background
    m_worker_thread = QThread::create([this, graph, trials, run_bf, run_abf, run_spfa, run_dijkstra]() {
        run_simulation(graph, trials, run_bf, run_abf, run_spfa, run_dijkstra);
    });

    connect(m_worker_thread, &QThread::finished, this, [this]() {
        m_running = false;
        m_worker_thread->deleteLater();
        m_worker_thread = nullptr;
        emit benchmark_finished();
    });

    m_worker_thread->start();
}

void BenchmarkEngine::stop_benchmark() {
    if (!m_running) return;
    m_stop_requested = true;
    if (m_worker_thread) {
        m_worker_thread->wait();
    }
}

void BenchmarkEngine::run_simulation(GraphModel graph, int trials, bool run_bf, bool run_abf, bool run_spfa, bool run_dijkstra) {
    emit log_message("Initializing benchmark execution framework...", 0);
    QThread::msleep(300);

    int total_algos = (run_bf ? 1 : 0) + (run_abf ? 1 : 0) + (run_spfa ? 1 : 0) + (run_dijkstra ? 1 : 0);
    if (total_algos == 0) {
        emit log_message("Error: No algorithms selected for benchmark.", 2);
        return;
    }

    size_t n = graph.vertex_count();
    if (n == 0) {
        emit log_message("Error: Graph is empty. Load or generate a graph first.", 2);
        return;
    }

    // Convert GraphModel to abfgrh::Graph
    std::vector<std::pair<abfgrh::NodeId, abfgrh::Edge>> temp_edges;
    temp_edges.reserve(graph.edges().size());
    for (const auto& e : graph.edges()) {
        temp_edges.push_back({static_cast<abfgrh::NodeId>(e.u), {static_cast<abfgrh::NodeId>(e.v), e.weight}});
    }
    
    abfgrh::Graph g(n, temp_edges);

    emit log_message(QString("Graph Profile: Vertices = %1, Edges = %2").arg(n).arg(g.get_num_edges()), 0);
    emit log_message(QString("Executing %1 independent trials per algorithm for statistical stability...").arg(trials), 0);

    // Scan for negative weights
    bool has_neg_weights = false;
    for (double w : g.get_edge_weight()) {
        if (w < 0.0) {
            has_neg_weights = true;
            break;
        }
    }

    // Solve with reference solver to get ground truth starting at source 0
    abfgrh::SolverResult ref_res;
    abfgrh::MetricsTracker m_ref;
    if (has_neg_weights) {
        abfgrh::BellmanFordSolver bf;
        ref_res = bf.solve(g, 0, m_ref);
    } else {
        abfgrh::DijkstraSolver dijkstra;
        ref_res = dijkstra.solve(g, 0, m_ref);
    }

    int current_algo = 0;
    auto update_progress = [&]() {
        current_algo++;
        int pct = (current_algo * 100) / total_algos;
        emit progress_updated(std::min(100, pct));
    };

    // Helper lambda to run solver
    auto run_actual_solver = [&](const std::string& name, auto& solver) {
        emit log_message(QString("Running solver: %1...").arg(QString::fromStdString(name)), 0);
        
        double total_wall_ms = 0.0;
        double total_cpu_ms = 0.0;
        size_t total_mem_bytes = 0;

        abfgrh::MetricsTracker metrics;
        abfgrh::SolverResult res;
        
        for (int trial = 0; trial < trials; ++trial) {
            if (m_stop_requested) return false;
            
            metrics.reset();
            
            size_t mem_start = get_process_memory_bytes();
            double start_cpu = get_cpu_time_us();
            auto start_wall = std::chrono::high_resolution_clock::now();
            
            res = solver.solve(g, 0, metrics);
            
            auto end_wall = std::chrono::high_resolution_clock::now();
            double end_cpu = get_cpu_time_us();
            size_t mem_end = get_process_memory_bytes();
            
            size_t trial_mem = (mem_end >= mem_start) ? (mem_end - mem_start) : 0;
            total_mem_bytes += trial_mem;
            
            double wall_ms = std::chrono::duration_cast<std::chrono::nanoseconds>(end_wall - start_wall).count() / 1000000.0;
            double cpu_ms = (end_cpu - start_cpu) / 1000.0;
            if (cpu_ms < 0) cpu_ms = 0.0;
            if (cpu_ms > wall_ms) cpu_ms = wall_ms;
            
            total_wall_ms += wall_ms;
            total_cpu_ms += cpu_ms;
            
            // Yield a bit to keep UI responsive
            if (trial % 5 == 0) {
                QThread::msleep(2);
            }
        }
        
        double avg_wall_ms = total_wall_ms / trials;
        double avg_cpu_ms = total_cpu_ms / trials;
        size_t avg_mem_bytes = total_mem_bytes / trials;
        if (avg_mem_bytes == 0) {
            // Est structure footprint as baseline fallback if OS granularity is coarse
            if (name == "Dijkstra") avg_mem_bytes = n * sizeof(double) * 2;
            else if (name == "Bellman-Ford") avg_mem_bytes = n * sizeof(double);
            else if (name == "SPFA") avg_mem_bytes = n * (sizeof(double) + sizeof(size_t));
            else if (name == "Adaptive Bellman-Ford") avg_mem_bytes = n * (sizeof(double) + sizeof(uint32_t) + sizeof(size_t));
        }
        double final_mem_kb = static_cast<double>(avg_mem_bytes) / 1024.0;
        
        // Evaluate accuracy against reference solver
        double acc = 100.0;
        if (ref_res.has_negative_cycle) {
            acc = res.has_negative_cycle ? 100.0 : 0.0;
        } else if (res.has_negative_cycle) {
            acc = 0.0;
        } else {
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
            acc = ((double)match_count / n) * 100.0;
        }
        
        BenchmarkRecord rec{
            name, 
            static_cast<int>(n), 
            static_cast<int>(g.get_num_edges()), 
            avg_wall_ms, 
            avg_cpu_ms, 
            final_mem_kb, 
            static_cast<int>(metrics.iteration_count.load()), 
            static_cast<int>(metrics.relaxation_count.load()), 
            static_cast<int>(metrics.queue_operations.load()), 
            res.has_negative_cycle, 
            acc
        };
        
        m_results.push_back(rec);
        emit record_added(rec);
        
        if (res.has_negative_cycle) {
            emit log_message(QString("%1 completed: Negative cycle DETECTED at V=%2 in %3 ms (CPU: %4 ms).")
                .arg(QString::fromStdString(name)).arg(n).arg(avg_wall_ms, 0, 'f', 4).arg(avg_cpu_ms, 0, 'f', 4), 1);
        } else {
            emit log_message(QString("%1 completed: SSSP solved. Mean runtime: %2 ms (CPU: %3 ms). Accuracy: %4%")
                .arg(QString::fromStdString(name)).arg(avg_wall_ms, 0, 'f', 4).arg(avg_cpu_ms, 0, 'f', 4).arg(acc, 0, 'f', 1), 3);
        }
        
        return true;
    };

    if (run_dijkstra) {
        abfgrh::DijkstraSolver solver;
        if (!run_actual_solver("Dijkstra", solver)) return;
        update_progress();
    }
    if (run_bf) {
        abfgrh::BellmanFordSolver solver;
        if (!run_actual_solver("Bellman-Ford", solver)) return;
        update_progress();
    }
    if (run_spfa) {
        abfgrh::SPFASolver solver;
        if (!run_actual_solver("SPFA", solver)) return;
        update_progress();
    }
    if (run_abf) {
        abfgrh::ABFGRHSolver solver;
        if (!run_actual_solver("Adaptive Bellman-Ford", solver)) return;
        update_progress();
    }

    emit log_message("Benchmark execution sequence finished successfully.", 3);
}

} // namespace abfgrh
