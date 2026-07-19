#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QListWidget>
#include <QLabel>
#include "graph/graphmodel.hpp"
#include "benchmark/benchmarkengine.hpp"
#include "pages/dashboardpage.hpp"
#include "pages/researchdemopage.hpp"
#include "pages/graphgeneratorpage.hpp"
#include "pages/loadgraphpage.hpp"
#include "pages/algorithmspage.hpp"
#include "pages/benchmarkpage.hpp"
#include "pages/testingpage.hpp"
#include "pages/statisticspage.hpp"
#include "pages/chartspage.hpp"
#include "pages/reportspage.hpp"
#include "pages/settingspage.hpp"
#include "pages/aboutpage.hpp"

namespace abfgrh {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() = default;

private slots:
    void on_navigation_changed(int row);
    void on_theme_toggled(bool dark_theme);
    void on_graph_state_updated(int vertices, int edges, const QString& type);
    void on_stats_updated(double max_speedup);
    
    // Toolbar slot actions
    void on_tb_generate();
    void on_tb_load();
    void on_tb_run();
    void on_tb_report();
    void on_tb_clear_logs();

private:
    void setup_ui();
    void setup_connections();
    void load_stylesheet(bool dark_theme);

    // Models
    GraphModel m_graph;
    BenchmarkEngine m_engine;

    // Layout Widgets
    QListWidget* m_lst_nav;
    QStackedWidget* m_stack_pages;
    QLabel* m_lbl_status_graph;
    QLabel* m_lbl_status_solver;

    // Pages
    DashboardPage* m_page_dashboard;
    ResearchDemoPage* m_page_demo;
    GraphGeneratorPage* m_page_generator;
    LoadGraphPage* m_page_load;
    AlgorithmsPage* m_page_algos;
    BenchmarkPage* m_page_benchmark;
    TestingPage* m_page_testing;
    StatisticsPage* m_page_stats;
    ChartsPage* m_page_charts;
    ReportsPage* m_page_reports;
    SettingsPage* m_page_settings;
    AboutPage* m_page_about;

    QString m_active_graph_type = "Not Selected";
};

} // namespace abfgrh
