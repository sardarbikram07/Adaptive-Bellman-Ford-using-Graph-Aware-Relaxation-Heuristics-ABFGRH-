#pragma once
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace abfgrh {

using NodeId = uint32_t;
using Weight = double;

constexpr Weight INF = std::numeric_limits<Weight>::infinity();
constexpr NodeId NIL = std::numeric_limits<NodeId>::max();

struct Edge {
    NodeId target;
    Weight weight;
};

struct SolverResult {
    std::vector<Weight> distances;
    std::vector<NodeId> parents;
    bool has_negative_cycle;
};

class NegativeCycleException : public std::runtime_error {
public:
    explicit NegativeCycleException(const std::string& message)
        : std::runtime_error(message) {}
};

} // namespace abfgrh
