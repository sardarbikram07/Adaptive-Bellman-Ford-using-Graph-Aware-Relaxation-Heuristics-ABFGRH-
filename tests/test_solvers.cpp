#include <gtest/gtest.h>
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"
#include <fstream>

// Helper to write temporary graph files
void write_temp_graph(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    f << content;
}

TEST(SolverTest, PositiveWeightsCorrectness) {
    std::string path = "temp_pos_graph.txt";
    write_temp_graph(path, 
        "0 1 10\n"
        "0 2 3\n"
        "1 2 1\n"
        "1 3 2\n"
        "2 1 4\n"
        "2 3 8\n"
        "2 4 2\n"
        "3 4 7\n"
        "4 3 9\n"
    );
    
    abfgrh::Graph g(path);
    abfgrh::MetricsTracker m1, m2, m3, m4;
    
    abfgrh::DijkstraSolver dijkstra;
    abfgrh::BellmanFordSolver bf;
    abfgrh::SPFASolver spfa;
    abfgrh::ABFGRHSolver abf;
    
    auto r1 = dijkstra.solve(g, 0, m1);
    auto r2 = bf.solve(g, 0, m2);
    auto r3 = spfa.solve(g, 0, m3);
    auto r4 = abf.solve(g, 0, m4);
    
    // Check sizes
    ASSERT_EQ(r1.distances.size(), 5);
    ASSERT_EQ(r2.distances.size(), 5);
    ASSERT_EQ(r3.distances.size(), 5);
    ASSERT_EQ(r4.distances.size(), 5);
    
    // Check cycle status
    EXPECT_FALSE(r1.has_negative_cycle);
    EXPECT_FALSE(r2.has_negative_cycle);
    EXPECT_FALSE(r3.has_negative_cycle);
    EXPECT_FALSE(r4.has_negative_cycle);
    
    // Expected values: [0, 7, 3, 9, 5]
    std::vector<abfgrh::Weight> expected = {0.0, 7.0, 3.0, 9.0, 5.0};
    for (size_t i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(r1.distances[i], expected[i]);
        EXPECT_DOUBLE_EQ(r2.distances[i], expected[i]);
        EXPECT_DOUBLE_EQ(r3.distances[i], expected[i]);
        EXPECT_DOUBLE_EQ(r4.distances[i], expected[i]);
    }
}

TEST(SolverTest, NegativeWeightsCorrectness) {
    std::string path = "temp_neg_graph.txt";
    write_temp_graph(path, 
        "0 1 6\n"
        "0 2 7\n"
        "1 2 8\n"
        "1 3 5\n"
        "1 4 -4\n"
        "2 3 -3\n"
        "2 4 9\n"
        "3 1 -2\n"
        "4 3 7\n"
    );
    
    abfgrh::Graph g(path);
    abfgrh::MetricsTracker m2, m3, m4;
    
    abfgrh::BellmanFordSolver bf;
    abfgrh::SPFASolver spfa;
    abfgrh::ABFGRHSolver abf;
    
    auto r2 = bf.solve(g, 0, m2);
    auto r3 = spfa.solve(g, 0, m3);
    auto r4 = abf.solve(g, 0, m4);
    
    ASSERT_EQ(r2.distances.size(), 5);
    ASSERT_EQ(r3.distances.size(), 5);
    ASSERT_EQ(r4.distances.size(), 5);
    
    EXPECT_FALSE(r2.has_negative_cycle);
    EXPECT_FALSE(r3.has_negative_cycle);
    EXPECT_FALSE(r4.has_negative_cycle);
    
    // Expected values: [0, 2, 7, 4, -2]
    std::vector<abfgrh::Weight> expected = {0.0, 2.0, 7.0, 4.0, -2.0};
    for (size_t i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(r2.distances[i], expected[i]);
        EXPECT_DOUBLE_EQ(r3.distances[i], expected[i]);
        EXPECT_DOUBLE_EQ(r4.distances[i], expected[i]);
    }
}
