CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -pthread -Isrc
.PHONY: all test
all: Hibiki build/law build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cc src/game.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/repetition build/possible build/score build/read build/self build/train
	build/law
	build/score
	build/read
	build/repetition
	build/possible
	python3 tests/arena.py test
	python3 tests/corpus.py
	python3 tests/weights.py
	python3 tests/session.py
EVAL = src/score.h src/coeff.inc
build/score: $(EVAL)
SEARCH = src/read.h $(EVAL)
build/read: $(SEARCH)
build/self: tools/self.cc $(SEARCH) src/game.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/seed: tools/self.cc $(SEARCH) src/game.h | build
	$(CXX) $(CXXFLAGS) -DFIRST_WAVE $< -o $@
build/train: tools/train.cc src/game.h $(EVAL) | build
	$(CXX) $(CXXFLAGS) $< -o $@
Hibiki: src/main.cc src/solve.h $(SEARCH) src/game.h
	$(CXX) $(CXXFLAGS) $< -o $@
build/bench: $(SEARCH)
build/possible build/repetition: $(SEARCH)

.PHONY: dist
dist: Hibiki | build
	test "$$(uname -s)/$$(uname -m)" = Darwin/arm64
	zip -qXj - Hibiki >build/Hibiki-1.0-macOS-arm64.zip
	unzip -p build/Hibiki-1.0-macOS-arm64.zip Hibiki | cmp - Hibiki
