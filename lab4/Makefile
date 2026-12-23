CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -O2
INCLUDES  = -Iinclude

APP_SRC   = src/cli.cpp src/main.cpp
TEST_SRC  = tests/test_main.cpp tests/test_sorting.cpp tests/test_graph.cpp tests/test_cli.cpp src/cli.cpp

BUILD     = build

.PHONY: all run test coverage clean

all: $(BUILD)/lab4

$(BUILD)/lab4: $(APP_SRC) $(wildcard include/lab4/*.hpp)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(APP_SRC) -o $@

run: $(BUILD)/lab4
	./$(BUILD)/lab4

$(BUILD)/tests: $(TEST_SRC) $(wildcard include/lab4/*.hpp tests/*.hpp)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -Itests $(TEST_SRC) -o $@

test: $(BUILD)/tests
	./$(BUILD)/tests

# Покрытие через gcov. Все тесты собираются как одна единица трансляции,
# чтобы gcov не дробил отчёт по заголовкам.
coverage:
	@rm -rf $(BUILD)/cov && mkdir -p $(BUILD)/cov
	@printf '#include "test_main.cpp"\n#include "test_sorting.cpp"\n#include "test_graph.cpp"\n#include "test_cli.cpp"\n#include "../../src/cli.cpp"\n' > $(BUILD)/cov/all.cpp
	$(CXX) -std=c++17 -O0 --coverage $(INCLUDES) -Itests -I$(BUILD)/cov $(BUILD)/cov/all.cpp -o $(BUILD)/cov/tests
	cd $(BUILD)/cov && ./tests > /dev/null
	gcov -n -o $(BUILD)/cov $(BUILD)/cov/tests-all.gcda 2>/dev/null | grep -A1 -E "include/lab4|src/cli"

clean:
	rm -rf $(BUILD)
