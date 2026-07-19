#include <gtest/gtest.h>
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"
#include <fstream>

// Helper to write temporary graph files
static void write_temp_graph_cycle(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    f << content;
}

TEST(CycleTest, NegativeCycleDetection) {
    std::string path = "temp_cycle_graph.txt";
    write_temp_graph_cycle(path, 
        "0 1 1\n"
        "1 2 -1\n"
        "2 3 -2\n"
        "3 1 -1\n"
    );
    
    abfgrh::Graph g(path);
    abfgrh::MetricsTracker m2, m3, m4;
    
    abfgrh::BellmanFordSolver bf;
    abfgrh::SPFASolver spfa;
    abfgrh::ABFGRHSolver abf;
    
    auto r2 = bf.solve(g, 0, m2);
    auto r3 = spfa.solve(g, 0, m3);
    auto r4 = abf.solve(g, 0, m4);
    
    EXPECT_TRUE(r2.has_negative_cycle);
    EXPECT_TRUE(r3.has_negative_cycle);
    EXPECT_TRUE(r4.has_negative_cycle);
}
