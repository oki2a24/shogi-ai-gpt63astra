CXXFLAGS ?= -std=c++20 -Wall -Wextra -O3 -pthread
CPPFLAGS += -Isrc
CORE = src/board.cpp
HEADERS = $(wildcard src/*.hpp src/*.inc)
.PHONY: test
test: build/rules build/enumerate-test
	./build/rules
	python3 tests/arena.py verify
build:
	mkdir -p build
build/rules: tests/rules.cpp $(CORE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE) -o $@
build/enumerate-test: tests/enumerate.cpp $(CORE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE) -o $@
