#include "pages/benchmarkpage.hpp"
#include "utils/logger.hpp"
#include "reports/reportgenerator.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QHeaderView>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>

namespace abfgrh {

BenchmarkPage::BenchmarkPage(GraphModel* graph, BenchmarkEngine* engine, QWidget* parent)
    : QWidget(parent), m_graph(graph), m_engine(engine) {
    setup_ui();

    // Wire Engine Signals to Page Slots
    connect(m_engine, &BenchmarkEngine::progress_updated, this, &BenchmarkPage::on_progress_updated);
    connect(m_engine, &BenchmarkEngine::log_message, this, &BenchmarkPage::on_log_message);
    connect(m_engine, &BenchmarkEngine::record_added, this, &BenchmarkPage::on_record_added);
    connect(m_engine, &BenchmarkEngine::benchmark_finished, this, &BenchmarkPage::on_benchmark_finished);
}

void BenchmarkPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(15);

    // Title
    QLabel* title = new QLabel("Execution Benchmark Suite", this);
    title->setObjectName("PageTitle");
    main_layout->addWidget(title);

    // Control bar (Checkboxes, Trials, Run, Stop)
    QGroupBox* settings_group = new QGroupBox("Solver Settings", this);
    QHBoxLayout* settings_layout = new QHBoxLayout(settings_group);
    settings_layout->setContentsMargins(15, 15, 15, 15);
    settings_layout->setSpacing(20);

    m_chk_dijkstra = new QCheckBox("Dijkstra", this);
    m_chk_dijkstra->setChecked(true);
    m_chk_bf = new QCheckBox("Bellman-Ford", this);
    m_chk_bf->setChecked(true);
    m_chk_spfa = new QCheckBox("SPFA", this);
    m_chk_spfa->setChecked(true);
    m_chk_abf = new QCheckBox("Adaptive Bellman-Ford", this);
    m_chk_abf->setChecked(true);

    settings_layout->addWidget(m_chk_dijkstra);
    settings_layout->addWidget(m_chk_bf);
    settings_layout->addWidget(m_chk_spfa);
    settings_layout->addWidget(m_chk_abf);

    settings_layout->addSpacing(20);

    QLabel* lbl_trials = new QLabel("Trials:", this);
    m_spn_trials = new QSpinBox(this);
    m_spn_trials->setRange(1, 100);
    m_spn_trials->setValue(30);
    m_spn_trials->setFixedWidth(70);

    settings_layout->addWidget(lbl_trials);
    settings_layout->addWidget(m_spn_trials);
    settings_layout->addStretch();

    m_btn_run = new QPushButton("RUN BENCHMARK", this);
    m_btn_run->setObjectName("RunButton");
    m_btn_run->setFixedWidth(150);
    
    m_btn_stop = new QPushButton("STOP", this);
    m_btn_stop->setObjectName("StopButton");
    m_btn_stop->setFixedWidth(100);
    m_btn_stop->setEnabled(false);

    settings_layout->addWidget(m_btn_run);
    settings_layout->addWidget(m_btn_stop);

    main_layout->addWidget(settings_group);

    // Progress Bar
    m_progress = new QProgressBar(this);
    m_progress->setValue(0);
    m_progress->setTextVisible(true);
    m_progress->setFixedHeight(22);
    main_layout->addWidget(m_progress);

    // Main Grid Area
    QHBoxLayout* body_layout = new QHBoxLayout();
    
    // Left: Live Terminal Console Log
    QGroupBox* log_group = new QGroupBox("Console Log Output", this);
    QVBoxLayout* log_layout = new QVBoxLayout(log_group);
    log_layout->setContentsMargins(10, 15, 10, 10);

    m_txt_log = new QTextEdit(this);
    m_txt_log->setReadOnly(true);
    m_txt_log->setStyleSheet("QTextEdit { background-color: #020617; border: 1px solid #334155; "
                             "border-radius: 8px; color: #a7f3d0; font-family: 'Consolas', 'Courier New', monospace; "
                             "font-size: 11px; padding: 10px; }");
    log_layout->addWidget(m_txt_log);
    body_layout->addWidget(log_group, 2);

    // Right: Results Grid
    QGroupBox* tbl_group = new QGroupBox("Benchmark Metrics Table", this);
    QVBoxLayout* tbl_layout = new QVBoxLayout(tbl_group);
    tbl_layout->setContentsMargins(10, 15, 10, 10);

    m_tbl_results = new QTableWidget(this);
    m_tbl_results->setColumnCount(10);
    m_tbl_results->setHorizontalHeaderLabels({"Algorithm", "Runtime (ms)", "CPU Time (ms)", "Memory (KB)", "Sweeps", "Relaxations", "Queue Ops", "Neg Cycle", "Correctness", "Speedup"});
    m_tbl_results->setAlternatingRowColors(true);
    m_tbl_results->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tbl_results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tbl_layout->addWidget(m_tbl_results, 3);

    // Summary Box
    m_grp_summary = new QGroupBox("Adaptive Bellman-Ford vs Bellman-Ford Summary", this);
    m_grp_summary->setStyleSheet("QGroupBox { border: 1px solid #334155; border-radius: 8px; margin-top: 10px; font-weight: bold; color: #38bdf8; } "
                                 "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px 0 3px; }");
    QGridLayout* summary_layout = new QGridLayout(m_grp_summary);
    summary_layout->setContentsMargins(15, 15, 15, 15);
    summary_layout->setHorizontalSpacing(15);
    summary_layout->setVerticalSpacing(10);

    auto add_summary_label = [&](const QString& label_text, QLabel*& val_lbl, int row, int col) {
        QLabel* title_lbl = new QLabel(label_text, m_grp_summary);
        title_lbl->setStyleSheet("color: #94a3b8; font-weight: bold; font-size: 11px;");
        val_lbl = new QLabel("N/A", m_grp_summary);
        val_lbl->setStyleSheet("color: #f1f5f9; font-weight: bold; font-size: 13px;");
        summary_layout->addWidget(title_lbl, row, col);
        summary_layout->addWidget(val_lbl, row, col + 1);
    };

    add_summary_label("Empirical Speedup:", m_lbl_sum_speedup, 0, 0);
    add_summary_label("Relaxations Reduction:", m_lbl_sum_relax, 0, 2);
    add_summary_label("Sweep Iterations Reduction:", m_lbl_sum_iter, 0, 4);

    add_summary_label("Memory Overhead Diff:", m_lbl_sum_mem, 1, 0);
    add_summary_label("Thread CPU Time Saved:", m_lbl_sum_cpu, 1, 2);
    
    QLabel* status_title = new QLabel("Correctness Check:", m_grp_summary);
    status_title->setStyleSheet("color: #94a3b8; font-weight: bold; font-size: 11px;");
    m_lbl_sum_status = new QLabel("PENDING", m_grp_summary);
    m_lbl_sum_status->setStyleSheet("color: #f59e0b; font-weight: bold; font-size: 13px;");
    summary_layout->addWidget(status_title, 1, 4);
    summary_layout->addWidget(m_lbl_sum_status, 1, 5);

    tbl_layout->addWidget(m_grp_summary, 1);
    body_layout->addWidget(tbl_group, 3);

    main_layout->addLayout(body_layout);

    // Wire Button Events
    connect(m_btn_run, &QPushButton::clicked, this, &BenchmarkPage::on_run_clicked);
    connect(m_btn_stop, &QPushButton::clicked, this, &BenchmarkPage::on_stop_clicked);
}

void BenchmarkPage::on_run_clicked() {
    if (!m_graph || m_graph->vertex_count() == 0) {
        QMessageBox::warning(this, "No Graph Active", "Cannot run benchmark. Please generate or load a graph dataset first.");
        return;
    }

    // Reset UI state
    m_progress->setValue(0);
    m_txt_log->clear();
    m_tbl_results->setRowCount(0);
    m_engine->clear_results();

    m_lbl_sum_speedup->setText("N/A");
    m_lbl_sum_speedup->setStyleSheet("color: #f1f5f9; font-weight: bold; font-size: 13px;");
    m_lbl_sum_relax->setText("N/A");
    m_lbl_sum_iter->setText("N/A");
    m_lbl_sum_mem->setText("N/A");
    m_lbl_sum_cpu->setText("N/A");
    m_lbl_sum_status->setText("PENDING");
    m_lbl_sum_status->setStyleSheet("color: #f59e0b; font-weight: bold; font-size: 13px;");

    m_btn_run->setEnabled(false);
    m_btn_stop->setEnabled(true);
    m_chk_bf->setEnabled(false);
    m_chk_abf->setEnabled(false);
    m_chk_spfa->setEnabled(false);
    m_chk_dijkstra->setEnabled(false);
    m_spn_trials->setEnabled(false);

    // Start benchmark execution on engine
    m_engine->start_benchmark(*m_graph, m_spn_trials->value(), 
                              m_chk_bf->isChecked(), m_chk_abf->isChecked(), 
                              m_chk_spfa->isChecked(), m_chk_dijkstra->isChecked());
}

void BenchmarkPage::on_stop_clicked() {
    m_txt_log->append("<font color='#ef4444'>[SYSTEM] Terminating benchmark execution thread...</font>");
    m_engine->stop_benchmark();
}

void BenchmarkPage::on_progress_updated(int percent) {
    m_progress->setValue(percent);
}

void BenchmarkPage::on_log_message(const QString& message, int level) {
    QString formatted = message;
    if (level == 0) { // Info
        formatted = QString("<font color='#ffffff'>[INFO] %1</font>").arg(message);
    } else if (level == 1) { // Warning/Alert
        formatted = QString("<font color='#fbbf24'>[WARN] %1</font>").arg(message);
    } else if (level == 2) { // Error
        formatted = QString("<font color='#f87171'>[ERROR] %1</font>").arg(message);
    } else if (level == 3) { // Success
        formatted = QString("<font color='#34d399'>[SUCCESS] %1</font>").arg(message);
    }
    m_txt_log->append(formatted);
    emit log_broadcasted(message);
}

void BenchmarkPage::on_record_added(const BenchmarkRecord& record) {
    int row = m_tbl_results->rowCount();
    m_tbl_results->insertRow(row);

    QTableWidgetItem* algo = new QTableWidgetItem(QString::fromStdString(record.algorithm));
    QTableWidgetItem* runtime = new QTableWidgetItem(QString::number(record.runtime_ms, 'f', 4));
    QTableWidgetItem* cpu_time = new QTableWidgetItem(QString::number(record.cpu_time_ms, 'f', 4));
    QTableWidgetItem* memory = new QTableWidgetItem(QString::number(record.memory_kb, 'f', 1));
    QTableWidgetItem* sweeps = new QTableWidgetItem(QString::number(record.iterations));
    QTableWidgetItem* relax = new QTableWidgetItem(QString::number(record.relaxations));
    QTableWidgetItem* queue_ops = new QTableWidgetItem(QString::number(record.queue_ops));
    QTableWidgetItem* cycle = new QTableWidgetItem(record.negative_cycle ? "Yes" : "No");
    QTableWidgetItem* acc = new QTableWidgetItem(QString("%1%").arg(QString::number(record.accuracy, 'f', 1)));
    QTableWidgetItem* speedup = new QTableWidgetItem("1.0x");

    algo->setTextAlignment(Qt::AlignCenter);
    runtime->setTextAlignment(Qt::AlignCenter);
    cpu_time->setTextAlignment(Qt::AlignCenter);
    memory->setTextAlignment(Qt::AlignCenter);
    sweeps->setTextAlignment(Qt::AlignCenter);
    relax->setTextAlignment(Qt::AlignCenter);
    queue_ops->setTextAlignment(Qt::AlignCenter);
    cycle->setTextAlignment(Qt::AlignCenter);
    acc->setTextAlignment(Qt::AlignCenter);
    speedup->setTextAlignment(Qt::AlignCenter);

    // Apply colors based on type
    if (record.algorithm == "Adaptive Bellman-Ford") {
        algo->setForeground(QColor("#38bdf8"));
        speedup->setForeground(QColor("#34d399"));
    }

    m_tbl_results->setItem(row, 0, algo);
    m_tbl_results->setItem(row, 1, runtime);
    m_tbl_results->setItem(row, 2, cpu_time);
    m_tbl_results->setItem(row, 3, memory);
    m_tbl_results->setItem(row, 4, sweeps);
    m_tbl_results->setItem(row, 5, relax);
    m_tbl_results->setItem(row, 6, queue_ops);
    m_tbl_results->setItem(row, 7, cycle);
    m_tbl_results->setItem(row, 8, acc);
    m_tbl_results->setItem(row, 9, speedup);
}

void BenchmarkPage::on_benchmark_finished() {
    m_btn_run->setEnabled(true);
    m_btn_stop->setEnabled(false);
    m_chk_bf->setEnabled(true);
    m_chk_abf->setEnabled(true);
    m_chk_spfa->setEnabled(true);
    m_chk_dijkstra->setEnabled(true);
    m_spn_trials->setEnabled(true);

    m_progress->setValue(100);

    // Find Bellman-Ford and Adaptive Bellman-Ford records
    const BenchmarkRecord* bf_rec = nullptr;
    const BenchmarkRecord* abf_rec = nullptr;

    for (const auto& r : m_engine->results()) {
        if (r.algorithm == "Bellman-Ford") bf_rec = &r;
        if (r.algorithm == "Adaptive Bellman-Ford") abf_rec = &r;
    }

    double ratio = 1.0;
    if (bf_rec && abf_rec) {
        if (abf_rec->runtime_ms > 0) {
            ratio = bf_rec->runtime_ms / abf_rec->runtime_ms;
        }

        // Populate Summary Panel
        m_lbl_sum_speedup->setText(QString("%1x").arg(QString::number(ratio, 'f', 2)));
        if (ratio > 1.0) {
            m_lbl_sum_speedup->setStyleSheet("color: #10b981; font-weight: bold; font-size: 13px;"); // Green
        }

        double relax_red = 0.0;
        if (bf_rec->relaxations > 0) {
            relax_red = 100.0 * (bf_rec->relaxations - abf_rec->relaxations) / bf_rec->relaxations;
        }
        m_lbl_sum_relax->setText(QString("%1%").arg(QString::number(relax_red, 'f', 1)));

        double iter_red = 0.0;
        if (bf_rec->iterations > 0) {
            iter_red = 100.0 * (bf_rec->iterations - abf_rec->iterations) / bf_rec->iterations;
        }
        m_lbl_sum_iter->setText(QString("%1%").arg(QString::number(iter_red, 'f', 1)));

        double mem_diff = abf_rec->memory_kb - bf_rec->memory_kb;
        QString mem_sign = (mem_diff >= 0) ? "+" : "";
        m_lbl_sum_mem->setText(QString("%1%2 KB").arg(mem_sign).arg(QString::number(mem_diff, 'f', 1)));

        double cpu_diff = abf_rec->cpu_time_ms - bf_rec->cpu_time_ms;
        QString cpu_sign = (cpu_diff >= 0) ? "+" : "";
        m_lbl_sum_cpu->setText(QString("%1%2 ms").arg(cpu_sign).arg(QString::number(cpu_diff, 'f', 4)));

        if (abf_rec->accuracy >= 100.0) {
            m_lbl_sum_status->setText("PASS");
            m_lbl_sum_status->setStyleSheet("color: #10b981; font-weight: bold; font-size: 13px;");
        } else {
            m_lbl_sum_status->setText("FAIL");
            m_lbl_sum_status->setStyleSheet("color: #f43f5e; font-weight: bold; font-size: 13px;");
        }
    }

    // Populate Speedups in Table
    for (int i = 0; i < m_tbl_results->rowCount(); ++i) {
        QString name = m_tbl_results->item(i, 0)->text();
        if (name == "Adaptive Bellman-Ford" && ratio > 1.0) {
            m_tbl_results->item(i, 9)->setText(QString("%1x").arg(QString::number(ratio, 'f', 1)));
        } else if (name == "Dijkstra" && abf_rec) {
            double dijk_time = m_tbl_results->item(i, 1)->text().toDouble();
            if (dijk_time > 0 && abf_rec->runtime_ms > 0) {
                double dijk_ratio = dijk_time / abf_rec->runtime_ms;
                m_tbl_results->item(i, 9)->setText(QString("%1x").arg(QString::number(dijk_ratio, 'f', 1)));
            }
        }
    }

    // Automatically export CSV
    if (ReportGenerator::export_csv("benchmark_results.csv", m_engine->results())) {
        m_txt_log->append("<font color='#34d399'>[SYSTEM] Automatically exported CSV results to benchmark_results.csv</font>");
    } else {
        m_txt_log->append("<font color='#f87171'>[SYSTEM] Failed to automatically export CSV results.</font>");
    }

    // Automatically export JSON
    if (ReportGenerator::export_json("benchmark_results.json", m_engine->results())) {
        m_txt_log->append("<font color='#34d399'>[SYSTEM] Automatically exported JSON results to benchmark_results.json</font>");
    } else {
        m_txt_log->append("<font color='#f87171'>[SYSTEM] Failed to automatically export JSON results.</font>");
    }

    // Automatically export Benchmark Logs
    QFile log_file("benchmark_log.txt");
    if (log_file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&log_file);
        out << m_txt_log->toPlainText();
        m_txt_log->append("<font color='#34d399'>[SYSTEM] Automatically exported console logs to benchmark_log.txt</font>");
    } else {
        m_txt_log->append("<font color='#f87171'>[SYSTEM] Failed to automatically export console logs.</font>");
    }

    emit stats_updated(ratio);
}

} // namespace abfgrh
