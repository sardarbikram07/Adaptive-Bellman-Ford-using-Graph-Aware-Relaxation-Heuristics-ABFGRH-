#pragma once

#include <string>
#include <vector>
#include "benchmark/benchmarkengine.hpp"

namespace abfgrh {

class ReportGenerator {
public:
    static bool export_csv(const std::string& filepath, const std::vector<BenchmarkRecord>& records);
    static bool export_json(const std::string& filepath, const std::vector<BenchmarkRecord>& records);
    static bool export_pdf(const std::string& filepath, const std::vector<BenchmarkRecord>& records, const std::string& report_title);
};

} // namespace abfgrh
