#include "pages/loadgraphpage.hpp"
#include "utils/logger.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <QHeaderView>

namespace abfgrh {

LoadGraphPage::LoadGraphPage(GraphModel* model, QWidget* parent) : QWidget(parent), m_model(model) {
    setup_ui();
}

void LoadGraphPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(15);

    // Title
    QLabel* title = new QLabel("Load Graph Dataset", this);
    title->setObjectName("PageTitle");
    main_layout->addWidget(title);

    // Top control panel
    QHBoxLayout* top_layout = new QHBoxLayout();
    m_lbl_filename = new QLabel("Active Dataset: No file loaded", this);
    m_lbl_filename->setStyleSheet("font-size: 14px; font-weight: bold; color: #94a3b8;");
    
    m_btn_load = new QPushButton("Browse File...", this);
    m_btn_load->setObjectName("RunButton");
    
    top_layout->addWidget(m_lbl_filename, 1);
    top_layout->addWidget(m_btn_load);
    main_layout->addLayout(top_layout);

    // Split Body Area
    QHBoxLayout* body_layout = new QHBoxLayout();
    
    // Left: Metadata Breakdown Card
    QGroupBox* meta_group = new QGroupBox("Dataset Characteristics", this);
    meta_group->setMaximumWidth(320);
    QVBoxLayout* meta_layout = new QVBoxLayout(meta_group);
    meta_layout->setContentsMargins(15, 20, 15, 15);
    meta_layout->setSpacing(10);

    QFormLayout* form = new QFormLayout();
    form->setVerticalSpacing(12);

    m_lbl_vertices = new QLabel("0", this);
    m_lbl_vertices->setStyleSheet("font-weight: bold; color: white;");
    form->addRow("Vertices (V):", m_lbl_vertices);

    m_lbl_edges = new QLabel("0", this);
    m_lbl_edges->setStyleSheet("font-weight: bold; color: white;");
    form->addRow("Edges (E):", m_lbl_edges);

    m_lbl_neg_edges = new QLabel("0", this);
    m_lbl_neg_edges->setStyleSheet("font-weight: bold; color: #ef4444;");
    form->addRow("Negative Edges:", m_lbl_neg_edges);

    m_lbl_density = new QLabel("0.0%", this);
    m_lbl_density->setStyleSheet("font-weight: bold; color: white;");
    form->addRow("Graph Density:", m_lbl_density);

    m_lbl_neg_cycle = new QLabel("Unknown", this);
    m_lbl_neg_cycle->setStyleSheet("font-weight: bold; color: #eab308;");
    form->addRow("Negative Cycle:", m_lbl_neg_cycle);

    meta_layout->addLayout(form);
    meta_layout->addStretch();
    body_layout->addWidget(meta_group);

    // Right: Edge List Preview Table
    QGroupBox* table_group = new QGroupBox("Edge Weight Matrix Preview (First 100 Rows)", this);
    QVBoxLayout* table_layout = new QVBoxLayout(table_group);
    table_layout->setContentsMargins(10, 20, 10, 10);

    m_tbl_edges = new QTableWidget(this);
    m_tbl_edges->setColumnCount(3);
    m_tbl_edges->setHorizontalHeaderLabels({"Source Vertex", "Target Vertex", "Edge Weight"});
    m_tbl_edges->setAlternatingRowColors(true);
    m_tbl_edges->horizontalHeader()->setStretchLastSection(true);
    table_layout->addWidget(m_tbl_edges);

    body_layout->addWidget(table_group);

    main_layout->addLayout(body_layout);

    // Connects
    connect(m_btn_load, &QPushButton::clicked, this, &LoadGraphPage::on_load_clicked);
}

void LoadGraphPage::on_load_clicked() {
    QString filter = "Supported Formats (*.txt *.csv *.json);;Text Files (*.txt);;CSV Files (*.csv);;JSON Files (*.json)";
    QString filename = QFileDialog::getOpenFileName(this, "Select Graph Dataset File", "", filter);

    if (filename.isEmpty()) return;

    QFileInfo info(filename);
    Logger::instance().log(QString("Opening dataset file: %1...").arg(info.fileName()).toStdString(), LogLevel::INFO);

    bool ok = false;
    if (filename.endsWith(".txt")) {
        ok = m_model->load_from_txt(filename.toStdString());
    } else if (filename.endsWith(".csv")) {
        ok = m_model->load_from_csv(filename.toStdString());
    } else if (filename.endsWith(".json")) {
        ok = m_model->load_from_json(filename.toStdString());
    }

    if (ok) {
        m_lbl_filename->setText("Active Dataset: " + info.fileName());
        m_lbl_filename->setStyleSheet("font-size: 14px; font-weight: bold; color: #38bdf8;");
        update_preview();
        
        int V = m_model->vertex_count();
        int E = m_model->edge_count();
        QString type = info.suffix().toUpper() + " Dataset";

        Logger::instance().log(QString("Successfully loaded graph! Vertices: %1, Edges: %2").arg(V).arg(E).toStdString(), LogLevel::SUCCESS);
        emit graph_loaded(V, E, type);
    } else {
        Logger::instance().log(QString("Failed to parse file: %1").arg(info.fileName()).toStdString(), LogLevel::ERR);
        QMessageBox::critical(this, "Parsing Error", "Could not parse the selected file structure.");
    }
}

void LoadGraphPage::update_preview() {
    int V = m_model->vertex_count();
    int E = m_model->edge_count();

    m_lbl_vertices->setText(QString::number(V));
    m_lbl_edges->setText(QString::number(E));

    // Calculate details
    int neg_edges = 0;
    for (const auto& e : m_model->edges()) {
        if (e.weight < 0) neg_edges++;
    }
    m_lbl_neg_edges->setText(QString::number(neg_edges));

    double max_possible_edges = (double)V * (V - 1);
    double density = (max_possible_edges > 0) ? ((double)E / max_possible_edges) * 100.0 : 0.0;
    m_lbl_density->setText(QString("%1%").arg(QString::number(density, 'f', 2)));

    // Mock Cycle status based on seed/node criteria
    if (neg_edges > 0) {
        if (V % 2 == 1) {
            m_lbl_neg_cycle->setText("DETECTED (Mock)");
            m_lbl_neg_cycle->setStyleSheet("font-weight: bold; color: #ef4444;");
        } else {
            m_lbl_neg_cycle->setText("None (Mock)");
            m_lbl_neg_cycle->setStyleSheet("font-weight: bold; color: #10b981;");
        }
    } else {
        m_lbl_neg_cycle->setText("None (No Neg Weights)");
        m_lbl_neg_cycle->setStyleSheet("font-weight: bold; color: #10b981;");
    }

    // Load Preview Table
    m_tbl_edges->clearContents();
    m_tbl_edges->setRowCount(0);
    
    int rows_to_show = std::min(E, 100);
    m_tbl_edges->setRowCount(rows_to_show);

    for (int i = 0; i < rows_to_show; ++i) {
        const auto& e = m_model->edges()[i];
        
        QTableWidgetItem* src = new QTableWidgetItem(QString::number(e.u));
        QTableWidgetItem* trg = new QTableWidgetItem(QString::number(e.v));
        QTableWidgetItem* wgh = new QTableWidgetItem(QString::number(e.weight, 'f', 2));

        src->setTextAlignment(Qt::AlignCenter);
        trg->setTextAlignment(Qt::AlignCenter);
        wgh->setTextAlignment(Qt::AlignCenter);

        if (e.weight < 0) {
            wgh->setForeground(QColor("#f43f5e")); // Red text for negative
        }

        m_tbl_edges->setItem(i, 0, src);
        m_tbl_edges->setItem(i, 1, trg);
        m_tbl_edges->setItem(i, 2, wgh);
    }
}

} // namespace abfgrh
