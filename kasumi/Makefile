.PHONY: all test learn-test dist
all: Kasumi
Kasumi: src/main.cpp src/search.hpp src/board.hpp src/eval.hpp src/first.inc
	$(CXX) $(CXXFLAGS) -DKASUMI_MODEL='"first.inc"' $< -o $@
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -pthread
build/rules: tests/rules.cpp src/board.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
test: Kasumi build/rules build/search build/equality
	./build/rules
	./build/search
	./build/equality > build/equality.txt
	python3 tests/usi.py
	python3 tests/gui.py
	python3 tests/league.py
build/search: tests/search.cpp src/search.hpp src/board.hpp src/eval.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
build/games: tools/games.cpp src/search.hpp src/board.hpp src/eval.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
build/fit: tools/fit.cpp src/eval.hpp src/board.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
learn-test: build/games build/fit
	build/games 0 60 160 > build/sample
	build/games 0 60 160 | cmp - build/sample
	build/fit 2 < build/sample > build/probe
	test $$(wc -w < build/probe) -eq 8192
build/equality: tests/equality.cpp src/eval.hpp src/board.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
build/perft: tests/perft.cpp src/board.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
dist: Kasumi
	mkdir -p build
	cp Kasumi build/Kasumi
	touch -t 202612300000 build/Kasumi
	cd build && zip -X -q -j Kasumi-1.0-macOS-arm64.zip Kasumi
	unzip -p build/Kasumi-1.0-macOS-arm64.zip Kasumi | cmp - Kasumi
