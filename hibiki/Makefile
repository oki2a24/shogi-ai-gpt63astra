CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -pthread -Isrc
.PHONY: all test
all: build/law build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cc src/game.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all
	build/law
	python3 tests/arena.py test
