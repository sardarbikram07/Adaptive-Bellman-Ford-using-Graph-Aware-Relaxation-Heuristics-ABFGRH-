#include "pages/graphgeneratorpage.hpp"
#include "utils/logger.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <QLabel>

namespace abfgrh {

// GraphPreviewCanvas implementation
GraphPreviewCanvas::GraphPreviewCanvas(QWidget* parent) : QWidget(parent), m_graph(nullptr) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(250, 250);
}

void GraphPreviewCanvas::set_graph(const GraphModel* graph) {
    m_graph = graph;
    update();
}

void GraphPreviewCanvas::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Fill background
    painter.fillRect(rect(), QColor("#0f172a")); // Slate 900 (Dark background)

    // Draw subtle border around canvas
    painter.setPen(QPen(QColor("#334155"), 1)); // Slate 700
    painter.drawRect(rect().adjusted(0, 0, -1, -1));

    if (!m_graph || m_graph->vertex_count() == 0) {
        painter.setPen(QColor("#64748b"));
        painter.setFont(QFont("Segoe UI", 12));
        painter.drawText(rect(), Qt::AlignCenter, "Generate a graph to preview topology layout");
        return;
    }

    int n = m_graph->vertex_count();
    int m = m_graph->edge_count();

    if (n > 250 || m > 600) {
        painter.setPen(QColor("#38bdf8"));
        painter.setFont(QFont("Segoe UI", 11, QFont::Bold));
        painter.drawText(QRect(20, height()/2 - 30, width() - 40, 25), Qt::AlignCenter, "Graph Size Exceeds Preview Limits");
        painter.setPen(QColor("#94a3b8"));
        painter.setFont(QFont("Segoe UI", 9));
        painter.drawText(QRect(20, height()/2, width() - 40, 40), Qt::AlignCenter, 
            QString("Nodes: %1, Edges: %2\nGraph cached in memory. Preview rendering skipped for performance.")
            .arg(n).arg(m));
        return;
    }

    // Paint Edges
    for (const auto& e : m_graph->edges()) {
        if (e.u >= n || e.v >= n) continue;
        const auto& n1 = m_graph->vertices()[e.u];
        const auto& n2 = m_graph->vertices()[e.v];

        int x1 = n1.x * width();
        int y1 = n1.y * height();
        int x2 = n2.x * width();
        int y2 = n2.y * height();

        QColor edge_color = (e.weight < 0) ? QColor("#ef4444") : QColor("#0ea5e9"); // Red for negative, Blue for positive
        QPen pen(edge_color, 1);
        if (e.weight < 0) pen.setWidth(2);
        painter.setPen(pen);
        painter.drawLine(x1, y1, x2, y2);
    }

    // Paint Nodes
    for (const auto& node : m_graph->vertices()) {
        int x = node.x * width();
        int y = node.y * height();

        painter.setBrush(QBrush(QColor("#334155")));
        painter.setPen(QPen(QColor("#64748b"), 1.5));
        painter.drawEllipse(x - 8, y - 8, 16, 16);

        // Draw small label for IDs if count is small
        if (n <= 35) {
            painter.setPen(QColor("#ffffff"));
            painter.setFont(QFont("Segoe UI", 7, QFont::Bold));
            painter.drawText(x - 8, y - 8, 16, 16, Qt::AlignCenter, QString::number(node.id));
        }
    }

    // Overlay legend
    painter.setPen(QColor("#94a3b8"));
    painter.setFont(QFont("Segoe UI", 8));
    painter.drawText(10, height() - 35, "Legend:");
    painter.setPen(QColor("#0ea5e9"));
    painter.drawText(10, height() - 20, "● Positive Edge");
    painter.setPen(QColor("#ef4444"));
    painter.drawText(110, height() - 20, "● Negative Edge");
}

// GraphGeneratorPage implementation
GraphGeneratorPage::GraphGeneratorPage(GraphModel* model, QWidget* parent) : QWidget(parent), m_model(model) {
    setup_ui();
}

void GraphGeneratorPage::setup_ui() {
    QHBoxLayout* horizontal_layout = new QHBoxLayout(this);
    horizontal_layout->setContentsMargins(15, 15, 15, 15);
    horizontal_layout->setSpacing(15);

    // Left Panel: Form controls
    QGroupBox* control_group = new QGroupBox("Generator Configuration", this);
    control_group->setMaximumWidth(320);
    QVBoxLayout* control_layout = new QVBoxLayout(control_group);
    control_layout->setContentsMargins(15, 20, 15, 15);
    control_layout->setSpacing(12);

    QFormLayout* form = new QFormLayout();
    form->setVerticalSpacing(10);
    form->setHorizontalSpacing(10);

    m_cmb_topology = new QComboBox(this);
    m_cmb_topology->addItems({"Sparse", "Dense", "Grid", "Scale-Free", "Road", "Random"});
    form->addRow("Topology:", m_cmb_topology);

    m_spn_vertices = new QSpinBox(this);
    m_spn_vertices->setRange(5, 50000);
    m_spn_vertices->setValue(50);
    form->addRow("Vertices (V):", m_spn_vertices);

    m_spn_edges = new QSpinBox(this);
    m_spn_edges->setRange(5, 100000);
    m_spn_edges->setValue(100);
    form->addRow("Edges (E):", m_spn_edges);

    m_spn_seed = new QSpinBox(this);
    m_spn_seed->setRange(1, 999999);
    m_spn_seed->setValue(42);
    form->addRow("Random Seed:", m_spn_seed);

    m_spn_neg_pct = new QSpinBox(this);
    m_spn_neg_pct->setRange(0, 100);
    m_spn_neg_pct->setValue(15);
    form->addRow("Neg Edge %:", m_spn_neg_pct);

    control_layout->addLayout(form);

    // Spacer
    control_layout->addSpacing(10);

    // Buttons
    m_btn_generate = new QPushButton("Generate Dataset", this);
    m_btn_generate->setObjectName("RunButton");
    control_layout->addWidget(m_btn_generate);

    m_btn_preview = new QPushButton("Preview Topology", this);
    control_layout->addWidget(m_btn_preview);

    m_btn_save = new QPushButton("Save to File...", this);
    control_layout->addWidget(m_btn_save);

    m_btn_reset = new QPushButton("Reset Configuration", this);
    control_layout->addWidget(m_btn_reset);

    control_layout->addStretch();

    horizontal_layout->addWidget(control_group);

    // Right Panel: Preview Frame
    QFrame* visual_frame = new QFrame(this);
    visual_frame->setFrameStyle(QFrame::StyledPanel | QFrame::Raised);
    visual_frame->setObjectName("CardWidget");
    QVBoxLayout* canvas_layout = new QVBoxLayout(visual_frame);
    canvas_layout->setContentsMargins(10, 10, 10, 10);

    QLabel* visual_title = new QLabel("Interactive Vector Topology Preview", visual_frame);
    visual_title->setStyleSheet("font-size: 14px; font-weight: bold; color: #38bdf8;");
    canvas_layout->addWidget(visual_title);

    m_canvas = new GraphPreviewCanvas(visual_frame);
    canvas_layout->addWidget(m_canvas, 1);

    horizontal_layout->addWidget(visual_frame);

    // Connects
    connect(m_btn_generate, &QPushButton::clicked, this, &GraphGeneratorPage::on_generate_clicked);
    connect(m_btn_preview, &QPushButton::clicked, this, &GraphGeneratorPage::on_preview_clicked);
    connect(m_btn_save, &QPushButton::clicked, this, &GraphGeneratorPage::on_save_clicked);
    connect(m_btn_reset, &QPushButton::clicked, this, &GraphGeneratorPage::on_reset_clicked);
    connect(m_cmb_topology, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GraphGeneratorPage::on_topology_changed);

    // Initial state setup
    on_topology_changed(0);
}

void GraphGeneratorPage::on_topology_changed(int index) {
    QString top = m_cmb_topology->itemText(index);
    if (top == "Sparse" || top == "Dense" || top == "Scale-Free" || top == "Road") {
        m_spn_edges->setEnabled(false);
        m_spn_edges->setSuffix(" (Auto)");
    } else {
        m_spn_edges->setEnabled(true);
        if (top == "Grid") {
            m_spn_edges->setSuffix(" (Cols)");
        } else {
            m_spn_edges->setSuffix("");
        }
    }

    if (top == "Grid") {
        m_spn_vertices->setSuffix(" (Rows)");
        m_spn_vertices->setRange(2, 100);
        m_spn_vertices->setValue(8);
        m_spn_edges->setRange(2, 100);
        m_spn_edges->setValue(8);
    } else {
        m_spn_vertices->setSuffix("");
        m_spn_vertices->setRange(5, 50000);
        m_spn_vertices->setValue(50);
        if (top != "Sparse" && top != "Dense" && top != "Scale-Free" && top != "Road") {
            m_spn_edges->setRange(5, 100000);
            m_spn_edges->setValue(100);
        }
    }
}

void GraphGeneratorPage::on_generate_clicked() {
    int V = m_spn_vertices->value();
    int E = m_spn_edges->value();
    int seed = m_spn_seed->value();
    int neg_pct = m_spn_neg_pct->value();
    QString topology = m_cmb_topology->currentText();

    Logger::instance().log(QString("Starting generator execution sequence for: %1...").arg(topology).toStdString(), LogLevel::INFO);

    if (topology == "Sparse") {
        m_model->generate_sparse(V, neg_pct, seed);
    } else if (topology == "Dense") {
        m_model->generate_dense(V, neg_pct, seed);
    } else if (topology == "Grid") {
        m_model->generate_grid(V, E, neg_pct, seed); // Row x Col grid
        V = m_model->vertex_count();
        E = m_model->edge_count();
    } else if (topology == "Scale-Free") {
        m_model->generate_scale_free(V, neg_pct, seed);
    } else if (topology == "Road") {
        m_model->generate_road(V, neg_pct, seed);
    } else if (topology == "Random") {
        m_model->generate_random(V, E, neg_pct, true, seed);
    }

    V = m_model->vertex_count();
    E = m_model->edge_count();

    Logger::instance().log(QString("Graph generated successfully! Vertices: %1, Edges: %2").arg(V).arg(E).toStdString(), LogLevel::SUCCESS);
    m_canvas->set_graph(m_model);

    emit graph_generated(V, E, topology);
}

void GraphGeneratorPage::on_preview_clicked() {
    m_canvas->set_graph(m_model);
    Logger::instance().log("Refreshed active topology preview canvas.", LogLevel::INFO);
}

void GraphGeneratorPage::on_save_clicked() {
    if (m_model->vertex_count() == 0) {
        QMessageBox::warning(this, "Empty Graph", "Cannot save an empty graph. Please click Generate first.");
        return;
    }

    QString file_filter = "Text Files (*.txt);;CSV Files (*.csv);;JSON Files (*.json)";
    QString filename = QFileDialog::getSaveFileName(this, "Save Generated Graph", "", file_filter);

    if (filename.isEmpty()) return;

    bool ok = false;
    if (filename.endsWith(".txt")) {
        ok = m_model->save_to_txt(filename.toStdString());
    } else if (filename.endsWith(".csv")) {
        ok = m_model->save_to_csv(filename.toStdString());
    } else if (filename.endsWith(".json")) {
        ok = m_model->save_to_json(filename.toStdString());
    }

    if (ok) {
        Logger::instance().log(QString("Graph successfully exported to: %1").arg(filename).toStdString(), LogLevel::SUCCESS);
        QMessageBox::information(this, "Export Success", "Graph file saved successfully.");
    } else {
        Logger::instance().log(QString("Export failed for file: %1").arg(filename).toStdString(), LogLevel::ERR);
        QMessageBox::critical(this, "Export Error", "Could not write to file.");
    }
}

void GraphGeneratorPage::on_reset_clicked() {
    m_model->clear();
    m_canvas->set_graph(nullptr);
    m_cmb_topology->setCurrentIndex(0);
    m_spn_vertices->setValue(50);
    m_spn_edges->setValue(100);
    m_spn_seed->setValue(42);
    m_spn_neg_pct->setValue(15);
    Logger::instance().log("Graph model and configurations reset to default settings.", LogLevel::WARNING);
    emit graph_generated(0, 0, "Not Selected");
}

} // namespace abfgrh
