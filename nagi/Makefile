CXXFLAGS := -O3 -std=c++20 -Wall -Wextra -Isrc -pthread
.PHONY: all test
all: Nagi
test: all build/net build/rules build/value build/search-test build/self build/fit build/mate-test
	build/rules
	build/value
	build/search-test
	build/mate-test
	build/net
	python3 tests/league.py verify
	python3 tests/witness.py
	python3 tests/records.py
	python3 tests/fit.py
	python3 tests/protocol.py
	ENGINE=./Nagi python3 ../hayate/tests/proofs.py
build:
	mkdir -p build
build/%.o: src/%.cpp $(wildcard src/*.hpp) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/rules: tests/rules.cpp build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/enumerate-test: tests/enumerate.cpp build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/eval.o: src/factors.inc
build/value: tests/value.cpp build/board.o build/eval.o
	$(CXX) $(CXXFLAGS) $^ -o $@
CORE = build/board.o build/eval.o build/search.o
build/search-test: tests/search.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/self: tools/self.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/fit: tools/fit.cpp build/board.o build/eval.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/mate-test: tests/mate.cpp build/mate.o build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@
build/usi.o: src/lines.inc
Nagi: build/usi.o build/mate.o $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/bench: tests/bench.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/net: tests/net.cpp $(CORE)
	$(CXX) $(CXXFLAGS) $^ -o $@
build/check-net: tests/check-net.cpp build/eval.o build/board.o
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: dist
dist: Nagi | build
	test "$$(uname -s)-$$(uname -m)" = Darwin-arm64
	codesign --verify ./Nagi
	zip -Xj build/Nagi-1.0-macOS-arm64.zip Nagi
	unzip -t build/Nagi-1.0-macOS-arm64.zip
	unzip -p build/Nagi-1.0-macOS-arm64.zip Nagi | cmp - Nagi
