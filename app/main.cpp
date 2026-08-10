// main.cpp - консольное многопоточное приложение для проверки библиотеки
// логирования (Часть 2 задания).
//
// Использование:
//   ./logger_app <файл журнала> [уровень по умолчанию: INFO|WARNING|ERROR]
//
// Пользователь построчно вводит в консоли:
//   <текст сообщения>              - записывается с уровнем по умолчанию
//   <УРОВЕНЬ> <текст сообщения>    - записывается с явно указанным уровнем
//   exit / quit                    - завершает работу приложения
//
// Архитектура:
//   main-поток читает строки из stdin и складывает их в потокобезопасную
//   очередь SafeQueue. Отдельный writer-поток забирает сообщения из
//   очереди и пишет их в журнал через Logger. Так ввод пользователя
//   никогда не ждёт, пока завершится запись на диск.

#include <iostream>
#include <memory>
#include <sstream>
#include <thread>

#include "SafeQueue.hpp"
#include "logger/Logger.hpp"

namespace {

// Одно сообщение, ожидающее записи в журнал.
struct LogEntry {
    std::string message;
    logger::LogLevel level;
};

using LogEntryQueue = SafeQueue<LogEntry>;

void printUsage(const char* programName) {
    std::cerr << "Использование: " << programName
              << " <файл журнала> [уровень по умолчанию: INFO|WARNING|ERROR]\n";
}

// Разбирает аргументы командной строки приложения.
// Возвращает true и заполняет outFilename/outDefaultLevel при успехе.
// При ошибке выводит сообщение в stderr и возвращает false.
bool parseCommandLineArgs(int argc, char** argv, std::string& outFilename,
                           logger::LogLevel& outDefaultLevel) {
    if (argc < 2 || argc > 3) {
        printUsage(argv[0]);
        return false;
    }

    outFilename = argv[1];
    outDefaultLevel = logger::LogLevel::Info;

    const bool levelProvided = (argc == 3);
    if (levelProvided && !logger::fromString(argv[2], outDefaultLevel)) {
        std::cerr << "Неизвестный уровень важности: '" << argv[2]
                  << "'. Допустимые значения: INFO, WARNING, ERROR.\n";
        return false;
    }

    return true;
}

// Разбирает строку, введённую пользователем, на уровень важности (если он
// указан первым словом) и текст сообщения.
//
// Поддерживаемые форматы строки:
//   "текст сообщения"           -> уровень не указан явно
//   "УРОВЕНЬ текст сообщения"   -> уровень указан явно, например "ERROR диск заполнен"
//
// Если после уровня не осталось текста (пользователь ввёл только слово
// "ERROR" без сообщения), считаем, что это было обычное сообщение,
// а не попытка задать уровень - иначе мы бы записали в журнал пустую
// строку. В этом случае вся строка целиком становится текстом сообщения.
LogEntry parseUserInput(const std::string& line, logger::LogLevel defaultLevel) {
    std::istringstream lineStream(line);

    std::string firstWord;
    lineStream >> firstWord;

    logger::LogLevel parsedLevel;
    const bool firstWordIsLevel = logger::fromString(firstWord, parsedLevel);
    if (!firstWordIsLevel) {
        return LogEntry{line, defaultLevel};
    }

    std::string restOfLine;
    std::getline(lineStream, restOfLine);

    // После extraction'а первого слова через '>>' в потоке мог остаться
    // один ведущий пробел перед оставшимся текстом - уберём его.
    const size_t firstNonSpace = restOfLine.find_first_not_of(' ');
    restOfLine = (firstNonSpace == std::string::npos) ? "" : restOfLine.substr(firstNonSpace);

    const bool messageIsEmpty = restOfLine.empty();
    if (messageIsEmpty) {
        // Пользователь ввёл только "ERROR" (или другое слово-уровень) без
        // текста после него - трактуем всю строку как обычное сообщение.
        return LogEntry{line, defaultLevel};
    }

    return LogEntry{restOfLine, parsedLevel};
}

// Тело writer-потока: пока в очереди есть сообщения (или пока не запрошена
// остановка), забирает их и записывает в журнал через logger.
// В случае ошибки записи сообщает о ней в stderr, поднимает флаг
// hadError и завершает работу.
void runWriterLoop(LogEntryQueue& queue, logger::Logger& appLogger, bool& hadError) {
    while (const std::optional<LogEntry> entry = queue.pop()) {
        try {
            appLogger.log(entry->message, entry->level);
        } catch (const logger::LoggerError& error) {
            std::cerr << "\nОшибка записи в журнал: " << error.what() << '\n';
            hadError = true;
            return;
        }
    }
}

// Основной цикл чтения пользовательского ввода. Возвращает управление,
// когда пользователь ввёл "exit"/"quit", ввод закончился (EOF) или
// writer-поток сообщил об ошибке записи.
void runInputLoop(LogEntryQueue& queue, logger::Logger& appLogger, const bool& writerHadError) {
    std::string line;
    while (!writerHadError && std::getline(std::cin, line)) {
        const bool isExitCommand = (line == "exit" || line == "quit");
        if (isExitCommand) {
            break;
        }
        if (line.empty()) {
            continue;
        }

        queue.push(parseUserInput(line, appLogger.getDefaultLevel()));
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::string logFilename;
    logger::LogLevel defaultLevel;
    if (!parseCommandLineArgs(argc, argv, logFilename, defaultLevel)) {
        return 1;
    }

    std::unique_ptr<logger::Logger> appLogger;
    try {
        appLogger = std::make_unique<logger::Logger>(logFilename, defaultLevel);
    } catch (const logger::LoggerError& error) {
        std::cerr << "Ошибка инициализации журнала: " << error.what() << '\n';
        return 1;
    }

    LogEntryQueue queue;
    bool writerHadError = false;

    std::thread writerThread(runWriterLoop, std::ref(queue), std::ref(*appLogger),
                              std::ref(writerHadError));

    std::cout << "Журнал: " << logFilename << " | уровень по умолчанию: "
              << logger::toString(appLogger->getDefaultLevel()) << '\n';
    std::cout << "Введите сообщение (можно начать с INFO/WARNING/ERROR), "
                 "или 'exit' для выхода.\n";

    runInputLoop(queue, *appLogger, writerHadError);

    queue.requestStop();
    writerThread.join();

    return writerHadError ? 1 : 0;
}
