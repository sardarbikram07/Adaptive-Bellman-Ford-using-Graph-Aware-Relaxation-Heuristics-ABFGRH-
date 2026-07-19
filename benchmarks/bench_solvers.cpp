#include <benchmark/benchmark.h>
#include <string>
#include "abfgrh/graph.hpp"
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"

// Utility to define benchmarks for different graph files and SSSP solvers
template <typename SolverType>
static void BM_Solve_Graph(benchmark::State& state, const std::string& filepath) {
    abfgrh::Graph g(filepath);
    abfgrh::MetricsTracker m;
    SolverType solver;
    
    for (auto _ : state) {
        auto result = solver.solve(g, 0, m);
        benchmark::DoNotOptimize(result);
    }
}

// Sparse Graph Benchmarks (500 nodes)
static void BM_Dijkstra_Sparse_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::DijkstraSolver>(state, "data/graph_sparse_medium_0.txt");
}
static void BM_BellmanFord_Sparse_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::BellmanFordSolver>(state, "data/graph_sparse_medium_0.txt");
}
static void BM_SPFA_Sparse_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::SPFASolver>(state, "data/graph_sparse_medium_0.txt");
}
static void BM_ABFGRH_Sparse_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::ABFGRHSolver>(state, "data/graph_sparse_medium_0.txt");
}

BENCHMARK(BM_Dijkstra_Sparse_Medium);
BENCHMARK(BM_BellmanFord_Sparse_Medium);
BENCHMARK(BM_SPFA_Sparse_Medium);
BENCHMARK(BM_ABFGRH_Sparse_Medium);

// Scale-Free Graph Benchmarks (500 nodes)
static void BM_Dijkstra_ScaleFree_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::DijkstraSolver>(state, "data/graph_scale_free_medium_0.txt");
}
static void BM_BellmanFord_ScaleFree_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::BellmanFordSolver>(state, "data/graph_scale_free_medium_0.txt");
}
static void BM_SPFA_ScaleFree_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::SPFASolver>(state, "data/graph_scale_free_medium_0.txt");
}
static void BM_ABFGRH_ScaleFree_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::ABFGRHSolver>(state, "data/graph_scale_free_medium_0.txt");
}

BENCHMARK(BM_Dijkstra_ScaleFree_Medium);
BENCHMARK(BM_BellmanFord_ScaleFree_Medium);
BENCHMARK(BM_SPFA_ScaleFree_Medium);
BENCHMARK(BM_ABFGRH_ScaleFree_Medium);

// Road Network Graph Benchmarks (500 nodes)
static void BM_Dijkstra_Road_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::DijkstraSolver>(state, "data/graph_road_medium_0.txt");
}
static void BM_BellmanFord_Road_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::BellmanFordSolver>(state, "data/graph_road_medium_0.txt");
}
static void BM_SPFA_Road_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::SPFASolver>(state, "data/graph_road_medium_0.txt");
}
static void BM_ABFGRH_Road_Medium(benchmark::State& state) {
    BM_Solve_Graph<abfgrh::ABFGRHSolver>(state, "data/graph_road_medium_0.txt");
}

BENCHMARK(BM_Dijkstra_Road_Medium);
BENCHMARK(BM_BellmanFord_Road_Medium);
BENCHMARK(BM_SPFA_Road_Medium);
BENCHMARK(BM_ABFGRH_Road_Medium);

// Trigger language server update

