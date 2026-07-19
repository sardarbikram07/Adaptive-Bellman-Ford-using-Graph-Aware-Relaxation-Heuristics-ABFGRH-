#pragma once

#include <string>

namespace abfgrh {

struct AppSettings {
    bool dark_theme = true;
    std::string output_folder = "d:/Desktop/DSAProject/reports";
    std::string dataset_folder = "d:/Desktop/DSAProject/data";
    int benchmark_runs = 30;
};

class ConfigurationManager {
public:
    static ConfigurationManager& instance();

    const AppSettings& settings() const { return m_settings; }
    void set_dark_theme(bool enabled);
    void set_output_folder(const std::string& path);
    void set_dataset_folder(const std::string& path);
    void set_benchmark_runs(int runs);

    bool load_settings();
    bool save_settings();

private:
    ConfigurationManager();
    ~ConfigurationManager() = default;
    ConfigurationManager(const ConfigurationManager&) = delete;
    ConfigurationManager& operator=(const ConfigurationManager&) = delete;

    std::string get_settings_file_path() const;

    AppSettings m_settings;
};

} // namespace abfgrh
