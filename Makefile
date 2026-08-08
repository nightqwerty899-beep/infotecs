CXX      := g++
CXXSTD   := -std=c++17
WARNINGS := -Wall -Wextra -Wpedantic
CXXFLAGS := $(CXXSTD) $(WARNINGS) -O2
INCLUDES := -Iinclude

BUILD_DIR := build
BIN_DIR   := bin

LIB_NAME   := liblogger.so
LIB_TARGET := $(BUILD_DIR)/$(LIB_NAME)
LIB_SRC    := src/Logger.cpp
LIB_OBJ    := $(BUILD_DIR)/Logger.o

APP_TARGET := $(BIN_DIR)/logger_app
APP_SRC    := app/main.cpp

TEST_TARGET := $(BUILD_DIR)/test_logger
TEST_SRC    := tests/test_logger.cpp

# Абсолютный путь к каталогу с библиотекой, чтобы приложению
# не требовалось вручную выставлять LD_LIBRARY_PATH.
RPATH := -Wl,-rpath,'$(abspath $(BUILD_DIR))'

.PHONY: all lib app test clean

all: lib app

lib: $(LIB_TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(LIB_OBJ): $(LIB_SRC) include/logger/Logger.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -fPIC -c $(LIB_SRC) -o $(LIB_OBJ)

$(LIB_TARGET): $(LIB_OBJ) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -shared -o $(LIB_TARGET) $(LIB_OBJ) -lpthread

app: $(APP_TARGET)

$(APP_TARGET): $(APP_SRC) app/SafeQueue.hpp $(LIB_TARGET) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(APP_SRC) -o $(APP_TARGET) \
		-L$(BUILD_DIR) -llogger $(RPATH) -lpthread

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SRC) $(LIB_TARGET) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(TEST_SRC) -o $(TEST_TARGET) \
		-L$(BUILD_DIR) -llogger $(RPATH) -lpthread

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
