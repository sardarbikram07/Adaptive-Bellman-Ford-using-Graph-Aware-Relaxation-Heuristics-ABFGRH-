#pragma once

#include <QWidget>
#include <QCheckBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>

namespace abfgrh {

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(QWidget* parent = nullptr);

signals:
    void theme_changed(bool dark_theme);

private slots:
    void on_browse_output();
    void on_browse_dataset();
    void on_save_clicked();

private:
    void setup_ui();
    void load_current_settings();

    QCheckBox* m_chk_theme;
    QLineEdit* m_txt_output_dir;
    QLineEdit* m_txt_dataset_dir;
    QSpinBox* m_spn_runs;
    QPushButton* m_btn_save;
};

} // namespace abfgrh
