CXX ?= c++
CXXFLAGS ?= -O3
COMMON := -std=c++20 -Isrc -Wall -Wextra -Wpedantic -pthread
PARTS := board eval search control mate opening
CORE := $(addprefix build/,$(addsuffix .o,$(PARTS)))
CHECKS := $(addprefix build/test-,$(PARTS))

.PHONY: all test
all: Minamo

Minamo: $(CORE) build/main.o
	$(CXX) $(CXXFLAGS) $(COMMON) $^ $(LDFLAGS) -o $@

build:
	mkdir -p $@

build/%.o: src/%.cpp Makefile | build
	$(CXX) $(CXXFLAGS) $(COMMON) -MMD -MP -c $< -o $@

build/test-%: tests/%.cpp $(CORE) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) $(COMMON) -UNDEBUG $< $(CORE) $(LDFLAGS) -o $@

test: Minamo $(CHECKS)
	@set -e; for test in $(CHECKS); do $$test; done
	python3 -m unittest discover -s tests -p 'test_*.py'

-include $(CORE:.o=.d) build/main.d

.PHONY: bench
bench: build/test-bench
	@build/test-bench
