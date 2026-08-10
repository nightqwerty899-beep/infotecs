// Logger.cpp - реализация библиотеки логирования. См. Logger.hpp для
// описания публичного интерфейса.

#include "logger/Logger.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace logger {

namespace {

// Приводит строку к верхнему регистру. Вспомогательная функция для
// регистронезависимого разбора уровня важности в fromString().
std::string toUpper(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
                    [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return result;
}

}  // namespace

std::string toString(LogLevel level) {
    switch (level) {
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warning:
            return "WARNING";
        case LogLevel::Error:
            return "ERROR";
    }
    // Сюда попадём, только если в LogLevel добавят новое значение
    // и забудут обновить этот switch.
    return "UNKNOWN";
}

bool fromString(const std::string& text, LogLevel& outLevel) {
    const std::string upperText = toUpper(text);

    if (upperText == "INFO") {
        outLevel = LogLevel::Info;
        return true;
    }
    if (upperText == "WARNING" || upperText == "WARN") {
        outLevel = LogLevel::Warning;
        return true;
    }
    if (upperText == "ERROR" || upperText == "ERR") {
        outLevel = LogLevel::Error;
        return true;
    }
    return false;
}

Logger::Logger(const std::string& filename, LogLevel defaultLevel)
    : filename_(filename), defaultLevel_(defaultLevel) {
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
    // "Уровень по умолчанию" - это текущий пороговый уровень логгера.
    // getDefaultLevel() сама берёт блокировку, поэтому вызываем её
    // ДО захвата mutex_ внутри log(message, level), чтобы избежать
    // повторного (рекурсивного) захвата одного и того же мьютекса.
    log(message, getDefaultLevel());
}

void Logger::log(const std::string& message, LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);

    const bool belowThreshold = level < defaultLevel_;
    if (belowThreshold) {
        return;  // Сообщение не важное - молча отбрасываем.
    }

    file_ << '[' << currentTimestamp() << "] [" << toString(level) << "] " << message << '\n';
    file_.flush();

    if (file_.fail()) {
        throw LoggerError("Logger: ошибка записи в файл журнала '" + filename_ + "'");
    }
}

std::string Logger::currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t nowAsTimeT = std::chrono::system_clock::to_time_t(now);

    std::tm localTime{};
    localtime_r(&nowAsTimeT, &localTime);  // POSIX-версия, потокобезопасна.

    std::ostringstream formatted;
    formatted << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return formatted.str();
}

}  // namespace logger
