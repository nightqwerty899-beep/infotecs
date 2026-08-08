// Простой набор проверок для библиотеки логирования (без сторонних фреймворков).
// Запускается целью `make test` из Makefile.

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "logger/Logger.hpp"

namespace {

std::string readFile(const std::string& path) {
    std::ifstream in(path);
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

void testLevelFiltering() {
    const std::string path = "test_filtering.log";
    std::remove(path.c_str());

    {
        logger::Logger log(path, logger::LogLevel::Warning);
        log.log("info message, should be dropped", logger::LogLevel::Info);
        log.log("warning message, should be kept", logger::LogLevel::Warning);
        log.log("error message, should be kept", logger::LogLevel::Error);
    }

    const std::string content = readFile(path);
    assert(content.find("info message") == std::string::npos);
    assert(content.find("warning message") != std::string::npos);
    assert(content.find("error message") != std::string::npos);

    std::remove(path.c_str());
    std::cout << "[OK] testLevelFiltering\n";
}

void testDefaultLevelChange() {
    const std::string path = "test_default_change.log";
    std::remove(path.c_str());

    {
        logger::Logger log(path, logger::LogLevel::Error);
        log.log("warning before change, dropped", logger::LogLevel::Warning);

        log.setDefaultLevel(logger::LogLevel::Info);
        log.log("warning after change, kept", logger::LogLevel::Warning);

        assert(log.getDefaultLevel() == logger::LogLevel::Info);
    }

    const std::string content = readFile(path);
    assert(content.find("warning before change") == std::string::npos);
    assert(content.find("warning after change") != std::string::npos);

    std::remove(path.c_str());
    std::cout << "[OK] testDefaultLevelChange\n";
}

void testLogWithoutExplicitLevel() {
    const std::string path = "test_default_call.log";
    std::remove(path.c_str());

    {
        logger::Logger log(path, logger::LogLevel::Info);
        log.log("plain message");  // должно использовать текущий уровень по умолчанию
    }

    const std::string content = readFile(path);
    assert(content.find("[INFO] plain message") != std::string::npos);

    std::remove(path.c_str());
    std::cout << "[OK] testLogWithoutExplicitLevel\n";
}

void testLevelStringConversion() {
    logger::LogLevel level;

    assert(logger::fromString("INFO", level) && level == logger::LogLevel::Info);
    assert(logger::fromString("warning", level) && level == logger::LogLevel::Warning);
    assert(logger::fromString("Error", level) && level == logger::LogLevel::Error);
    assert(!logger::fromString("not_a_level", level));

    assert(logger::toString(logger::LogLevel::Info) == "INFO");
    assert(logger::toString(logger::LogLevel::Warning) == "WARNING");
    assert(logger::toString(logger::LogLevel::Error) == "ERROR");

    std::cout << "[OK] testLevelStringConversion\n";
}

void testInvalidFilenameThrows() {
    bool thrown = false;
    try {
        // Каталог, которого заведомо не существует - открытие должно завершиться неудачей.
        logger::Logger log("/nonexistent_dir_xyz/journal.log", logger::LogLevel::Info);
    } catch (const logger::LoggerError&) {
        thrown = true;
    }
    assert(thrown);
    std::cout << "[OK] testInvalidFilenameThrows\n";
}

}  // namespace

int main() {
    testLevelFiltering();
    testDefaultLevelChange();
    testLogWithoutExplicitLevel();
    testLevelStringConversion();
    testInvalidFilenameThrows();

    std::cout << "Все тесты пройдены успешно.\n";
    return 0;
}
