#include "utils/configurationmanager.hpp"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDir>
#include <QStandardPaths>

namespace abfgrh {

ConfigurationManager& ConfigurationManager::instance() {
    static ConfigurationManager inst;
    return inst;
}

ConfigurationManager::ConfigurationManager() {
    load_settings();
}

std::string ConfigurationManager::get_settings_file_path() const {
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    return QDir(configDir).filePath("settings.json").toStdString();
}

bool ConfigurationManager::load_settings() {
    QFile file(QString::fromStdString(get_settings_file_path()));
    if (!file.open(QIODevice::ReadOnly)) {
        // Use defaults if file does not exist
        return false;
    }

    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        return false;
    }

    QJsonObject obj = doc.object();
    if (obj.contains("dark_theme")) {
        m_settings.dark_theme = obj["dark_theme"].toBool();
    }
    if (obj.contains("output_folder")) {
        m_settings.output_folder = obj["output_folder"].toString().toStdString();
    }
    if (obj.contains("dataset_folder")) {
        m_settings.dataset_folder = obj["dataset_folder"].toString().toStdString();
    }
    if (obj.contains("benchmark_runs")) {
        m_settings.benchmark_runs = obj["benchmark_runs"].toInt();
    }

    return true;
}

bool ConfigurationManager::save_settings() {
    QJsonObject obj;
    obj["dark_theme"] = m_settings.dark_theme;
    obj["output_folder"] = QString::fromStdString(m_settings.output_folder);
    obj["dataset_folder"] = QString::fromStdString(m_settings.dataset_folder);
    obj["benchmark_runs"] = m_settings.benchmark_runs;

    QJsonDocument doc(obj);
    QFile file(QString::fromStdString(get_settings_file_path()));
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    file.write(doc.toJson());
    return true;
}

void ConfigurationManager::set_dark_theme(bool enabled) {
    m_settings.dark_theme = enabled;
    save_settings();
}

void ConfigurationManager::set_output_folder(const std::string& path) {
    m_settings.output_folder = path;
    save_settings();
}

void ConfigurationManager::set_dataset_folder(const std::string& path) {
    m_settings.dataset_folder = path;
    save_settings();
}

void ConfigurationManager::set_benchmark_runs(int runs) {
    m_settings.benchmark_runs = runs;
    save_settings();
}

} // namespace abfgrh
