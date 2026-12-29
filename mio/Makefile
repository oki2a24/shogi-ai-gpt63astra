CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -pthread -Isrc
.PHONY: all test
all: build/board build/enumerate-test
build:
	mkdir -p build
build/board: tests/board.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/enumerate-test: tests/enumerate.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/rating build/tree build/generate build/fit
	build/board
	build/rating
	build/tree
	python3 tests/games.py test
	python3 tests/generator.py
	python3 tests/fit.py
RATING = src/board.hpp src/rating.hpp src/data.inc
build/rating: tests/rating.cpp $(RATING) | build
	$(CXX) $(CXXFLAGS) $< -o $@
TREE = $(RATING) src/tree.hpp
build/tree: tests/tree.cpp $(TREE) | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/generate: tools/generate.cpp $(TREE) | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/fit: tools/fit.cpp $(RATING) | build
	$(CXX) $(CXXFLAGS) $< -o $@
