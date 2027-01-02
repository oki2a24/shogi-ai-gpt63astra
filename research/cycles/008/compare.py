"""使用済みの相振り3開始から、元の響・凪を朔と固定節点で対戦させる。"""
from pathlib import Path
import json
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
import release
from release import cycle

for name in ('Hibiki','Nagi'):
    binaries = [cycle.ROOT/name.lower()/name, cycle.ROOT/'saku/Saku']
    plan = {}
    for index in (305,313,321):
        starts = cycle.schedule(index-7,binaries)
        for side in (0,1):
            meta = starts[index,side]
            meta.update(names=[name+' 1.0','Saku 1.0'],mode='nodes',nodes=160000,ms=10000)
            plan[index,side] = meta
    games = cycle.run(here/(name+'.jsonl'),plan,binaries,'--resume' in sys.argv,
                      player=release.play,batch=6)
    assert len(games)==6
    print(name,[(g['index'],g['candidate'],g['winner'],g['reason']) for g in games])
