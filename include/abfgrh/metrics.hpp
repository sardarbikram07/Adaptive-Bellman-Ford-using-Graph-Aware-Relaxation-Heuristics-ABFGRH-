#pragma once
#include <atomic>
#include <chrono>

namespace abfgrh {

class MetricsTracker {
public:
    MetricsTracker();

    void reset();
    void print_summary() const;

    std::atomic<size_t> relaxation_count{0};
    std::atomic<size_t> cycle_checks{0};
    std::atomic<size_t> iteration_count{0};
    std::atomic<size_t> queue_operations{0};
    std::chrono::high_resolution_clock::duration solve_time{0};
};

} // namespace abfgrh
