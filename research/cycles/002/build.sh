#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive 551b03a saku | tar -x -C "$work"
python3 - "$work/saku/src" <<'PY'
from pathlib import Path
import sys

src = Path(sys.argv[1])
for name, old, new in [
    ('engine.hpp', 'if(found&&abs(tt)<29000', 'if(found&&(dst->stamp>>2)==e.generation&&abs(tt)<29000'),
    ('saku.cpp', 'id name Saku 1.0', 'id name Saku 1.1'),
]:
    path = src/name
    source = path.read_text()
    assert source.count(old) == 1
    path.write_text(source.replace(old, new))
PY
c++ -std=c++20 -O3 -I"$work/saku/src" research/cycles/002/check.cpp -o "$work/check"
"$work/check"
make -C "$work/saku" Saku build/search
"$work/saku/build/search"
