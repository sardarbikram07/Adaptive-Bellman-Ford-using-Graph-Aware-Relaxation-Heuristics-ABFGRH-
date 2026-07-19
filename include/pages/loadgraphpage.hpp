#pragma once

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include <QPushButton>
#include "graph/graphmodel.hpp"

namespace abfgrh {

class LoadGraphPage : public QWidget {
    Q_OBJECT

public:
    explicit LoadGraphPage(GraphModel* model, QWidget* parent = nullptr);

signals:
    void graph_loaded(int vertices, int edges, const QString& type);

private slots:
    void on_load_clicked();

private:
    void setup_ui();
    void update_preview();

    GraphModel* m_model;

    QLabel* m_lbl_filename;
    QLabel* m_lbl_vertices;
    QLabel* m_lbl_edges;
    QLabel* m_lbl_neg_edges;
    QLabel* m_lbl_density;
    QLabel* m_lbl_neg_cycle;

    QTableWidget* m_tbl_edges;
    QPushButton* m_btn_load;
};

} // namespace abfgrh
