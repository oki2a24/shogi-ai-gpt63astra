# 旧版を変更せず、本判定と同じソースを版別に生成する。
CXXFLAGS = -O3 -std=c++20 -Isrc -Wall -Wextra -pthread
SOURCES = $(patsubst ../saku/src/%,src/%,$(wildcard ../saku/src/*))
.PHONY: all test dist
all: Saku
src build:
	mkdir -p $@
src/%: ../saku/src/% Makefile | src
	cp $< $@
src/engine.hpp: ../saku/src/engine.hpp Makefile | src
	sed 's/staticValue-108\*depth/staticValue-132*depth/' $< >$@
src/saku.cpp: ../saku/src/saku.cpp Makefile | src
	sed 's/id name Saku 1.0/id name Saku 1.1/' $< >$@
Saku: $(SOURCES)
	$(CXX) $(CXXFLAGS) src/saku.cpp -o $@
build/%: ../saku/tests/%.cpp $(SOURCES) | build
	$(CXX) $(CXXFLAGS) $< -o $@
build/games build/fit: build/%: ../saku/tools/%.cpp $(SOURCES) | build
	$(CXX) $(CXXFLAGS) $< -o $@
test: Saku build/spec build/checks build/eval build/search build/enumerate-test build/games build/fit
	build/spec
	build/checks
	build/eval
	build/search
	python3 ../saku/tests/league.py test
	python3 ../saku/tests/samples.py
	python3 ../saku/tests/fit.py
	sed 's/id name Saku 1.0/id name Saku 1.1/' ../saku/tests/protocol.py >build/protocol.py
	ENGINE="$(CURDIR)/Saku" PYTHONPATH=../saku/tests python3 build/protocol.py
dist: Saku | build
	test "$$(uname -s)-$$(uname -m)" = Darwin-arm64
	zip -qXj - Saku >build/Saku-1.1-macOS-arm64.zip
	unzip -p build/Saku-1.1-macOS-arm64.zip Saku | cmp Saku -
