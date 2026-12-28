CXXFLAGS := -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: build/rules build/value build/search-test
test: all build/self build/fit build/mate-test
	build/rules
	build/value
	build/search-test
	build/mate-test
	python3 tests/league.py verify
	python3 tests/records.py
	python3 tests/fit.py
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
CORE = build/board.o build/eval.o build/search.o
build/search-test: tests/search.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/self: tools/self.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/fit: tools/fit.cpp build/board.o build/eval.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/mate-test: tests/mate.cpp build/mate.o build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
