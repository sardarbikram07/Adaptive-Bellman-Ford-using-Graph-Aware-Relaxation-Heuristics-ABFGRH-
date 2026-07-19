#include "abfgrh/graph.hpp"
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"
#include <iostream>
#include <memory>
#include <fstream>

int main(int argc, char* argv[]) {
    std::cout << "Adaptive Bellman-Ford using Graph-Aware Relaxation Heuristics (ABFGRH) CLI" << std::endl;
    
    std::string graph_path = "temp_pos_graph.txt"; // Fallback to a temporary file path
    if (argc > 1) {
        graph_path = argv[1];
    }
    
    // Check if the graph file exists
    std::ifstream test_file(graph_path);
    if (!test_file.is_open()) {
        std::cout << "Usage: abfgrh_cli.exe <path_to_graph_file.txt>" << std::endl;
        std::cout << "Error: Could not open file: " << graph_path << std::endl;
        std::cout << "Please provide a valid graph text file or run the benchmark/unit tests." << std::endl;
        return 1;
    }
    test_file.close();
    
    try {
        abfgrh::Graph graph(graph_path);
        abfgrh::MetricsTracker tracker;
        
        // Use SPFASolver as the default baseline in CLI for demonstration
        std::unique_ptr<abfgrh::SSSPSolver> solver = std::make_unique<abfgrh::SPFASolver>();
        
        std::cout << "Running baseline SPFA solver on source node 0..." << std::endl;
        auto result = solver->solve(graph, 0, tracker);
        
        tracker.print_summary();
        std::cout << "SSSP solve finished. Distances size: " << result.distances.size() << std::endl;
        if (result.has_negative_cycle) {
            std::cout << "Warning: Negative cycle detected!" << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Exception occurred during execution: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
