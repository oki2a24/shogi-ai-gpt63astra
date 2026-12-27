CXX ?= c++
CXXFLAGS ?= -O3
FLAGS = -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc
MODULES = position evaluate search
OBJECTS = $(MODULES:%=build/%.o)

.SECONDARY: $(OBJECTS)
.PHONY: all test
all: build/test-position

build:
	mkdir -p build
build/%.o: src/%.cpp Makefile | build
	$(CXX) $(FLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
build/test-%: tests/%.cpp $(OBJECTS) $(wildcard src/*.h)
	$(CXX) $(FLAGS) $(CXXFLAGS) -UNDEBUG $< $(OBJECTS) -o $@
test: build/test-position build/test-evaluate build/test-search
	./build/test-position
	./build/test-evaluate
	./build/test-search
-include $(OBJECTS:.o=.d)
