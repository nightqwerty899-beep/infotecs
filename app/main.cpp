// Консольное многопоточное приложение для проверки библиотеки логирования.
//
// Использование:
//   ./logger_app <файл журнала> [уровень по умолчанию: INFO|WARNING|ERROR]
//
// В консоли пользователь вводит строки одного из двух видов:
//   <текст сообщения>              - уровень по умолчанию
//   <УРОВЕНЬ> <текст сообщения>    - явно заданный уровень (INFO/WARNING/ERROR)
//
// Ввод "exit" или "quit" завершает работу приложения.

#include <iostream>
#include <sstream>
#include <thread>

#include "SafeQueue.hpp"
#include "logger/Logger.hpp"

namespace {

struct LogEntry {
    std::string message;
    logger::LogLevel level;
};

void printUsage(const char* programName) {
    std::cerr << "Использование: " << programName
              << " <файл журнала> [уровень по умолчанию: INFO|WARNING|ERROR]\n";
}

// Разбирает строку, введённую пользователем, на уровень важности (если указан)
// и текст сообщения. Если уровень не распознан - вся строка считается сообщением,
// а level остаётся не заданным (используется значение по умолчанию логгера).
LogEntry parseInput(const std::string& line, logger::LogLevel defaultLevel) {
    std::istringstream iss(line);
    std::string firstToken;
    iss >> firstToken;

    logger::LogLevel parsedLevel;
    if (logger::fromString(firstToken, parsedLevel)) {
        std::string rest;
        std::getline(iss, rest);
        // Убираем ведущий пробел, оставшийся после первого токена.
        size_t start = rest.find_first_not_of(' ');
        rest = (start == std::string::npos) ? "" : rest.substr(start);
        return LogEntry{rest, parsedLevel};
    }

    return LogEntry{line, defaultLevel};
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string logFilename = argv[1];
    logger::LogLevel defaultLevel = logger::LogLevel::Info;

    if (argc == 3) {
        if (!logger::fromString(argv[2], defaultLevel)) {
            std::cerr << "Неизвестный уровень важности: '" << argv[2]
                      << "'. Допустимые значения: INFO, WARNING, ERROR.\n";
            return 1;
        }
    }

    std::unique_ptr<logger::Logger> log;
    try {
        log = std::make_unique<logger::Logger>(logFilename, defaultLevel);
    } catch (const logger::LoggerError& e) {
        std::cerr << "Ошибка инициализации журнала: " << e.what() << '\n';
        return 1;
    }

    SafeQueue<LogEntry> queue;
    bool writerFailed = false;

    // Отдельный поток, выполняющий запись в журнал. Обмен данными с основным
    // потоком идёт через потокобезопасную очередь SafeQueue.
    std::thread writerThread([&queue, &log, &writerFailed] {
        while (auto entry = queue.pop()) {
            try {
                log->log(entry->message, entry->level);
            } catch (const logger::LoggerError& e) {
                std::cerr << "\nОшибка записи в журнал: " << e.what() << '\n';
                writerFailed = true;
                break;
            }
        }
    });

    std::cout << "Журнал: " << logFilename
              << " | уровень по умолчанию: " << logger::toString(log->getDefaultLevel()) << '\n';
    std::cout << "Введите сообщение (можно начать с INFO/WARNING/ERROR), "
                 "или 'exit' для выхода.\n";

    std::string line;
    while (!writerFailed && std::getline(std::cin, line)) {
        if (line == "exit" || line == "quit") {
            break;
        }
        if (line.empty()) {
            continue;
        }

        queue.push(parseInput(line, log->getDefaultLevel()));
    }

    queue.requestStop();
    writerThread.join();

    return writerFailed ? 1 : 0;
}
