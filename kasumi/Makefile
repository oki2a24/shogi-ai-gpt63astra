CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -pthread
build/rules: tests/rules.cpp src/board.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
test: build/rules
	./build/rules
