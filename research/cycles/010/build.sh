#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive 791df02 saku | tar -x -C "$work"
python3 - "$work/saku/src" <<'PY'
from pathlib import Path
import sys
for file, old, new in [
    ('engine.hpp','if(checking)reduce--;','if(checking)reduce-=2;'),
    ('saku.cpp','id name Saku 1.0','id name Saku 1.1'),
]:
    path = Path(sys.argv[1])/file
    text = path.read_text()
    assert text.count(old)==1
    path.write_text(text.replace(old,new))
PY
make -s -j3 -C "$work/saku" Saku build/search
"$work/saku/build/search"
