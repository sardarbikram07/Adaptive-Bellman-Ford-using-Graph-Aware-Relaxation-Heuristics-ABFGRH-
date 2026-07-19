#pragma once

#include <QWidget>
#include <QLabel>
#include <QListWidget>

namespace abfgrh {

class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(QWidget* parent = nullptr);

    void update_stats(int vertices, int edges, const QString& type, double max_speedup);

public slots:
    void append_log(const QString& text);

private:
    void setup_ui();

    QLabel* m_lbl_vertices;
    QLabel* m_lbl_edges;
    QLabel* m_lbl_graph_type;
    QLabel* m_lbl_speedup;
    QListWidget* m_lst_activity;
};

} // namespace abfgrh
