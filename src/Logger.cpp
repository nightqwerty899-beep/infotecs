#include "logger/Logger.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace logger {

std::string toString(LogLevel level) {
    switch (level) {
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warning:
            return "WARNING";
        case LogLevel::Error:
            return "ERROR";
    }
    return "UNKNOWN";
}

bool fromString(const std::string& text, LogLevel& outLevel) {
    std::string upper = text;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                    [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    if (upper == "INFO") {
        outLevel = LogLevel::Info;
        return true;
    }
    if (upper == "WARNING" || upper == "WARN") {
        outLevel = LogLevel::Warning;
        return true;
    }
    if (upper == "ERROR" || upper == "ERR") {
        outLevel = LogLevel::Error;
        return true;
    }
    return false;
}

Logger::Logger(const std::string& filename, LogLevel defaultLevel)
    : filename_(filename), defaultLevel_(defaultLevel) {
    // Открываем в режиме дозаписи, чтобы не терять предыдущие записи журнала.
    file_.open(filename_, std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        throw LoggerError("Logger: не удалось открыть файл журнала '" + filename_ + "'");
    }
}

Logger::~Logger() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_.is_open()) {
        file_.close();
    }
}

void Logger::setDefaultLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    defaultLevel_ = level;
}

LogLevel Logger::getDefaultLevel() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return defaultLevel_;
}

void Logger::log(const std::string& message) {
    // Уровень "по умолчанию" - берём текущий пороговый уровень.
    log(message, getDefaultLevel());
}

void Logger::log(const std::string& message, LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (level < defaultLevel_) {
        return;  // Сообщение ниже порога важности - не пишем.
    }

    file_ << '[' << currentTimestamp() << "] [" << toString(level) << "] " << message << '\n';
    file_.flush();

    if (file_.fail()) {
        throw LoggerError("Logger: ошибка записи в файл журнала '" + filename_ + "'");
    }
}

std::string Logger::currentTimestamp() {
    using namespace std::chrono;

    const auto now = system_clock::now();
    const std::time_t t = system_clock::to_time_t(now);
    std::tm tmBuf{};
    localtime_r(&t, &tmBuf);

    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

}  // namespace logger
