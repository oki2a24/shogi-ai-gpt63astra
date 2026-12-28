CXXFLAGS ?= -std=c++20 -Wall -Wextra -O3 -pthread
CPPFLAGS += -Isrc
CORE = src/board.cpp
HEADERS = $(wildcard src/*.hpp src/*.inc)
.PHONY: test
test: build/learn build/fit build/mate build/generate build/search build/eval build/rules build/enumerate-test
	./build/rules
	./build/eval
	./build/search
	./build/mate
	python3 tests/arena.py verify
	python3 tests/generate.py
	./build/learn
	python3 tests/fit.py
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
build/generate: tools/generate.cpp $(ENGINE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(ENGINE) -o $@
build/mate: tests/mate.cpp src/mate.cpp $(CORE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< src/mate.cpp $(CORE) -o $@
build/learn: tests/learn.cpp $(VALUE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(VALUE) -o $@
build/fit: tools/fit.cpp $(VALUE) $(HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(VALUE) -o $@
