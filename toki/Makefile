CXXFLAGS = -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: Toki build/spec build/enumerate-test
build:
	mkdir -p build
build/%: tests/%.cpp src/shogi.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/value build/search build/self build/fit
	build/spec
	build/value
	build/search
	python3 tests/corpus.py
	python3 tests/fit.py
	python3 tests/contest.py test
	python3 tests/league.py test
	python3 tests/usi_toki.py

VALUE = src/value.h src/learned.inc
build/value: $(VALUE)

TREE = src/tree.hpp $(VALUE)
build/search: $(TREE)
build/self: tools/self.cpp $(TREE) src/shogi.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/fit: tools/fit.cpp $(VALUE) src/shogi.h | build
	$(CXX) $(CXXFLAGS) $< -o $@
Toki: src/main.cpp src/tsume.hpp src/lines.inc $(TREE) src/shogi.h
	$(CXX) $(CXXFLAGS) $< -o $@
build/measure: $(TREE)

.PHONY: dist
dist: Toki | build
	test "$$(uname -s)-$$(uname -m)" = Darwin-arm64
	mkdir -p build/pack
	cp Toki build/pack/Toki
	chmod 755 build/pack/Toki
	TZ=UTC touch -t 202612300000.00 build/pack/Toki
	TZ=UTC zip -qXj - build/pack/Toki >build/Toki-1.0-macOS-arm64.zip
	unzip -p build/Toki-1.0-macOS-arm64.zip Toki | cmp Toki -
build/branch: $(TREE)
