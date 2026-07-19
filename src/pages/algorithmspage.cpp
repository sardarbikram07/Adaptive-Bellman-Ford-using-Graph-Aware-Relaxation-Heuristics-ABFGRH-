#include "pages/algorithmspage.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFrame>

namespace abfgrh {

AlgorithmsPage::AlgorithmsPage(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void AlgorithmsPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(20);

    // Title
    QLabel* title = new QLabel("SSSP Solvers & Algorithms", this);
    title->setObjectName("PageTitle");
    main_layout->addWidget(title);

    // Subtitle description
    QLabel* subtitle = new QLabel("Below are the Single-Source Shortest Path (SSSP) solvers registered in the suite. "
                                  "These slots are ready to bind against your compiled C++ library targets.", this);
    subtitle->setStyleSheet("color: #94a3b8; font-size: 13px;");
    main_layout->addWidget(subtitle);

    // Grid Layout for Cards (2x2)
    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(15);

    auto create_algo_card = [this](const QString& name, const QString& overview, const QString& complexity, 
                                   const QString& neg_support, const QString& accent_color) {
        QFrame* card = new QFrame(this);
        card->setObjectName("CardWidget");
        card->setStyleSheet(QString("#CardWidget { border-left: 4px solid %1; background-color: #1e293b; }").arg(accent_color));

        QVBoxLayout* layout = new QVBoxLayout(card);
        layout->setContentsMargins(15, 15, 15, 15);
        layout->setSpacing(8);

        QLabel* lbl_name = new QLabel(name, card);
        lbl_name->setStyleSheet("font-size: 16px; font-weight: bold; color: white;");
        layout->addWidget(lbl_name);

        QLabel* lbl_overview = new QLabel(overview, card);
        lbl_overview->setWordWrap(true);
        lbl_overview->setStyleSheet("color: #cbd5e1; font-size: 12px;");
        layout->addWidget(lbl_overview);

        // Parameters List
        QFrame* divider = new QFrame(card);
        divider->setFrameShape(QFrame::HLine);
        divider->setFrameShadow(QFrame::Sunken);
        divider->setStyleSheet("background-color: #334155;");
        layout->addWidget(divider);

        auto add_prop = [&](const QString& key, const QString& val) {
            QHBoxLayout* h_lay = new QHBoxLayout();
            h_lay->setSpacing(5);
            QLabel* k = new QLabel(key, card);
            k->setStyleSheet("color: #94a3b8; font-size: 11px; font-weight: bold;");
            QLabel* v = new QLabel(val, card);
            v->setStyleSheet("color: #f1f5f9; font-size: 11px; font-weight: bold;");
            h_lay->addWidget(k);
            h_lay->addWidget(v);
            h_lay->addStretch();
            layout->addLayout(h_lay);
        };

        add_prop("Complexity:", complexity);
        add_prop("Negative Weights:", neg_support);

        // Implementation Status Badge
        QLabel* badge = new QLabel("Active & Integrated", card);
        badge->setStyleSheet("background-color: #0d9488; color: white; padding: 4px 8px; "
                             "border-radius: 4px; font-size: 11px; font-weight: bold;");
        badge->setAlignment(Qt::AlignCenter);
        badge->setFixedWidth(180);
        
        layout->addSpacing(10);
        layout->addWidget(badge);

        return card;
    };

    QWidget* card_dijk = create_algo_card(
        "Dijkstra Solver",
        "Greedy single-source shortest path solver using a priority queue. Traverses based on minimum weight increments.",
        "O(E + V log V)",
        "No (Guarantees correctness only for positive-weight edges)",
        "#3182ce"
    );

    QWidget* card_bf = create_algo_card(
        "Bellman-Ford Solver",
        "Dynamic programming SSSP solver that runs V-1 outer loops over all edges. Detects negative cycles via final sweep check.",
        "O(VE)",
        "Yes (Full support, flags negative cycles)",
        "#e53e3e"
    );

    QWidget* card_spfa = create_algo_card(
        "SPFA Solver",
        "Shortest Path Faster Algorithm. An queue-optimized variant of Bellman-Ford. Restricts relaxations to updated nodes.",
        "O(E) average, O(VE) worst case",
        "Yes (Full support, checks counter increments)",
        "#dd6b20"
    );

    QWidget* card_abf = create_algo_card(
        "Adaptive Bellman-Ford Solver",
        "Thesis proposal. Incorporates Subtree-Aware Cycle Detection (SAICD) and localized sweep scoping on parent-tree lineages.",
        "O(E) average, O(VE) worst-case",
        "Yes (Detects negative cycles in constant O(1) backtrack time)",
        "#319795"
    );

    grid->addWidget(card_dijk, 0, 0);
    grid->addWidget(card_bf, 0, 1);
    grid->addWidget(card_spfa, 1, 0);
    grid->addWidget(card_abf, 1, 1);

    main_layout->addLayout(grid);
    main_layout->addStretch();
}

} // namespace abfgrh
