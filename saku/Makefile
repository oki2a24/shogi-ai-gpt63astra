CXXFLAGS = -O3 -std=c++20 -Isrc -Wall -Wextra -pthread
.PHONY: all test
all: build/spec build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all
	build/spec
	python3 tests/events.py test
