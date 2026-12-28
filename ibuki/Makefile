CXXFLAGS ?= -std=c++20 -Wall -Wextra -O3 -pthread
CPPFLAGS += -Isrc
CORE = src/board.cpp
HEADERS = $(wildcard src/*.hpp src/*.inc)
.PHONY: test
test: build/search build/eval build/rules build/enumerate-test
	./build/rules
	./build/eval
	./build/search
	python3 tests/arena.py verify
build:
	mkdir -p build
build/rules: tests/rules.cpp $(CORE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE) -o $@
build/enumerate-test: tests/enumerate.cpp $(CORE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(CORE) -o $@
VALUE = $(CORE) src/eval.cpp
build/eval: tests/eval.cpp $(VALUE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(VALUE) -o $@
ENGINE = $(VALUE) src/search.cpp
build/search: tests/search.cpp $(ENGINE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(ENGINE) -o $@
