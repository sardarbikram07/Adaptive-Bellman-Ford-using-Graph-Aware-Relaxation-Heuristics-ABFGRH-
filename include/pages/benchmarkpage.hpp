#pragma once

#include <QWidget>
#include <QCheckBox>
#include <QSpinBox>
#include <QPushButton>
#include <QProgressBar>
#include <QTextEdit>
#include <QTableWidget>
#include <QGroupBox>
#include <QLabel>
#include "graph/graphmodel.hpp"
#include "benchmark/benchmarkengine.hpp"

namespace abfgrh {

class BenchmarkPage : public QWidget {
    Q_OBJECT

public:
    explicit BenchmarkPage(GraphModel* graph, BenchmarkEngine* engine, QWidget* parent = nullptr);

signals:
    void log_broadcasted(const QString& text);
    void stats_updated(double max_speedup);

private slots:
    void on_run_clicked();
    void on_stop_clicked();
    void on_progress_updated(int percent);
    void on_log_message(const QString& message, int level);
    void on_record_added(const BenchmarkRecord& record);
    void on_benchmark_finished();

private:
    void setup_ui();

    GraphModel* m_graph;
    BenchmarkEngine* m_engine;

    QCheckBox* m_chk_bf;
    QCheckBox* m_chk_abf;
    QCheckBox* m_chk_spfa;
    QCheckBox* m_chk_dijkstra;
    QSpinBox* m_spn_trials;

    QPushButton* m_btn_run;
    QPushButton* m_btn_stop;
    QProgressBar* m_progress;
    QTextEdit* m_txt_log;
    QTableWidget* m_tbl_results;

    // Adaptive Bellman-Ford vs Bellman-Ford Summary Panel
    QGroupBox* m_grp_summary;
    QLabel* m_lbl_sum_speedup;
    QLabel* m_lbl_sum_relax;
    QLabel* m_lbl_sum_iter;
    QLabel* m_lbl_sum_mem;
    QLabel* m_lbl_sum_cpu;
    QLabel* m_lbl_sum_status;
};

} // namespace abfgrh
