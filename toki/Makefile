CXXFLAGS = -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: build/spec build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cpp src/shogi.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/value
	build/spec
	build/value
	python3 tests/contest.py test

VALUE = src/value.h src/learned.inc
build/value: $(VALUE)
