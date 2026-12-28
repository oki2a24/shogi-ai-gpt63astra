CXXFLAGS := -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: build/rules build/value
test: all
	build/rules
	build/value
	python3 tests/league.py verify
build:
	mkdir -p build
build/%.o: src/%.cpp $(wildcard src/*.hpp) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/rules: tests/rules.cpp build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/enumerate-test: tests/enumerate.cpp build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/eval.o: src/factors.inc
build/value: tests/value.cpp build/board.o build/eval.o
	$(CXX) $(CXXFLAGS) $^ -o $@
