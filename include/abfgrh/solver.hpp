#pragma once
#include "graph.hpp"
#include "metrics.hpp"

namespace abfgrh {

class SSSPSolver {
public:
    virtual ~SSSPSolver() = default;
    virtual SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) = 0;
};

class DijkstraSolver : public SSSPSolver {
public:
    SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) override;
};

class BellmanFordSolver : public SSSPSolver {
public:
    SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) override;
};

class SPFASolver : public SSSPSolver {
public:
    SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) override;
};

class ABFGRHSolver : public SSSPSolver {
public:
    ABFGRHSolver(double alpha = 0.5, size_t k_max = 2)
        : alpha_(alpha), k_max_(k_max) {}

    SolverResult solve(const Graph& g, NodeId source, MetricsTracker& metrics) override;

private:
    bool is_cycle_present_saicd(const std::vector<NodeId>& parents, NodeId updated_node);
    size_t compute_k_u(NodeId u, double diameter, const Graph& g);
    
    double alpha_;
    size_t k_max_;
};

} // namespace abfgrh
