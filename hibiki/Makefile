CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -pthread -Isrc
.PHONY: all test
all: build/law build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cc src/game.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/score build/read
	build/law
	build/score
	build/read
	python3 tests/arena.py test
EVAL = src/score.h src/coeff.inc
build/score: $(EVAL)
SEARCH = src/read.h $(EVAL)
build/read: $(SEARCH)
