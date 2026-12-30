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
