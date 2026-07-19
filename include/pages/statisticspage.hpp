#pragma once

#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include "benchmark/benchmarkengine.hpp"

namespace abfgrh {

class StatisticsPage : public QWidget {
    Q_OBJECT

public:
    explicit StatisticsPage(BenchmarkEngine* engine, QWidget* parent = nullptr);
    void update_statistics();

private slots:
    void on_dataset_changed(int index);

private:
    void setup_ui();

    BenchmarkEngine* m_engine;

    QComboBox* m_cmb_dataset;
    QTableWidget* m_tbl_graph_stats;
    QTableWidget* m_tbl_exec_stats;
};

} // namespace abfgrh
