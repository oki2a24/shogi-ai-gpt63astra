#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive d33fd5f saku | tar -x -C "$work"
python3 - "$work/saku/src/engine.hpp" <<'PY'
from pathlib import Path
import sys
path = Path(sys.argv[1])
source = path.read_text()
old = 'flag=found?dst->stamp&3:0;'
assert source.count(old) == 1
path.write_text(source.replace(old, 'flag=found&&(dst->stamp>>2)==e.generation?dst->stamp&3:0;'))
PY
c++ -std=c++20 -O3 -I"$work/saku/src" research/cycles/001/check.cpp -o "$work/check"
"$work/check"
make -C "$work/saku" Saku build/search
"$work/saku/build/search"
