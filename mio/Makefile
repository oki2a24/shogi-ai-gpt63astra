CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -pthread -Isrc
.PHONY: all test
all: build/board build/enumerate-test
build:
	mkdir -p build
build/board: tests/board.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/enumerate-test: tests/enumerate.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/rating
	build/board
	build/rating
	python3 tests/games.py test
RATING = src/board.hpp src/rating.hpp src/data.inc
build/rating: tests/rating.cpp $(RATING) | build
	$(CXX) $(CXXFLAGS) $< -o $@
