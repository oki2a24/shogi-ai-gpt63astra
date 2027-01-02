#!/bin/sh
# 朔1.0の探索資源を一種類ずつ毎手消去し、既知の敗戦分岐を調べる。
set -eu
repo=$(pwd)
work=$1
for variant in base tt history; do
    mkdir -p "$work/$variant"
    git archive 77d30c4 saku | tar -x -C "$work/$variant"
done
python3 - "$work" <<'PY'
from pathlib import Path
import sys

root = Path(sys.argv[1])
changes = {
    'tt': '    std::fill(e.table.begin(), e.table.end(), Slot{});\n',
    'history': ''.join(f'    std::memset(e.{field}, 0, sizeof(e.{field}));\n'
                       for field in ('route', 'link', 'snatch', 'change'))
               + '    for (auto& row : e.rows) row.cuts[0] = row.cuts[1] = 0;\n',
}
for name, change in changes.items():
    path = root / name / 'saku/src/engine.hpp'
    base = path.read_text()
    line = '    Analysis finished{};\n'
    assert base.count(line) == 1
    path.write_text(base.replace(line, line + change))
PY
for variant in base tt history; do
    make -C "$work/$variant/saku" Saku >&2
    python3 -B - "$work/$variant/saku" "$repo" <<'PY' > "$work/$variant.txt"
from pathlib import Path
import sys

trial, repo = map(Path, sys.argv[1:])
sys.path.insert(0, str(repo/'saku/tests'))
import history

history.events.home = trial
history.test_history()
PY
done
cmp "$work/base.txt" saku/results/history.txt
