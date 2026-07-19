#include "abfgrh/metrics.hpp"
#include <iostream>

namespace abfgrh {

MetricsTracker::MetricsTracker() {
    reset();
}

void MetricsTracker::reset() {
    relaxation_count = 0;
    cycle_checks = 0;
    iteration_count = 0;
    queue_operations = 0;
    solve_time = std::chrono::high_resolution_clock::duration::zero();
}

void MetricsTracker::print_summary() const {
    std::cout << "--- SSSP Solve Metrics Summary ---" << std::endl;
    std::cout << "Relaxation operations: " << relaxation_count.load() << std::endl;
    std::cout << "Queue operations     : " << queue_operations.load() << std::endl;
    std::cout << "Negative cycle checks: " << cycle_checks.load() << std::endl;
    std::cout << "Algorithm iterations : " << iteration_count.load() << std::endl;
    std::cout << "Solve execution time : " 
              << std::chrono::duration_cast<std::chrono::microseconds>(solve_time).count() 
              << " us" << std::endl;
    std::cout << "----------------------------------" << std::endl;
}

} // namespace abfgrh
