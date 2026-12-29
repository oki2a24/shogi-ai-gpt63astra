CXXFLAGS = -std=c++20 -O3 -Wall -Wextra -pthread -Isrc
.PHONY: all test
all: Mio
build:
	mkdir -p build
build/board: tests/board.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/enumerate-test: tests/enumerate.cpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: all build/board build/enumerate-test build/rating build/tree build/generate build/fit build/proof
	build/board
	build/rating
	build/tree
	build/proof
	python3 tests/games.py test
	python3 tests/generator.py
	python3 tests/fit.py
	python3 tests/usi_mio.py
RATING = src/board.hpp src/rating.hpp src/data.inc
build/rating: tests/rating.cpp $(RATING) | build
	$(CXX) $(CXXFLAGS) $< -o $@
TREE = $(RATING) src/tree.hpp
build/tree: tests/tree.cpp $(TREE) | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/generate: tools/generate.cpp $(TREE) | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/fit: tools/fit.cpp $(RATING) | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/proof: tests/proof.cpp src/proof.hpp src/board.hpp | build
	$(CXX) $(CXXFLAGS) $< -o $@
Mio: src/main.cpp src/proof.hpp src/routes.inc $(TREE)
	$(CXX) $(CXXFLAGS) $< -o $@
build/speed: tests/speed.cpp $(TREE) | build
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: dist
dist: Mio | build
	test "$$(uname -s)-$$(uname -m)" = Darwin-arm64
	codesign --verify Mio
	zip -Xj build/Mio-1.0-macOS-arm64.zip Mio
	unzip -t build/Mio-1.0-macOS-arm64.zip
	unzip -p build/Mio-1.0-macOS-arm64.zip Mio | cmp - Mio
