#include "pages/testingpage.hpp"
#include "abfgrh/graph.hpp"
#include "abfgrh/solver.hpp"
#include "abfgrh/metrics.hpp"
#include "abfgrh/common.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QMetaObject>
#include <chrono>
#include <cmath>
#include <vector>
#include <string>

namespace abfgrh {

TestingPage::TestingPage(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

TestingPage::~TestingPage() {
    if (m_worker_thread) {
        m_worker_thread->quit();
        m_worker_thread->wait();
    }
}

void TestingPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(15);

    // Header Title
    QLabel* title_lbl = new QLabel("SSSP Correctness Verification Suite", this);
    title_lbl->setStyleSheet("font-size: 18px; font-weight: bold; color: #38bdf8;");
    main_layout->addWidget(title_lbl);

    QLabel* desc_lbl = new QLabel(
        "Generate various graph topologies (positive weights, negative weights, negative cycles, "
        "sparse, dense, disconnected) and verify that Bellman-Ford, Adaptive Bellman-Ford (ABF), "
        "and SPFA produce identical shortest-path results and detect negative cycles correctly.",
        this
    );
    desc_lbl->setWordWrap(true);
    desc_lbl->setStyleSheet("color: #94a3b8; font-size: 12px;");
    main_layout->addWidget(desc_lbl);

    // Control Panel
    QGroupBox* ctrl_group = new QGroupBox("Control Center", this);
    ctrl_group->setStyleSheet("QGroupBox { border: 1px solid #334155; border-radius: 8px; margin-top: 5px; font-weight: bold; color: #38bdf8; } "
                              "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px 0 3px; }");
    QHBoxLayout* ctrl_layout = new QHBoxLayout(ctrl_group);
    ctrl_layout->setContentsMargins(15, 20, 15, 15);
    ctrl_layout->setSpacing(15);

    m_btn_run = new QPushButton("RUN AUTOMATED CORRECTNESS SUITE", this);
    m_btn_run->setStyleSheet(
        "QPushButton { background-color: #0284c7; color: white; font-weight: bold; border-radius: 6px; padding: 10px 20px; font-size: 12px; }"
        "QPushButton:hover { background-color: #0369a1; }"
        "QPushButton:disabled { background-color: #1e293b; color: #64748b; }"
    );
    ctrl_layout->addWidget(m_btn_run);

    m_btn_clear = new QPushButton("CLEAR TEST LOGS", this);
    m_btn_clear->setStyleSheet(
        "QPushButton { background-color: #334155; color: #cbd5e1; font-weight: bold; border-radius: 6px; padding: 10px 20px; font-size: 12px; }"
        "QPushButton:hover { background-color: #475569; }"
        "QPushButton:disabled { background-color: #1e293b; color: #64748b; }"
    );
    ctrl_layout->addWidget(m_btn_clear);

    m_progress = new QProgressBar(this);
    m_progress->setValue(0);
    m_progress->setTextVisible(true);
    m_progress->setStyleSheet(
        "QProgressBar { border: 1px solid #334155; border-radius: 6px; background-color: #0f172a; text-align: center; color: #cbd5e1; font-weight: bold; }"
        "QProgressBar::chunk { background-color: #0ea5e9; border-radius: 5px; }"
    );
    ctrl_layout->addWidget(m_progress, 1);

    main_layout->addWidget(ctrl_group);

    // Main split panel: Table and Log Console
    QHBoxLayout* content_layout = new QHBoxLayout();
    content_layout->setSpacing(15);

    // Left Table Widget
    QGroupBox* table_group = new QGroupBox("Test Execution Matrix", this);
    table_group->setStyleSheet("QGroupBox { border: 1px solid #334155; border-radius: 8px; margin-top: 5px; font-weight: bold; color: #38bdf8; } "
                               "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px 0 3px; }");
    QVBoxLayout* table_inner = new QVBoxLayout(table_group);
    table_inner->setContentsMargins(10, 15, 10, 10);

    m_tbl_results = new QTableWidget(this);
    m_tbl_results->setColumnCount(6);
    m_tbl_results->setHorizontalHeaderLabels({"Test ID", "Graph Topology", "Properties", "Negative Cycle", "Solvers Match", "Result"});
    m_tbl_results->setAlternatingRowColors(true);
    m_tbl_results->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tbl_results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tbl_results->setStyleSheet(
        "QTableWidget { background-color: #0f172a; gridline-color: #1e293b; border: 1px solid #334155; color: #f1f5f9; border-radius: 6px; }"
        "QHeaderView::section { background-color: #1e293b; color: #94a3b8; font-weight: bold; border: 1px solid #334155; padding: 4px; }"
        "QTableWidget::item { padding: 5px; }"
    );
    table_inner->addWidget(m_tbl_results);
    content_layout->addWidget(table_group, 3);

    // Right Log Console
    QGroupBox* log_group = new QGroupBox("Detailed Verification Logs", this);
    log_group->setStyleSheet("QGroupBox { border: 1px solid #334155; border-radius: 8px; margin-top: 5px; font-weight: bold; color: #38bdf8; } "
                             "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px 0 3px; }");
    QVBoxLayout* log_inner = new QVBoxLayout(log_group);
    log_inner->setContentsMargins(10, 15, 10, 10);

    m_txt_log = new QTextEdit(this);
    m_txt_log->setReadOnly(true);
    m_txt_log->setStyleSheet(
        "QTextEdit { background-color: #020617; border: 1px solid #334155; border-radius: 6px; "
        "color: #cbd5e1; font-family: 'Consolas', 'Courier New', monospace; font-size: 11px; padding: 10px; }"
    );
    log_inner->addWidget(m_txt_log);
    content_layout->addWidget(log_group, 2);

    main_layout->addLayout(content_layout, 1);

    // Connect Actions
    connect(m_btn_run, &QPushButton::clicked, this, &TestingPage::on_run_clicked);
    connect(m_btn_clear, &QPushButton::clicked, this, &TestingPage::on_clear_clicked);
}

void TestingPage::on_clear_clicked() {
    m_txt_log->clear();
    m_tbl_results->setRowCount(0);
    m_progress->setValue(0);
}

void TestingPage::on_run_clicked() {
    set_buttons_enabled(false);
    m_progress->setValue(0);
    m_tbl_results->setRowCount(0);
    m_txt_log->clear();

    log_message("[SYSTEM] Starting Correctness Verification Harness on background thread...", "#38bdf8");

    // Launch verification suite in a background QThread
    m_worker_thread = QThread::create([this]() {
        run_verification_suite();
    });

    connect(m_worker_thread, &QThread::finished, this, [this]() {
        log_message("[SYSTEM] Verification sequence completed.", "#34d399");
        set_buttons_enabled(true);
        m_worker_thread->deleteLater();
        m_worker_thread = nullptr;
    });

    m_worker_thread->start();
}

void TestingPage::log_message(const QString& msg, const QString& color) {
    if (QThread::currentThread() != this->thread()) {
        QMetaObject::invokeMethod(this, [this, msg, color]() {
            log_message(msg, color);
        });
        return;
    }
    m_txt_log->append(QString("<font color='%1'>%2</font>").arg(color).arg(msg));
}

void TestingPage::update_test_row(int row, const QString& topology, const QString& properties,
                                  const QString& cycle_status, const QString& match_status, bool pass) {
    if (QThread::currentThread() != this->thread()) {
        QMetaObject::invokeMethod(this, [this, row, topology, properties, cycle_status, match_status, pass]() {
            update_test_row(row, topology, properties, cycle_status, match_status, pass);
        });
        return;
    }

    if (row >= m_tbl_results->rowCount()) {
        m_tbl_results->insertRow(row);
    }

    QTableWidgetItem* id_item = new QTableWidgetItem(QString("#%1").arg(row + 1));
    QTableWidgetItem* topo_item = new QTableWidgetItem(topology);
    QTableWidgetItem* prop_item = new QTableWidgetItem(properties);
    QTableWidgetItem* cycle_item = new QTableWidgetItem(cycle_status);
    QTableWidgetItem* match_item = new QTableWidgetItem(match_status);
    QTableWidgetItem* res_item = new QTableWidgetItem(pass ? "PASS" : "FAIL");

    id_item->setTextAlignment(Qt::AlignCenter);
    topo_item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    prop_item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    cycle_item->setTextAlignment(Qt::AlignCenter);
    match_item->setTextAlignment(Qt::AlignCenter);
    res_item->setTextAlignment(Qt::AlignCenter);

    // Coloring
    if (pass) {
        res_item->setForeground(QColor("#34d399")); // Green
        res_item->setFont(QFont("", -1, QFont::Bold));
    } else {
        res_item->setForeground(QColor("#f87171")); // Red
        res_item->setFont(QFont("", -1, QFont::Bold));
    }

    m_tbl_results->setItem(row, 0, id_item);
    m_tbl_results->setItem(row, 1, topo_item);
    m_tbl_results->setItem(row, 2, prop_item);
    m_tbl_results->setItem(row, 3, cycle_item);
    m_tbl_results->setItem(row, 4, match_item);
    m_tbl_results->setItem(row, 5, res_item);
}

void TestingPage::set_progress(int percent) {
    if (QThread::currentThread() != this->thread()) {
        QMetaObject::invokeMethod(this, [this, percent]() {
            set_progress(percent);
        });
        return;
    }
    m_progress->setValue(percent);
}

void TestingPage::set_buttons_enabled(bool enabled) {
    if (QThread::currentThread() != this->thread()) {
        QMetaObject::invokeMethod(this, [this, enabled]() {
            set_buttons_enabled(enabled);
        });
        return;
    }
    m_btn_run->setEnabled(enabled);
    m_btn_clear->setEnabled(enabled);
}

// Verification Harness Implementation
void TestingPage::run_verification_suite() {
    struct TestCase {
        std::string name;
        std::string properties;
        size_t num_nodes;
        std::vector<std::pair<abfgrh::NodeId, abfgrh::Edge>> edges;
        bool expect_cycle;
        bool test_dijkstra;
    };

    std::vector<TestCase> test_cases;

    // 1. Positive Weights Graph
    test_cases.push_back({
        "Positive Weights",
        "V=9, E=14, Positive only",
        9,
        {
            {0, {1, 4.0}}, {0, {7, 8.0}},
            {1, {2, 8.0}}, {1, {7, 11.0}},
            {2, {3, 7.0}}, {2, {8, 2.0}}, {2, {5, 4.0}},
            {3, {4, 9.0}}, {3, {5, 14.0}},
            {4, {5, 10.0}},
            {5, {6, 2.0}},
            {6, {7, 1.0}}, {6, {8, 6.0}},
            {7, {8, 7.0}}
        },
        false,
        true
    });

    // 2. Negative Weights Graph (no negative cycles)
    test_cases.push_back({
        "Negative Weights",
        "V=5, E=7, DAG with mixed weights",
        5,
        {
            {0, {1, 5.0}}, {0, {2, 4.0}},
            {1, {3, 3.0}}, {1, {4, -2.0}},
            {2, {1, -1.0}}, {2, {3, 2.0}},
            {3, {4, 1.0}}
        },
        false,
        false
    });

    // 3. Negative Cycle Graph
    test_cases.push_back({
        "Negative Cycles",
        "V=5, E=5, Closed negative loop",
        5,
        {
            {0, {1, 5.0}},
            {1, {2, 1.0}},
            {2, {3, 2.0}},
            {3, {1, -5.0}}, // cycle: 1->2->3->1 (sum = -2)
            {3, {4, 3.0}}
        },
        true,
        false
    });

    // 4. Sparse Graph (no cycle)
    std::vector<std::pair<abfgrh::NodeId, abfgrh::Edge>> sparse_edges;
    for (size_t i = 0; i < 49; ++i) {
        sparse_edges.push_back({static_cast<abfgrh::NodeId>(i), {static_cast<abfgrh::NodeId>(i + 1), (i % 2 == 0) ? 6.0 : -3.0}});
    }
    for (size_t i = 0; i < 11; ++i) {
        abfgrh::NodeId u = (i * 3) % 45;
        abfgrh::NodeId v = u + 4;
        sparse_edges.push_back({u, {v, 2.0}});
    }
    test_cases.push_back({
        "Sparse Graph",
        "V=50, E=60, Acyclic sparse DAG",
        50,
        sparse_edges,
        false,
        false
    });

    // 5. Dense Graph (no cycle)
    std::vector<std::pair<abfgrh::NodeId, abfgrh::Edge>> dense_edges;
    for (size_t i = 0; i < 40; ++i) {
        for (size_t j = i + 1; j < 40; ++j) {
            if ((i + j) % 2 == 0 || (i * j) % 3 == 0) {
                double w = ((i - j) % 5 == 0) ? -2.0 : 5.0;
                dense_edges.push_back({static_cast<abfgrh::NodeId>(i), {static_cast<abfgrh::NodeId>(j), w}});
            }
        }
    }
    test_cases.push_back({
        "Dense Graph",
        "V=40, E=312, Acyclic dense DAG",
        40,
        dense_edges,
        false,
        false
    });

    // 6. Disconnected Graph
    test_cases.push_back({
        "Disconnected Graph",
        "V=10, E=9, Unreachable components",
        10,
        {
            // Component A (reachable from 0)
            {0, {1, 4.0}}, {0, {2, 5.0}},
            {1, {3, -1.0}},
            {2, {3, 2.0}},
            {3, {4, 3.0}},
            // Component B (unreachable from 0)
            {5, {6, 2.0}},
            {6, {7, -3.0}},
            {7, {8, 4.0}},
            {8, {9, 1.0}}
        },
        false,
        false
    });

    int total = test_cases.size();

    // Loop over cases
    for (int t = 0; t < total; ++t) {
        const auto& tc = test_cases[t];
        log_message(QString("--------------------------------------------------"));
        log_message(QString("[TEST #%1] Running verification: %2").arg(t + 1).arg(QString::fromStdString(tc.name)), "#38bdf8");
        log_message(QString("  Properties: %1").arg(QString::fromStdString(tc.properties)));

        // Build Graph
        abfgrh::Graph g(tc.num_nodes, tc.edges);
        log_message(QString("  Graph built: CSR arrays initialized. V = %1, E = %2").arg(tc.num_nodes).arg(g.get_num_edges()));

        // Instantiate Solvers
        abfgrh::BellmanFordSolver solver_bf;
        abfgrh::ABFGRHSolver solver_abf;
        abfgrh::SPFASolver solver_spfa;
        abfgrh::DijkstraSolver solver_dijkstra;

        abfgrh::MetricsTracker m_bf, m_abf, m_spfa, m_dijk;

        // Run Solvers
        auto bf_res = solver_bf.solve(g, 0, m_bf);
        auto abf_res = solver_abf.solve(g, 0, m_abf);
        auto spfa_res = solver_spfa.solve(g, 0, m_spfa);

        abfgrh::SolverResult dijk_res;
        if (tc.test_dijkstra) {
            dijk_res = solver_dijkstra.solve(g, 0, m_dijk);
        }

        // Verify Negative Cycle status
        bool cycle_ok = (bf_res.has_negative_cycle == tc.expect_cycle) &&
                        (abf_res.has_negative_cycle == tc.expect_cycle) &&
                        (spfa_res.has_negative_cycle == tc.expect_cycle);

        QString cycle_desc = tc.expect_cycle ? "Cycle Expected" : "No Cycle Expected";
        QString cycle_match = "";
        if (cycle_ok) {
            cycle_match = tc.expect_cycle ? "Cycle Detected (OK)" : "No Cycle (OK)";
            log_message("  [CYCLE DETECTION] PASS: All algorithms agreed on cycle status.", "#34d399");
        } else {
            cycle_match = "MISMATCH";
            log_message(QString("  [CYCLE DETECTION] FAIL: Cycle expectation did not match. BF=%1, ABF=%2, SPFA=%3")
                .arg(bf_res.has_negative_cycle).arg(abf_res.has_negative_cycle).arg(spfa_res.has_negative_cycle), "#f87171");
        }

        // Verify Shortest Path Equivalence
        bool match_ok = true;
        std::string mismatch_details = "";

        if (!tc.expect_cycle) {
            // Check that BF, ABF, SPFA produce identical results
            for (size_t i = 0; i < tc.num_nodes; ++i) {
                double d_bf = bf_res.distances[i];
                double d_abf = abf_res.distances[i];
                double d_spfa = spfa_res.distances[i];

                // Check BF vs ABF
                if (d_bf == abfgrh::INF || d_abf == abfgrh::INF) {
                    if (d_bf != d_abf) {
                        match_ok = false;
                        mismatch_details += QString("Node %1: BF=%2, ABF=%3. ").arg(i).arg(d_bf).arg(d_abf).toStdString();
                    }
                } else if (std::abs(d_bf - d_abf) > 1e-6) {
                    match_ok = false;
                    mismatch_details += QString("Node %1: BF=%2, ABF=%3. ").arg(i).arg(d_bf).arg(d_abf).toStdString();
                }

                // Check BF vs SPFA
                if (d_bf == abfgrh::INF || d_spfa == abfgrh::INF) {
                    if (d_bf != d_spfa) {
                        match_ok = false;
                        mismatch_details += QString("Node %1: BF=%2, SPFA=%3. ").arg(i).arg(d_bf).arg(d_spfa).toStdString();
                    }
                } else if (std::abs(d_bf - d_spfa) > 1e-6) {
                    match_ok = false;
                    mismatch_details += QString("Node %1: BF=%2, SPFA=%3. ").arg(i).arg(d_bf).arg(d_spfa).toStdString();
                }

                // If Dijkstra tested, check against it too
                if (tc.test_dijkstra) {
                    double d_dijk = dijk_res.distances[i];
                    if (d_bf == abfgrh::INF || d_dijk == abfgrh::INF) {
                        if (d_bf != d_dijk) {
                            match_ok = false;
                            mismatch_details += QString("Node %1: BF=%2, Dijkstra=%3. ").arg(i).arg(d_bf).arg(d_dijk).toStdString();
                        }
                    } else if (std::abs(d_bf - d_dijk) > 1e-6) {
                        match_ok = false;
                        mismatch_details += QString("Node %1: BF=%2, Dijkstra=%3. ").arg(i).arg(d_bf).arg(d_dijk).toStdString();
                    }
                }
            }
        }

        QString path_match = "";
        if (tc.expect_cycle) {
            path_match = "N/A (Cyclic)";
        } else if (match_ok) {
            path_match = "Identical (OK)";
            log_message("  [EQUIVALENCE] PASS: All SSSP solvers returned identical shortest path distances.", "#34d399");
        } else {
            path_match = "MISMATCH";
            log_message(QString("  [EQUIVALENCE] FAIL: Shortest paths differed. Details: %1").arg(QString::fromStdString(mismatch_details)), "#f87171");
        }

        // Print distance tables for verification inspection
        if (!tc.expect_cycle && tc.num_nodes <= 12) {
            log_message("  [Distance Array Dump]:");
            QString bf_row = "    Bellman-Ford: [";
            QString abf_row = "    Adaptive BF : [";
            QString spfa_row = "    SPFA        : [";
            QString dijk_row = "    Dijkstra    : [";
            for (size_t i = 0; i < tc.num_nodes; ++i) {
                auto fmt_d = [](double d) { return (d == abfgrh::INF) ? "INF" : QString::number(d, 'f', 1); };
                bf_row += fmt_d(bf_res.distances[i]) + (i == tc.num_nodes - 1 ? "" : ", ");
                abf_row += fmt_d(abf_res.distances[i]) + (i == tc.num_nodes - 1 ? "" : ", ");
                spfa_row += fmt_d(spfa_res.distances[i]) + (i == tc.num_nodes - 1 ? "" : ", ");
                if (tc.test_dijkstra) {
                    dijk_row += fmt_d(dijk_res.distances[i]) + (i == tc.num_nodes - 1 ? "" : ", ");
                }
            }
            log_message(bf_row + "]");
            log_message(abf_row + "]");
            log_message(spfa_row + "]");
            if (tc.test_dijkstra) {
                log_message(dijk_row + "]");
            }
        }

        // Summary result
        bool final_pass = cycle_ok && (tc.expect_cycle || match_ok);
        log_message(QString("  [RESULT] Verification status: %1").arg(final_pass ? "SUCCESS" : "FAILED"), final_pass ? "#34d399" : "#f87171");

        // Update Matrix row
        update_test_row(t, QString::fromStdString(tc.name), QString::fromStdString(tc.properties),
                        cycle_match, path_match, final_pass);

        set_progress(((t + 1) * 100) / total);
        QThread::msleep(150); // Small pause for visual effect
    }
}

} // namespace abfgrh
