#pragma once

#include <QChart>
#include <vector>
#include "benchmark/benchmarkengine.hpp"

namespace abfgrh {

class ChartManager {
public:
    static QChart* create_runtime_chart(const std::vector<BenchmarkRecord>& records, bool dark_theme = true);
    static QChart* create_memory_chart(const std::vector<BenchmarkRecord>& records, bool dark_theme = true);
    static QChart* create_iterations_relaxations_chart(const std::vector<BenchmarkRecord>& records, bool dark_theme = true);
    static QChart* create_speedup_chart(const std::vector<BenchmarkRecord>& records, bool dark_theme = true);
    static QChart* create_scalability_chart(const std::vector<BenchmarkRecord>& records, bool dark_theme = true);

private:
    static void apply_theme(QChart* chart, bool dark_theme);
};

} // namespace abfgrh
