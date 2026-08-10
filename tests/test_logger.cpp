// test_logger.cpp - самопроверяющиеся тесты библиотеки logger.
// Без сторонних фреймворков, только std::assert. Запускается через `make test`.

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
    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}

void testLevelFiltering() {
    const std::string path = "test_filtering.log";
    std::remove(path.c_str());

    {
        logger::Logger appLogger(path, logger::LogLevel::Warning);
        appLogger.log("info message, should be dropped", logger::LogLevel::Info);
        appLogger.log("warning message, should be kept", logger::LogLevel::Warning);
        appLogger.log("error message, should be kept", logger::LogLevel::Error);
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
        logger::Logger appLogger(path, logger::LogLevel::Error);
        appLogger.log("warning before change, dropped", logger::LogLevel::Warning);

        appLogger.setDefaultLevel(logger::LogLevel::Info);
        appLogger.log("warning after change, kept", logger::LogLevel::Warning);

        assert(appLogger.getDefaultLevel() == logger::LogLevel::Info);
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
        logger::Logger appLogger(path, logger::LogLevel::Info);
        appLogger.log("plain message");  // должно использовать текущий порог как уровень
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
    assert(logger::fromString("WARN", level) && level == logger::LogLevel::Warning);
    assert(logger::fromString("ERR", level) && level == logger::LogLevel::Error);
    assert(!logger::fromString("not_a_level", level));

    assert(logger::toString(logger::LogLevel::Info) == "INFO");
    assert(logger::toString(logger::LogLevel::Warning) == "WARNING");
    assert(logger::toString(logger::LogLevel::Error) == "ERROR");

    std::cout << "[OK] testLevelStringConversion\n";
}

void testInvalidFilenameThrows() {
    bool thrown = false;
    try {
        // Каталог заведомо не существует - открытие файла должно провалиться.
        logger::Logger appLogger("/nonexistent_dir_xyz/journal.log", logger::LogLevel::Info);
    } catch (const logger::LoggerError&) {
        thrown = true;
    }
    assert(thrown);
    std::cout << "[OK] testInvalidFilenameThrows\n";
}

void testMultipleLevelsInSequence() {
    // Проверяем, что после нескольких смен порога фильтрация работает
    // корректно на каждом этапе, а не только в момент создания объекта.
    const std::string path = "test_sequence.log";
    std::remove(path.c_str());

    {
        logger::Logger appLogger(path, logger::LogLevel::Info);
        appLogger.log("step1 info", logger::LogLevel::Info);

        appLogger.setDefaultLevel(logger::LogLevel::Error);
        appLogger.log("step2 warning dropped", logger::LogLevel::Warning);
        appLogger.log("step2 error kept", logger::LogLevel::Error);

        appLogger.setDefaultLevel(logger::LogLevel::Info);
        appLogger.log("step3 info kept again", logger::LogLevel::Info);
    }

    const std::string content = readFile(path);
    assert(content.find("step1 info") != std::string::npos);
    assert(content.find("step2 warning dropped") == std::string::npos);
    assert(content.find("step2 error kept") != std::string::npos);
    assert(content.find("step3 info kept again") != std::string::npos);

    std::remove(path.c_str());
    std::cout << "[OK] testMultipleLevelsInSequence\n";
}

}  // namespace

int main() {
    testLevelFiltering();
    testDefaultLevelChange();
    testLogWithoutExplicitLevel();
    testLevelStringConversion();
    testInvalidFilenameThrows();
    testMultipleLevelsInSequence();

    std::cout << "Все тесты пройдены успешно.\n";
    return 0;
}
