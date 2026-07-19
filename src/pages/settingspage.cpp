#include "pages/settingspage.hpp"
#include "utils/configurationmanager.hpp"
#include "utils/logger.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QLabel>

namespace abfgrh {

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent) {
    setup_ui();
    load_current_settings();
}

void SettingsPage::setup_ui() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(20, 20, 20, 20);
    main_layout->setSpacing(20);

    // Title
    QLabel* title = new QLabel("Benchmark settings", this);
    title->setObjectName("PageTitle");
    main_layout->addWidget(title);

    // Group 1: UI Styles
    QGroupBox* ui_group = new QGroupBox("Application Appearance", this);
    QVBoxLayout* ui_layout = new QVBoxLayout(ui_group);
    ui_layout->setContentsMargins(15, 20, 15, 15);
    
    m_chk_theme = new QCheckBox("Enable Premium Dark Theme", this);
    m_chk_theme->setChecked(true);
    ui_layout->addWidget(m_chk_theme);
    main_layout->addWidget(ui_group);

    // Group 2: Paths & Engine Variables
    QGroupBox* path_group = new QGroupBox("Environment & Datasets Configuration", this);
    QVBoxLayout* path_layout = new QVBoxLayout(path_group);
    path_layout->setContentsMargins(15, 20, 15, 15);

    QFormLayout* form = new QFormLayout();
    form->setVerticalSpacing(12);

    // Output dir
    QHBoxLayout* out_lay = new QHBoxLayout();
    m_txt_output_dir = new QLineEdit(this);
    QPushButton* btn_browse_out = new QPushButton("Browse...", this);
    out_lay->addWidget(m_txt_output_dir, 1);
    out_lay->addWidget(btn_browse_out);
    form->addRow("Output Reports Folder:", out_lay);

    // Dataset dir
    QHBoxLayout* data_lay = new QHBoxLayout();
    m_txt_dataset_dir = new QLineEdit(this);
    QPushButton* btn_browse_data = new QPushButton("Browse...", this);
    data_lay->addWidget(m_txt_dataset_dir, 1);
    data_lay->addWidget(btn_browse_data);
    form->addRow("Dataset Suite Folder:", data_lay);

    // Default runs
    m_spn_runs = new QSpinBox(this);
    m_spn_runs->setRange(1, 100);
    m_spn_runs->setValue(30);
    m_spn_runs->setFixedWidth(100);
    form->addRow("Default Trials (N):", m_spn_runs);

    path_layout->addLayout(form);
    main_layout->addWidget(path_group);

    // Action button
    m_btn_save = new QPushButton("Save and Apply Settings", this);
    m_btn_save->setObjectName("RunButton");
    m_btn_save->setFixedWidth(200);
    main_layout->addWidget(m_btn_save);

    main_layout->addStretch();

    // Connects
    connect(btn_browse_out, &QPushButton::clicked, this, &SettingsPage::on_browse_output);
    connect(btn_browse_data, &QPushButton::clicked, this, &SettingsPage::on_browse_dataset);
    connect(m_btn_save, &QPushButton::clicked, this, &SettingsPage::on_save_clicked);
}

void SettingsPage::load_current_settings() {
    const auto& settings = ConfigurationManager::instance().settings();
    m_chk_theme->setChecked(settings.dark_theme);
    m_txt_output_dir->setText(QString::fromStdString(settings.output_folder));
    m_txt_dataset_dir->setText(QString::fromStdString(settings.dataset_folder));
    m_spn_runs->setValue(settings.benchmark_runs);
}

void SettingsPage::on_browse_output() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Output Folder", m_txt_output_dir->text());
    if (!dir.isEmpty()) {
        m_txt_output_dir->setText(dir);
    }
}

void SettingsPage::on_browse_dataset() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Datasets Folder", m_txt_dataset_dir->text());
    if (!dir.isEmpty()) {
        m_txt_dataset_dir->setText(dir);
    }
}

void SettingsPage::on_save_clicked() {
    auto& mgr = ConfigurationManager::instance();
    bool prev_theme = mgr.settings().dark_theme;
    bool new_theme = m_chk_theme->isChecked();

    mgr.set_dark_theme(new_theme);
    mgr.set_output_folder(m_txt_output_dir->text().toStdString());
    mgr.set_dataset_folder(m_txt_dataset_dir->text().toStdString());
    mgr.set_benchmark_runs(m_spn_runs->value());

    Logger::instance().log("Application configurations successfully saved.", LogLevel::SUCCESS);

    if (prev_theme != new_theme) {
        emit theme_changed(new_theme);
    }

    QMessageBox::information(this, "Settings Saved", "Application configurations saved and applied successfully.");
}

} // namespace abfgrh
