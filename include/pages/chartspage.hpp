#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QChartView>
#include "benchmark/benchmarkengine.hpp"

namespace abfgrh {

class ChartsPage : public QWidget {
    Q_OBJECT

public:
    explicit ChartsPage(BenchmarkEngine* engine, QWidget* parent = nullptr);
    void refresh_charts(bool dark_theme = true);

private slots:
    void on_zoom_in();
    void on_zoom_out();
    void on_zoom_reset();
    void on_export_png();
    void on_export_pdf();

private:
    void setup_ui();
    QChartView* current_view() const;

    BenchmarkEngine* m_engine;

    QTabWidget* m_tab_widget;
    QChartView* m_view_runtime;
    QChartView* m_view_memory;
    QChartView* m_view_relax;
    QChartView* m_view_speedup;
    QChartView* m_view_scale;
};

} // namespace abfgrh
