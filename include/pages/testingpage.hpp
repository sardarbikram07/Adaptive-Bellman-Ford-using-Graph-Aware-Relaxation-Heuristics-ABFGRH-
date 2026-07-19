#pragma once

#include <QWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QGroupBox>
#include <QThread>

namespace abfgrh {

class TestingPage : public QWidget {
    Q_OBJECT

public:
    explicit TestingPage(QWidget* parent = nullptr);
    ~TestingPage();

private slots:
    void on_run_clicked();
    void on_clear_clicked();

private:
    void setup_ui();
    void log_message(const QString& msg, const QString& color = "#f1f5f9");
    void update_test_row(int row, const QString& topology, const QString& properties,
                        const QString& cycle_status, const QString& match_status, bool pass);
    void set_progress(int percent);
    void set_buttons_enabled(bool enabled);

    // Run verification harness
    void run_verification_suite();

    QPushButton* m_btn_run;
    QPushButton* m_btn_clear;
    QProgressBar* m_progress;
    QTableWidget* m_tbl_results;
    QTextEdit* m_txt_log;

    QThread* m_worker_thread = nullptr;
};

} // namespace abfgrh
