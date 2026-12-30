CXXFLAGS = -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: build/spec build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cpp src/shogi.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/value build/search build/self
	build/spec
	build/value
	build/search
	python3 tests/corpus.py
	python3 tests/contest.py test

VALUE = src/value.h src/learned.inc
build/value: $(VALUE)

TREE = src/tree.hpp $(VALUE)
build/search: $(TREE)
build/self: tools/self.cpp $(TREE) src/shogi.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
