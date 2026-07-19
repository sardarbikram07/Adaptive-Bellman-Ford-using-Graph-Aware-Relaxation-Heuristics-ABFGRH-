#include "utils/logger.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>

namespace abfgrh {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::log(const std::string& message, LogLevel level) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // Format timestamp
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t_now), "%H:%M:%S") 
       << '.' << std::setfill('0') << std::setw(3) << ms.count();
    std::string timestamp = ss.str();

    std::string prefix;
    switch (level) {
        case LogLevel::INFO:    prefix = "[INFO]"; break;
        case LogLevel::WARNING: prefix = "[WARN]"; break;
        case LogLevel::ERR:     prefix = "[ERROR]"; break;
        case LogLevel::SUCCESS: prefix = "[SUCCESS]"; break;
    }

    std::string formatted = timestamp + " " + prefix + " " + message;
    m_logs.push_back({level, formatted});

    // Output to stdout for console debugging
    std::cout << formatted << std::endl;

    // Trigger callbacks
    for (const auto& cb : m_callbacks) {
        if (cb) {
            cb(level, formatted);
        }
    }
}

std::vector<std::pair<LogLevel, std::string>> Logger::get_logs() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_logs;
}

void Logger::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_logs.clear();
}

void Logger::register_callback(std::function<void(LogLevel, const std::string&)> callback) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_callbacks.push_back(callback);
}

} // namespace abfgrh
