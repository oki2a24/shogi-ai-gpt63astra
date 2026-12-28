CXXFLAGS ?= -std=c++20 -Wall -Wextra -O3 -pthread
CPPFLAGS += -Isrc
CORE = build/board.o
VALUE = $(CORE) build/eval.o
ENGINE = $(VALUE) build/search.o
CHECKS = build/adapt build/rules build/eval build/search build/mate build/learn
.PHONY: all test
all: Ibuki
Ibuki: $(ENGINE) build/mate.o build/usi.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build:
	mkdir -p build
build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
-include $(wildcard build/*.d)

build/rules: tests/rules.cpp $(CORE)
build/adapt: tests/adapt.cpp $(CORE) build/search.o build/eval.o
build/eval: tests/eval.cpp $(VALUE)
build/search: tests/search.cpp $(ENGINE)
build/mate: tests/mate.cpp build/mate.o $(CORE)
build/learn: tests/learn.cpp $(VALUE)
build/enumerate-test: tests/enumerate.cpp $(CORE)
build/fit: tools/fit.cpp $(VALUE)
build/generate: tools/generate.cpp $(ENGINE)
$(CHECKS) build/enumerate-test build/generate build/fit:
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ -o $@

test: Ibuki build/validation $(CHECKS) build/generate build/fit build/enumerate-test
	@set -e; for t in $(CHECKS); do ./$$t; done
	python3 tests/arena.py verify
	python3 tests/generate.py
	python3 tests/fit.py
	python3 tests/smooth.py
	python3 tests/validation.py
	python3 tests/usi_ibuki.py
	ENGINE=./Ibuki python3 ../hayate/tests/proofs.py
build/bench: tests/bench.cpp $(ENGINE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ -o $@
build/validation: tools/validation.cpp $(VALUE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ -o $@
