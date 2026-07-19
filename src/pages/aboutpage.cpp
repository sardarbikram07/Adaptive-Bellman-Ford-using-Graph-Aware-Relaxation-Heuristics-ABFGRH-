#include "pages/aboutpage.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>

namespace abfgrh {

AboutPage::AboutPage(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void AboutPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(40, 40, 40, 40);
    main_layout->setSpacing(20);

    // Center layout wrapper
    QHBoxLayout* center_wrap = new QHBoxLayout();
    center_wrap->addStretch();
    
    QFrame* panel = new QFrame(this);
    panel->setObjectName("CardWidget");
    panel->setStyleSheet("#CardWidget { background-color: #1e293b; border: 1px solid #334155; border-radius: 12px; }");
    panel->setFixedWidth(550);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(30, 30, 30, 30);
    layout->setSpacing(15);

    // App Logo Title
    QLabel* logo_lbl = new QLabel("ABF", panel);
    logo_lbl->setStyleSheet("font-size: 32px; font-weight: bold; color: #38bdf8; background-color: #0f172a; "
                            "border-radius: 8px; padding: 15px; border: 1px solid #334155;");
    logo_lbl->setAlignment(Qt::AlignCenter);
    logo_lbl->setFixedWidth(100);
    layout->addWidget(logo_lbl, 0, Qt::AlignCenter);

    QLabel* title_lbl = new QLabel("Adaptive Bellman-Ford Benchmark Suite", panel);
    title_lbl->setStyleSheet("font-size: 20px; font-weight: bold; color: white;");
    title_lbl->setAlignment(Qt::AlignCenter);
    layout->addWidget(title_lbl);

    QLabel* version_lbl = new QLabel("Version 1.0.0 (MSVC Build)", panel);
    version_lbl->setStyleSheet("font-size: 12px; color: #94a3b8;");
    version_lbl->setAlignment(Qt::AlignCenter);
    layout->addWidget(version_lbl);

    // Separator line
    QFrame* line = new QFrame(panel);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("background-color: #334155;");
    layout->addWidget(line);

    // Project Info
    QLabel* description = new QLabel(
        "Developed as a complete benchmarking platform for M.Tech thesis research "
        "evaluating the <b>Adaptive Bellman-Ford</b> Single-Source Shortest Path (SSSP) "
        "algorithm.\n\n"
        "This suite demonstrates the empirical performance profiles of <b>Dijkstra</b>, "
        "<b>SPFA</b>, <b>Bellman-Ford</b>, and <b>Adaptive Bellman-Ford</b> on positive and "
        "negative-weight topological networks using Subtree-Aware Cycle Detection (SAICD).",
        panel
    );
    description->setWordWrap(true);
    description->setStyleSheet("color: #cbd5e1; font-size: 13px; line-height: 1.6;");
    layout->addWidget(description);

    // Author
    QLabel* author_lbl = new QLabel("Research Lead: M.Tech Candidate in DSA\nIDE Target: Visual Studio 2022 / CMake", panel);
    author_lbl->setStyleSheet("font-size: 11px; color: #94a3b8;");
    author_lbl->setAlignment(Qt::AlignCenter);
    layout->addWidget(author_lbl);

    // Copyright
    QLabel* copy_lbl = new QLabel("Licensed under the MIT Research License. © 2026. All rights reserved.", panel);
    copy_lbl->setStyleSheet("font-size: 10px; color: #64748b; margin-top: 15px;");
    copy_lbl->setAlignment(Qt::AlignCenter);
    layout->addWidget(copy_lbl);

    center_wrap->addWidget(panel);
    center_wrap->addStretch();

    main_layout->addLayout(center_wrap);
}

} // namespace abfgrh
