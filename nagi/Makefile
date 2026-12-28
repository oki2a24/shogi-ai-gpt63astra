CXXFLAGS := -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: build/rules
test: all
	build/rules
	python3 tests/league.py verify
build:
	mkdir -p build
build/%.o: src/%.cpp $(wildcard src/*.hpp) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/rules: tests/rules.cpp build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/enumerate-test: tests/enumerate.cpp build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
