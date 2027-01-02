#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive 7e4090f saku | tar -x -C "$work"
python3 - "$work/saku/src" "$2" <<'PY'
from pathlib import Path
import sys
changes = {
    'a': ('value.hpp', 'hand?14:5', 'hand?21:5'),
    'b': ('engine.hpp', 'staticValue-108*depth', 'staticValue-132*depth'),
}
assert sys.argv[2] in ('a','b','ab')
for file, old, new in [changes[k] for k in sys.argv[2]] + [
    ('saku.cpp','id name Saku 1.0','id name Saku 1.1'),
]:
    path = Path(sys.argv[1])/file
    text = path.read_text()
    assert text.count(old)==1
    path.write_text(text.replace(old,new))
PY
make -s -j3 -C "$work/saku" Saku build/search build/eval
"$work/saku/build/search"
"$work/saku/build/eval"
