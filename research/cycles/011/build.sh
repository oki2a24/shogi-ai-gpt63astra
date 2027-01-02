#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
git archive 791df02 saku | tar -x -C "$work"
python3 - "$work/saku/src" "$2" <<'PY'
from pathlib import Path
import sys
changes = {
    'a': ('priority+=2400;', 'priority+=7200;'),
    'b': ('best+gain+205<alpha', 'best+gain+105<alpha'),
}
for file, old, new in [
    ('engine.hpp', *changes[sys.argv[2]]),
    ('saku.cpp','id name Saku 1.0','id name Saku 1.1'),
]:
    path = Path(sys.argv[1])/file
    text = path.read_text()
    assert text.count(old)==1
    path.write_text(text.replace(old,new))
PY
make -s -j3 -C "$work/saku" Saku build/search
"$work/saku/build/search"
