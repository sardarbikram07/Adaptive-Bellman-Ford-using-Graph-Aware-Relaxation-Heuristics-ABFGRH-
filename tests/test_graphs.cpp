#include <gtest/gtest.h>
#include "abfgrh/graph.hpp"
#include <fstream>

TEST(GraphTest, BasicGraphLoad) {
    std::string path = "temp_basic_graph.txt";
    std::ofstream f(path);
    f << "0 1 1.5\n";
    f.close();
    
    abfgrh::Graph g(path);
    EXPECT_EQ(g.get_num_nodes(), 2);
    EXPECT_EQ(g.get_num_edges(), 1);
    EXPECT_EQ(g.get_out_degree(0), 1);
    EXPECT_EQ(g.get_out_degree(1), 0);
    
    auto edges = g.get_outgoing_edges(0);
    ASSERT_EQ(edges.size(), 1);
    EXPECT_EQ(edges[0].target, 1);
    EXPECT_DOUBLE_EQ(edges[0].weight, 1.5);
}
