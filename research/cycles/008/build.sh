#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive f058c2e saku | tar -x -C "$work"
python3 - "$work/saku/src" <<'PY'
from pathlib import Path
import sys
src = Path(sys.argv[1])
for file, old, new in [
    ('engine.hpp','if(found)raw=dst->base;', 'if(found && depth!=0)raw=dst->base;'),
    ('saku.cpp','id name Saku 1.0','id name Saku 1.1'),
]:
    path = src/file
    text = path.read_text()
    assert text.count(old)==1
    path.write_text(text.replace(old,new))
PY
c++ -O3 -std=c++20 -I"$work/saku/src" research/cycles/008/check.cpp -o "$work/check"
"$work/check"
make -s -j3 -C "$work/saku" Saku build/search build/measure
"$work/saku/build/search"
