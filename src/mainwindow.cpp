#include "mainwindow.hpp"
#include "utils/logger.hpp"
#include "utils/configurationmanager.hpp"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QToolBar>
#include <QFile>
#include <QMessageBox>
#include <QMetaObject>

namespace abfgrh {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setup_ui();
    setup_connections();
    
    // Load default theme from configuration
    bool dark = ConfigurationManager::instance().settings().dark_theme;
    load_stylesheet(dark);

    // Initial logs
    Logger::instance().log("Adaptive Bellman-Ford SSSP Benchmark Suite Initialized.", LogLevel::SUCCESS);
    Logger::instance().log("Visual Studio 2022 Build environment ready.", LogLevel::INFO);
}

void MainWindow::setup_ui() {
    resize(1280, 800);
    setWindowTitle("Adaptive Bellman-Ford Benchmark Suite");

    // Add Top Toolbar
    QToolBar* toolbar = addToolBar("Control Panel");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QAction* act_gen = toolbar->addAction("Generate Graph");
    QAction* act_load = toolbar->addAction("Load Dataset");
    QAction* act_run = toolbar->addAction("Run Benchmarks");
    QAction* act_report = toolbar->addAction("Export Reports");
    toolbar->addSeparator();
    QAction* act_clear = toolbar->addAction("Clear Logs");

    // Central Splitter layout
    QSplitter* main_splitter = new QSplitter(Qt::Horizontal, this);
    main_splitter->setHandleWidth(1);

    // Left Navigation Frame
    QFrame* sidebar = new QFrame(this);
    sidebar->setObjectName("SidebarFrame");
    sidebar->setFixedWidth(240);
    QVBoxLayout* sidebar_layout = new QVBoxLayout(sidebar);
    sidebar_layout->setContentsMargins(0, 0, 0, 0);
    sidebar_layout->setSpacing(0);

    // Header title in sidebar
    QLabel* sb_title = new QLabel("ABF BENCHMARK", sidebar);
    sb_title->setObjectName("SidebarTitle");
    sb_title->setAlignment(Qt::AlignCenter);
    
    QLabel* sb_subtitle = new QLabel("M.Tech DSA Research Suite", sidebar);
    sb_subtitle->setObjectName("SidebarSubtitle");
    sb_subtitle->setAlignment(Qt::AlignCenter);

    sidebar_layout->addSpacing(15);
    sidebar_layout->addWidget(sb_title);
    sidebar_layout->addWidget(sb_subtitle);

    // Nav List
    m_lst_nav = new QListWidget(sidebar);
    m_lst_nav->addItem("   Dashboard");
    m_lst_nav->addItem("   Research Demo");
    m_lst_nav->addItem("   Graph Generator");
    m_lst_nav->addItem("   Load Graph");
    m_lst_nav->addItem("   SSSP Algorithms");
    m_lst_nav->addItem("   Benchmark Suite");
    m_lst_nav->addItem("   Correctness Tests");
    m_lst_nav->addItem("   Statistics Table");
    m_lst_nav->addItem("   Performance Charts");
    m_lst_nav->addItem("   Research Reports");
    m_lst_nav->addItem("   Suite Settings");
    m_lst_nav->addItem("   About ABF");
    
    m_lst_nav->setCurrentRow(0);
    sidebar_layout->addWidget(m_lst_nav, 1);

    // Right Pages Stack
    m_stack_pages = new QStackedWidget(this);
    m_stack_pages->setObjectName("PageContainer");

    // Instantiate Pages
    m_page_dashboard = new DashboardPage(this);
    m_page_demo = new ResearchDemoPage(this);
    m_page_generator = new GraphGeneratorPage(&m_graph, this);
    m_page_load = new LoadGraphPage(&m_graph, this);
    m_page_algos = new AlgorithmsPage(this);
    m_page_benchmark = new BenchmarkPage(&m_graph, &m_engine, this);
    m_page_testing = new TestingPage(this);
    m_page_stats = new StatisticsPage(&m_engine, this);
    m_page_charts = new ChartsPage(&m_engine, this);
    m_page_reports = new ReportsPage(&m_engine, this);
    m_page_settings = new SettingsPage(this);
    m_page_about = new AboutPage(this);

    // Append to stack
    m_stack_pages->addWidget(m_page_dashboard);   // Row 0
    m_stack_pages->addWidget(m_page_demo);        // Row 1
    m_stack_pages->addWidget(m_page_generator);   // Row 2
    m_stack_pages->addWidget(m_page_load);        // Row 3
    m_stack_pages->addWidget(m_page_algos);       // Row 4
    m_stack_pages->addWidget(m_page_benchmark);   // Row 5
    m_stack_pages->addWidget(m_page_testing);     // Row 6
    m_stack_pages->addWidget(m_page_stats);       // Row 7
    m_stack_pages->addWidget(m_page_charts);      // Row 8
    m_stack_pages->addWidget(m_page_reports);     // Row 9
    m_stack_pages->addWidget(m_page_settings);    // Row 10
    m_stack_pages->addWidget(m_page_about);       // Row 11

    main_splitter->addWidget(sidebar);
    main_splitter->addWidget(m_stack_pages);
    setCentralWidget(main_splitter);

    // Add Status Bar
    QStatusBar* status = statusBar();
    m_lbl_status_graph = new QLabel("Active Graph: 0 Nodes, 0 Edges (Not Selected)  |  ", this);
    m_lbl_status_solver = new QLabel("Solver State: Idle", this);
    status->addPermanentWidget(m_lbl_status_graph);
    status->addPermanentWidget(m_lbl_status_solver);

    // Connect toolbar actions
    connect(act_gen, &QAction::triggered, this, &MainWindow::on_tb_generate);
    connect(act_load, &QAction::triggered, this, &MainWindow::on_tb_load);
    connect(act_run, &QAction::triggered, this, &MainWindow::on_tb_run);
    connect(act_report, &QAction::triggered, this, &MainWindow::on_tb_report);
    connect(act_clear, &QAction::triggered, this, &MainWindow::on_tb_clear_logs);
}

void MainWindow::setup_connections() {
    // Navigation index changes
    connect(m_lst_nav, &QListWidget::currentRowChanged, this, &MainWindow::on_navigation_changed);

    // Page updates
    connect(m_page_generator, &GraphGeneratorPage::graph_generated, this, &MainWindow::on_graph_state_updated);
    connect(m_page_load, &LoadGraphPage::graph_loaded, this, &MainWindow::on_graph_state_updated);
    connect(m_page_benchmark, &BenchmarkPage::stats_updated, this, &MainWindow::on_stats_updated);
    connect(m_page_settings, &SettingsPage::theme_changed, this, &MainWindow::on_theme_toggled);

    // Connect benchmark log stream to charts refreshing
    connect(&m_engine, &BenchmarkEngine::benchmark_finished, this, [this]() {
        m_page_charts->refresh_charts(ConfigurationManager::instance().settings().dark_theme);
        m_page_stats->update_statistics();
        m_lbl_status_solver->setText("Solver State: Completed");
        m_lbl_status_solver->setStyleSheet("color: #10b981;");
    });
    connect(&m_engine, &BenchmarkEngine::record_added, this, [this]() {
        m_lbl_status_solver->setText("Solver State: Relaxing...");
        m_lbl_status_solver->setStyleSheet("color: #38bdf8;");
    });

    // Thread-safe Logger UI feed binding
    Logger::instance().register_callback([this](LogLevel level, const std::string& text) {
        QString qtext = QString::fromStdString(text);
        // Safely invoke list widget append across threads
        QMetaObject::invokeMethod(m_page_dashboard, "append_log", 
                                  Qt::QueuedConnection, 
                                  Q_ARG(QString, qtext));
    });
}

void MainWindow::load_stylesheet(bool dark_theme) {
    if (dark_theme) {
        QFile file(":/style.qss");
        if (file.open(QFile::ReadOnly)) {
            QString style = QLatin1String(file.readAll());
            setStyleSheet(style);
            file.close();
        }
    } else {
        setStyleSheet(""); // Clears and reverts to clean OS light widgets style
    }
}

void MainWindow::on_navigation_changed(int row) {
    m_stack_pages->setCurrentIndex(row);
}

void MainWindow::on_theme_toggled(bool dark_theme) {
    load_stylesheet(dark_theme);
    m_page_charts->refresh_charts(dark_theme);
}

void MainWindow::on_graph_state_updated(int vertices, int edges, const QString& type) {
    m_active_graph_type = type;
    
    // Update status labels
    m_lbl_status_graph->setText(QString("Active Graph: %1 Nodes, %2 Edges (%3)  |  ")
        .arg(vertices).arg(edges).arg(type));
    
    // Update dashboard labels
    m_page_dashboard->update_stats(vertices, edges, type, 0.0);

    // Refresh charts automatically to reflect new dimensions
    m_page_charts->refresh_charts(ConfigurationManager::instance().settings().dark_theme);
}

void MainWindow::on_stats_updated(double max_speedup) {
    m_page_dashboard->update_stats(m_graph.vertex_count(), m_graph.edge_count(), m_active_graph_type, max_speedup);
}

void MainWindow::on_tb_generate() {
    m_lst_nav->setCurrentRow(2); // Jump to Generator
}

void MainWindow::on_tb_load() {
    m_lst_nav->setCurrentRow(3); // Jump to Loader
}

void MainWindow::on_tb_run() {
    m_lst_nav->setCurrentRow(5); // Jump to Benchmark runner
}

void MainWindow::on_tb_report() {
    m_lst_nav->setCurrentRow(9); // Jump to Reports
}

void MainWindow::on_tb_clear_logs() {
    Logger::instance().clear();
    Logger::instance().log("Logger stream cleared.", LogLevel::WARNING);
    QMessageBox::information(this, "Logs Cleared", "The application debug stream logs were cleared.");
}

} // namespace abfgrh
