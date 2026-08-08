#pragma once

#include <fstream>
#include <mutex>
#include <stdexcept>
#include <string>

namespace logger {

// Три уровня важности сообщений.
enum class LogLevel : int {
    Info = 0,
    Warning = 1,
    Error = 2
};

// Преобразование уровня важности в строку и обратно.
// Используется как самой библиотекой (формат строки в журнале),
// так и приложением (разбор ввода пользователя).
std::string toString(LogLevel level);
bool fromString(const std::string& text, LogLevel& outLevel);

// Исключение, выбрасываемое при ошибках работы с файлом журнала.
class LoggerError : public std::runtime_error {
public:
    explicit LoggerError(const std::string& what) : std::runtime_error(what) {}
};

// Потокобезопасный логгер, пишущий сообщения в текстовый файл.
//
// Формат строки журнала:
//   [YYYY-MM-DD HH:MM:SS] [LEVEL] message
//
// Сообщения с уровнем ниже текущего порогового (defaultLevel) не пишутся.
class Logger {
public:
    // filename     - имя файла журнала (открывается в режиме дозаписи).
    // defaultLevel - пороговый уровень важности по умолчанию.
    // Бросает LoggerError, если файл не удалось открыть.
    explicit Logger(const std::string& filename, LogLevel defaultLevel = LogLevel::Info);

    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    // Изменить пороговый уровень важности во время работы.
    void setDefaultLevel(LogLevel level);

    // Получить текущий пороговый уровень важности.
    LogLevel getDefaultLevel() const;

    // Записать сообщение с явно заданным уровнем важности.
    // Если level ниже текущего порога - сообщение отбрасывается.
    // Бросает LoggerError при ошибке записи в файл.
    void log(const std::string& message, LogLevel level);

    // Записать сообщение с уровнем важности "по умолчанию"
    // (равным текущему пороговому уровню).
    void log(const std::string& message);

private:
    std::string filename_;
    LogLevel defaultLevel_;
    std::ofstream file_;
    mutable std::mutex mutex_;

    static std::string currentTimestamp();
};

}  // namespace logger
