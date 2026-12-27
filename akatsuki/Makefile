CXXFLAGS ?= -O3
FLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc
CORE = build/rules.o build/value.o build/search.o build/mate.o build/opening.o
TESTS = build/threat-test build/rules-test build/value-test build/search-test build/mate-test build/time-test build/features-test build/opening-test
.PHONY: all test
all: Akatsuki

build:
	mkdir -p $@
build/%.o: src/%.cpp Makefile | build
	$(CXX) $(FLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/%-test: tests/%.cpp $(CORE) $(wildcard src/*.hpp)
	$(CXX) $(FLAGS) $(CXXFLAGS) -UNDEBUG $< $(CORE) -o $@
test: $(TESTS) build/games Akatsuki build/fit
	@set -e; for t in $(TESTS); do ./$$t; done
	python3 tests/games.py
	python3 tests/book.py
	python3 tests/fit.py
	python3 tests/protocol.py
	ENGINE=./Akatsuki python3 ../hayate/tests/proofs.py
-include $(wildcard build/*.d)
build/games: tools/games.cpp $(CORE)
	$(CXX) $(FLAGS) $(CXXFLAGS) $^ -o $@
Akatsuki: build/main.o $(CORE)
	$(CXX) $(FLAGS) $(CXXFLAGS) $^ -o $@
build/fit: tools/fit.cpp build/rules.o build/value.o
	$(CXX) $(FLAGS) $(CXXFLAGS) $^ -o $@
