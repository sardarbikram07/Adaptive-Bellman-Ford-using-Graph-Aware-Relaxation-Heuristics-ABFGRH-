#include "pages/chartspage.hpp"
#include "charts/chartmanager.hpp"
#include "utils/logger.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QPdfWriter>
#include <QPainter>
#include <QPixmap>
#include <QLabel>

namespace abfgrh {

ChartsPage::ChartsPage(BenchmarkEngine* engine, QWidget* parent) : QWidget(parent), m_engine(engine) {
    setup_ui();
    refresh_charts(true); // Default to dark theme
}

void ChartsPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(15);

    // Title & Control Header
    QHBoxLayout* header_layout = new QHBoxLayout();
    QLabel* title = new QLabel("Algorithm Performance Profiles", this);
    title->setObjectName("PageTitle");
    header_layout->addWidget(title, 1);

    // Global Zoom / Export Controls
    QPushButton* btn_zoom_in = new QPushButton("＋ Zoom In", this);
    QPushButton* btn_zoom_out = new QPushButton("－ Zoom Out", this);
    QPushButton* btn_zoom_reset = new QPushButton("↺ Reset Zoom", this);
    QPushButton* btn_export_png = new QPushButton("Export PNG...", this);
    QPushButton* btn_export_pdf = new QPushButton("Export PDF...", this);

    header_layout->addWidget(btn_zoom_in);
    header_layout->addWidget(btn_zoom_out);
    header_layout->addWidget(btn_zoom_reset);
    header_layout->addWidget(btn_export_png);
    header_layout->addWidget(btn_export_pdf);

    main_layout->addLayout(header_layout);

    // Tab widget for QChartViews
    m_tab_widget = new QTabWidget(this);
    
    m_view_runtime = new QChartView(this);
    m_view_runtime->setRenderHint(QPainter::Antialiasing);
    m_tab_widget->addTab(m_view_runtime, "Execution Runtime");

    m_view_memory = new QChartView(this);
    m_view_memory->setRenderHint(QPainter::Antialiasing);
    m_tab_widget->addTab(m_view_memory, "Memory Footprint");

    m_view_relax = new QChartView(this);
    m_view_relax->setRenderHint(QPainter::Antialiasing);
    m_tab_widget->addTab(m_view_relax, "Relaxation Efficiency");

    m_view_speedup = new QChartView(this);
    m_view_speedup->setRenderHint(QPainter::Antialiasing);
    m_tab_widget->addTab(m_view_speedup, "ABF Speedup Curve");

    m_view_scale = new QChartView(this);
    m_view_scale->setRenderHint(QPainter::Antialiasing);
    m_tab_widget->addTab(m_view_scale, "V-E Scalability");

    main_layout->addWidget(m_tab_widget, 1);

    // Connects
    connect(btn_zoom_in, &QPushButton::clicked, this, &ChartsPage::on_zoom_in);
    connect(btn_zoom_out, &QPushButton::clicked, this, &ChartsPage::on_zoom_out);
    connect(btn_zoom_reset, &QPushButton::clicked, this, &ChartsPage::on_zoom_reset);
    connect(btn_export_png, &QPushButton::clicked, this, &ChartsPage::on_export_png);
    connect(btn_export_pdf, &QPushButton::clicked, this, &ChartsPage::on_export_pdf);
}

QChartView* ChartsPage::current_view() const {
    QWidget* current = m_tab_widget->currentWidget();
    return qobject_cast<QChartView*>(current);
}

void ChartsPage::on_zoom_in() {
    QChartView* v = current_view();
    if (v && v->chart()) {
        v->chart()->zoomIn();
        Logger::instance().log("Zoomed in on active performance chart view.", LogLevel::INFO);
    }
}

void ChartsPage::on_zoom_out() {
    QChartView* v = current_view();
    if (v && v->chart()) {
        v->chart()->zoomOut();
        Logger::instance().log("Zoomed out on active performance chart view.", LogLevel::INFO);
    }
}

void ChartsPage::on_zoom_reset() {
    QChartView* v = current_view();
    if (v && v->chart()) {
        v->chart()->zoomReset();
        Logger::instance().log("Reset zoom coordinates for active chart view.", LogLevel::INFO);
    }
}

void ChartsPage::on_export_png() {
    QChartView* v = current_view();
    if (!v) return;

    QString filename = QFileDialog::getSaveFileName(this, "Export Chart as Image", "", "PNG Images (*.png)");
    if (filename.isEmpty()) return;

    QPixmap pixmap = v->grab();
    if (pixmap.save(filename)) {
        Logger::instance().log(QString("Chart successfully exported as PNG image: %1").arg(filename).toStdString(), LogLevel::SUCCESS);
        QMessageBox::information(this, "Export Success", "Chart exported to image successfully.");
    } else {
        QMessageBox::critical(this, "Export Failure", "Failed to write image to disk.");
    }
}

void ChartsPage::on_export_pdf() {
    QChartView* v = current_view();
    if (!v) return;

    QString filename = QFileDialog::getSaveFileName(this, "Export Chart to Document", "", "PDF Documents (*.pdf)");
    if (filename.isEmpty()) return;

    QPdfWriter pdfWriter(filename);
    pdfWriter.setPageSize(QPageSize(QPageSize::A4));
    pdfWriter.setPageOrientation(QPageLayout::Landscape);
    pdfWriter.setPageMargins(QMarginsF(30, 30, 30, 30));

    QPainter painter(&pdfWriter);
    if (painter.isActive()) {
        QPixmap pixmap = v->grab();
        // Scale to fit page
        QRect target = painter.viewport();
        double aspect_ratio = (double)pixmap.width() / pixmap.height();
        int target_height = target.width() / aspect_ratio;
        
        QRect draw_rect(target.left(), target.top() + (target.height() - target_height)/2, target.width(), target_height);
        painter.drawPixmap(draw_rect, pixmap);
        painter.end();

        Logger::instance().log(QString("Chart successfully exported as PDF document: %1").arg(filename).toStdString(), LogLevel::SUCCESS);
        QMessageBox::information(this, "Export Success", "Chart exported as PDF document successfully.");
    } else {
        QMessageBox::critical(this, "Export Failure", "Could not initialize PDF printer.");
    }
}

void ChartsPage::refresh_charts(bool dark_theme) {
    std::vector<BenchmarkRecord> recs = m_engine->results();

    // If no active results, use standard high-fidelity mock data to pre-populate charts!
    if (recs.empty()) {
        recs = {
            {"Dijkstra", 100, 350, 1.25, 1.0, 106.5, 100, 350, 100, false, 100.0},
            {"Bellman-Ford", 100, 350, 452.12, 450.0, 24.0, 100, 35000, 0, false, 100.0},
            {"SPFA", 100, 350, 245.89, 240.0, 88.2, 200, 1050, 200, false, 100.0},
            {"Adaptive Bellman-Ford", 100, 350, 0.589, 0.5, 96.4, 10, 43, 15, false, 100.0}
        };
    }

    // Set new charts
    QChart* old_run = m_view_runtime->chart();
    m_view_runtime->setChart(ChartManager::create_runtime_chart(recs, dark_theme));
    if (old_run) delete old_run;

    QChart* old_mem = m_view_memory->chart();
    m_view_memory->setChart(ChartManager::create_memory_chart(recs, dark_theme));
    if (old_mem) delete old_mem;

    QChart* old_rel = m_view_relax->chart();
    m_view_relax->setChart(ChartManager::create_iterations_relaxations_chart(recs, dark_theme));
    if (old_rel) delete old_rel;

    QChart* old_spd = m_view_speedup->chart();
    m_view_speedup->setChart(ChartManager::create_speedup_chart(recs, dark_theme));
    if (old_spd) delete old_spd;

    QChart* old_scl = m_view_scale->chart();
    m_view_scale->setChart(ChartManager::create_scalability_chart(recs, dark_theme));
    if (old_scl) delete old_scl;
}

} // namespace abfgrh
