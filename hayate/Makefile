CXX ?= c++
CXXFLAGS ?= -O3
FLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc
MODULES = position evaluate search
OBJECTS = $(MODULES:%=build/%.o)

.SECONDARY: $(OBJECTS)
.PHONY: all test
all: Hayate

Hayate: $(OBJECTS) build/main.o
	$(CXX) $(FLAGS) $(CXXFLAGS) $^ -o $@

build:
	mkdir -p build
build/%.o: src/%.cpp Makefile | build
	$(CXX) $(FLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/test-%: tests/%.cpp $(OBJECTS) $(wildcard src/*.h)
	$(CXX) $(FLAGS) $(CXXFLAGS) -UNDEBUG $< $(OBJECTS) -o $@
test: Hayate build/test-position build/test-evaluate build/test-search
	./build/test-position
	./build/test-evaluate
	./build/test-search
	python3 tests/usi.py
-include $(OBJECTS:.o=.d) build/main.d
