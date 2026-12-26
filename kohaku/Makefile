CXX ?= c++
CXXFLAGS ?= -O3
CPPFLAGS += -Isrc
FLAGS = -std=c++17 -Wall -Wextra -Wpedantic -pthread
SOURCES = rules eval book mate search usi
OBJECTS = $(addprefix build/,$(addsuffix .o,$(SOURCES)))
TESTS = $(addprefix build/test-,rules eval book mate search time)

.PHONY: all test
all: Kohaku

Kohaku: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(FLAGS) $^ $(LDFLAGS) -o $@

build:
	mkdir -p build

build/%.o: src/%.cpp Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) -MMD -MP -c $< -o $@

build/test-rules: build/rules.o
build/test-eval: build/eval.o
build/test-book: build/book.o build/rules.o
build/test-mate: build/mate.o build/rules.o
build/test-search: build/search.o build/eval.o build/rules.o

$(TESTS): build/test-%: tests/%.cpp $(wildcard src/*.hpp) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) -UNDEBUG $(filter %.cpp %.o,$^) $(LDFLAGS) -o $@

test: Kohaku $(TESTS)
	@set -e; for t in $(TESTS); do $$t; done
	python3 tests/usi.py ./Kohaku

-include $(OBJECTS:.o=.d)
