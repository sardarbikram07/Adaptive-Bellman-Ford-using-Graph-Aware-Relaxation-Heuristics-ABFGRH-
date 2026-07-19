#pragma once

#include <QWidget>
#include <QPushButton>
#include "benchmark/benchmarkengine.hpp"

namespace abfgrh {

class ReportsPage : public QWidget {
    Q_OBJECT

public:
    explicit ReportsPage(BenchmarkEngine* engine, QWidget* parent = nullptr);

private slots:
    void on_export_csv();
    void on_export_json();
    void on_export_summary_pdf();
    void on_export_thesis_pdf();

private:
    void setup_ui();

    BenchmarkEngine* m_engine;

    QPushButton* m_btn_csv;
    QPushButton* m_btn_json;
    QPushButton* m_btn_pdf_summary;
    QPushButton* m_btn_pdf_thesis;
};

} // namespace abfgrh
