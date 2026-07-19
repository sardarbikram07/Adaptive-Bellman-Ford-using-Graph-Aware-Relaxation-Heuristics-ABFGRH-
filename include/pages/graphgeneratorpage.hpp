#pragma once

#include <QWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include "graph/graphmodel.hpp"

namespace abfgrh {

class GraphPreviewCanvas : public QWidget {
    Q_OBJECT

public:
    explicit GraphPreviewCanvas(QWidget* parent = nullptr);
    void set_graph(const GraphModel* graph);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const GraphModel* m_graph = nullptr;
};

class GraphGeneratorPage : public QWidget {
    Q_OBJECT

public:
    explicit GraphGeneratorPage(GraphModel* model, QWidget* parent = nullptr);

signals:
    void graph_generated(int vertices, int edges, const QString& type);

private slots:
    void on_generate_clicked();
    void on_preview_clicked();
    void on_save_clicked();
    void on_reset_clicked();
    void on_topology_changed(int index);

private:
    void setup_ui();

    GraphModel* m_model;
    
    QComboBox* m_cmb_topology;
    QSpinBox* m_spn_vertices;
    QSpinBox* m_spn_edges;
    QSpinBox* m_spn_seed;
    QSpinBox* m_spn_neg_pct;

    QPushButton* m_btn_generate;
    QPushButton* m_btn_preview;
    QPushButton* m_btn_save;
    QPushButton* m_btn_reset;

    GraphPreviewCanvas* m_canvas;
};

} // namespace abfgrh
