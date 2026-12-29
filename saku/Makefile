CXXFLAGS = -O3 -std=c++20 -Isrc -Wall -Wextra -pthread
.PHONY: all test
all: Saku build/spec build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/checks build/fit build/games build/eval build/search
	build/spec
	build/checks
	build/eval
	build/search
	python3 tests/league.py test
	python3 tests/samples.py
	python3 tests/fit.py
	python3 tests/protocol.py

VALUE=src/value.hpp src/patterns.inc
build/eval: $(VALUE)

SEARCH=src/engine.hpp $(VALUE)
build/search: $(SEARCH)
build/games: tools/games.cpp $(SEARCH) src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/first: tools/games.cpp $(SEARCH) src/board.hpp | build
	$(CXX) $(CXXFLAGS) -DCOLD $< -o $@
build/fit: tools/fit.cpp $(VALUE) src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
Saku: src/saku.cpp src/mate.hpp src/openings.inc src/board.hpp $(SEARCH)
	$(CXX) $(CXXFLAGS) $< -o $@
build/measure: $(SEARCH)
build/checks: $(SEARCH)

.PHONY: dist
dist: Saku | build
	test "$$(uname -s)-$$(uname -m)" = Darwin-arm64
	zip -qXj - Saku >build/Saku-1.0-macOS-arm64.zip
	unzip -p build/Saku-1.0-macOS-arm64.zip Saku | cmp Saku -
