#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive 021f58d saku saku-1.1 | tar -x -C "$work"
make -s -C "$work/saku-1.1" Saku
cp "$work"/saku-1.1/src/* "$work/saku/src/"
python3 - "$work/saku/src" "$2" <<'PY'
from pathlib import Path
import sys
width = {'wide':80, 'narrow':32}[sys.argv[2]]
for file, old, new in [
    ('engine.hpp','d>=5?52:2*inf',f'd>=5?{width}:2*inf'),
    ('saku.cpp','id name Saku 1.1','id name Saku 1.2'),
]:
    path = Path(sys.argv[1])/file
    text = path.read_text()
    assert text.count(old)==1
    path.write_text(text.replace(old,new))
PY
make -s -j3 -C "$work/saku" Saku build/search build/eval
"$work/saku/build/search"
"$work/saku/build/eval"
