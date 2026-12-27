CXX ?= c++
CXXFLAGS ?= -O3
FLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc
MODULES = position evaluate search mate book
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
build/sample build/bench build/fit: build/%: tools/%.cpp $(OBJECTS)
	$(CXX) $(FLAGS) $(CXXFLAGS) $^ -o $@
test: Hayate build/sample build/test-position build/test-evaluate build/test-search build/test-mate build/test-book build/test-clock build/test-learn
	./build/test-position
	./build/test-evaluate
	./build/test-search
	./build/test-mate
	./build/test-book
	./build/test-clock
	./build/test-learn
	python3 tests/usi.py
	python3 tests/sample.py
-include $(OBJECTS:.o=.d) build/main.d
