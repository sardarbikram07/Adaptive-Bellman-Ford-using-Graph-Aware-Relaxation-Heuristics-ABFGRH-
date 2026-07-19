#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <functional>

namespace abfgrh {

enum class LogLevel {
    INFO,
    WARNING,
    ERR,
    SUCCESS
};

class Logger {
public:
    static Logger& instance();

    void log(const std::string& message, LogLevel level = LogLevel::INFO);
    std::vector<std::pair<LogLevel, std::string>> get_logs();
    void clear();

    // Register a callback to be notified when a new log arrives
    void register_callback(std::function<void(LogLevel, const std::string&)> callback);

private:
    Logger() = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::vector<std::pair<LogLevel, std::string>> m_logs;
    std::mutex m_mutex;
    std::vector<std::function<void(LogLevel, const std::string&)>> m_callbacks;
};

} // namespace abfgrh
