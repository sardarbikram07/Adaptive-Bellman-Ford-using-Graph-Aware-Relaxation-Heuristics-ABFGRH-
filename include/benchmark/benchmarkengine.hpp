#pragma once

#include <QObject>
#include <QThread>
#include <vector>
#include <string>
#include "graph/graphmodel.hpp"

namespace abfgrh {

struct BenchmarkRecord {
    std::string algorithm;
    int vertices = 0;
    int edges = 0;
    double runtime_ms = 0.0;
    double cpu_time_ms = 0.0;
    double memory_kb = 0.0;
    int iterations = 0;
    int relaxations = 0;
    int queue_ops = 0;
    bool negative_cycle = false;
    double accuracy = 100.0; // percentage
};

class BenchmarkEngine : public QObject {
    Q_OBJECT

public:
    BenchmarkEngine(QObject* parent = nullptr);
    ~BenchmarkEngine();

    void start_benchmark(const GraphModel& graph, int trials, bool run_bf, bool run_abf, bool run_spfa, bool run_dijkstra);
    void stop_benchmark();
    bool is_running() const { return m_running; }

    const std::vector<BenchmarkRecord>& results() const { return m_results; }
    void clear_results() { m_results.clear(); }

signals:
    void progress_updated(int percent);
    void log_message(const QString& message, int level); // level: 0=info, 1=warn, 2=error, 3=success
    void benchmark_finished();
    void record_added(const BenchmarkRecord& record);

private:
    void run_simulation(GraphModel graph, int trials, bool run_bf, bool run_abf, bool run_spfa, bool run_dijkstra);

    std::vector<BenchmarkRecord> m_results;
    bool m_running = false;
    bool m_stop_requested = false;
    QThread* m_worker_thread = nullptr;
};

} // namespace abfgrh
