"""既存の候補生成に対して基準と試作の優先度を全件照合する。"""
from pathlib import Path
import json
import subprocess
import sys

here = Path(__file__).resolve().parent
project = Path(sys.argv[1]).resolve()
variant = sys.argv[2]
header = (project/'src/read.h').read_text()
anchor = '        }else if(m==a->killer[0]'
assert header.count(anchor) == 1
# why: 履歴の符号や静止探索への交換判定の混入も含め、変更した優先度を独立に照合する。
probe = """
            int priorBonus = w.takes[arriving][target][captured];
            int original = 900000 + 14*gain(s,m) - value[arriving] + priorBonus;
            bool eligible = !quietSearch && stake(arriving)>gain(s,m);
            if (eligible && !adequate(s,m,-45)) original -= 1100000;
            int diff = weight - original;
            int historyDelta = half ? -((priorBonus + (priorBonus>0) - (priorBonus<0))/2) : 0;
            bool shifted = strict && eligible && adequate(s,m,-45) && !adequate(s,m,0);
            if (diff != historyDelta - (shifted ? 1100000 : 0)) std::abort();
            historyChanges += historyDelta != 0;
            exchangeChanges += shifted;
            both += shifted && historyDelta != 0;
"""
header = header.replace(anchor, probe+anchor)
prefix = f"""inline constexpr bool half = {int('A' in variant)}, strict = {int('B' in variant)};
inline int historyChanges=0, exchangeChanges=0, both=0;
"""
(project/'read.h').write_text(prefix+header)
bench = (project/'tests/bench.cc').read_text()
bench = bench.replace('clear(*w,64);','clear(*w,64); historyChanges=exchangeChanges=both=0;')
bench = bench[:bench.index('        double cpu=')] + '''
        std::cout << historyChanges << " " << exchangeChanges << " " << both << std::endl;
    }
}
'''
(project/'probe.cc').write_text(bench)
subprocess.run(['c++','-std=c++20','-O3','-Isrc','probe.cc','-o','probe'],cwd=project,check=True)
source = here.parents[1]/'2026-12-31/matches/openings.jsonl'
rows = [r for r in map(json.loads,source.read_text().splitlines()) if 258 <= r['index'] <= 273]
assert len(rows) == 16
out = subprocess.check_output([project/'probe','60000'],text=True,
                              input=''.join(r['opening']+'\n' for r in rows))
for row, counts in zip(rows,out.splitlines(),strict=True):
    print(variant,row['index'],counts)
