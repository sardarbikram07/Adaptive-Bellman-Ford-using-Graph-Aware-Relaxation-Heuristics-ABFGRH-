#include "pages/dashboardpage.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFrame>

namespace abfgrh {

DashboardPage::DashboardPage(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void DashboardPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(20);

    // Title
    QLabel* title = new QLabel("System Dashboard", this);
    title->setObjectName("PageTitle");
    main_layout->addWidget(title);

    // Quick Stats Cards Grid
    QGridLayout* card_grid = new QGridLayout();
    card_grid->setSpacing(15);

    auto create_card = [this](const QString& title, const QString& init_value, QWidget*& container, QLabel*& val_label, const QString& accent_color) {
        QFrame* card = new QFrame(this);
        card->setObjectName("CardWidget");
        card->setStyleSheet(QString("#CardWidget { border-left: 4px solid %1; }").arg(accent_color));

        QVBoxLayout* lay = new QVBoxLayout(card);
        lay->setContentsMargins(15, 12, 15, 12);
        lay->setSpacing(5);

        QLabel* lbl_title = new QLabel(title, card);
        lbl_title->setObjectName("CardTitle");
        
        val_label = new QLabel(init_value, card);
        val_label->setObjectName("CardValue");

        lay->addWidget(lbl_title);
        lay->addWidget(val_label);
        
        container = card;
    };

    QWidget* card1 = nullptr;
    QWidget* card2 = nullptr;
    QWidget* card3 = nullptr;
    QWidget* card4 = nullptr;

    create_card("ACTIVE NODES", "0 Vertices", card1, m_lbl_vertices, "#0ea5e9"); // Sky
    create_card("ACTIVE EDGES", "0 Edges", card2, m_lbl_edges, "#a855f7"); // Purple
    create_card("TOPOLOGY", "Not Selected", card3, m_lbl_graph_type, "#eab308"); // Yellow
    create_card("EMPIRICAL SPEEDUP", "N/A", card4, m_lbl_speedup, "#0d9488"); // Teal

    card_grid->addWidget(card1, 0, 0);
    card_grid->addWidget(card2, 0, 1);
    card_grid->addWidget(card3, 0, 2);
    card_grid->addWidget(card4, 0, 3);

    main_layout->addLayout(card_grid);

    // Recent Activity Group
    QGroupBox* activity_group = new QGroupBox("Active Benchmark Activity Stream", this);
    QVBoxLayout* activity_layout = new QVBoxLayout(activity_group);
    activity_layout->setContentsMargins(15, 20, 15, 15);

    m_lst_activity = new QListWidget(this);
    m_lst_activity->setAlternatingRowColors(true);
    activity_layout->addWidget(m_lst_activity);

    main_layout->addWidget(activity_group, 1); // Stretch to fill bottom space
}

void DashboardPage::update_stats(int vertices, int edges, const QString& type, double max_speedup) {
    m_lbl_vertices->setText(QString("%1 Vertices").arg(vertices));
    m_lbl_edges->setText(QString("%1 Edges").arg(edges));
    m_lbl_graph_type->setText(type);
    if (max_speedup > 0) {
        m_lbl_speedup->setText(QString("%1x").arg(QString::number(max_speedup, 'f', 1)));
    } else {
        m_lbl_speedup->setText("N/A");
    }
}

void DashboardPage::append_log(const QString& text) {
    m_lst_activity->insertItem(0, text);
    if (m_lst_activity->count() > 100) {
        delete m_lst_activity->takeItem(m_lst_activity->count() - 1);
    }
}

} // namespace abfgrh
