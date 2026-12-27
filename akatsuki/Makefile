CXXFLAGS ?= -O3
FLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc
CORE = build/rules.o build/value.o build/search.o build/mate.o
TESTS = build/rules-test build/value-test build/search-test build/mate-test
.PHONY: all test
all: $(CORE)

build:
	mkdir -p $@
build/%.o: src/%.cpp Makefile | build
	$(CXX) $(FLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/%-test: tests/%.cpp $(CORE) $(wildcard src/*.hpp)
	$(CXX) $(FLAGS) $(CXXFLAGS) -UNDEBUG $< $(CORE) -o $@
test: $(TESTS) build/games
	@set -e; for t in $(TESTS); do ./$$t; done
	python3 tests/games.py
-include $(wildcard build/*.d)
build/games: tools/games.cpp $(CORE)
	$(CXX) $(FLAGS) $(CXXFLAGS) $^ -o $@
