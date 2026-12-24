CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
BUILD    := build

LIB_SRCS := src/node_io.cpp \
            src/index_file.cpp \
            src/search_insert.cpp \
            src/insert_overflow.cpp \
            src/delete_record.cpp

APP_BIN  := $(BUILD)/btree_app
TEST_BIN := $(BUILD)/btree_tests

.PHONY: all run test clean

all: $(APP_BIN) $(TEST_BIN)

$(BUILD):
	mkdir -p $(BUILD)

$(APP_BIN): $(LIB_SRCS) src/main.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_BIN): $(LIB_SRCS) tests/test_runner.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $^ -o $@

run: $(APP_BIN)
	./$(APP_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD)
