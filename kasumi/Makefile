CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -pthread
build/rules: tests/rules.cpp src/board.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
test: build/rules build/search
	./build/rules
	./build/search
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
