"""保存した自己対局ZIPを展開せず別実装の審判で1手ずつ再生する。"""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent/'minamo/tests'))
from referee import Position
from match import History


def verify(file):
    """番号、勝敗の形式、着手、千日手以降の余分な手、学習対象の件数を調べる。"""
    # why: 学習器と同じルール判定だけでは、教師棋譜に含まれる反則や局面ずれを検出できない。
    expected = 0
    samples = [0, 0]
    with zipfile.ZipFile(file) as archive:
        for part in ('games-a', 'games-b', 'games-c'):
            raw = archive.read(part)
            outcomes = Counter()
            replies = 0
            for line in raw.splitlines():
                number, outcome, *steps = line.decode().split()
                assert int(number) == expected and int(outcome) in (-1, 0, 1)
                assert len(steps) <= 240
                outcomes[int(outcome)] += 1
                pos = Position()
                visits = History(pos)
                for i, entry in enumerate(steps):
                    m, label = entry.split(',')
                    if int(label) != 30000:
                        assert abs(int(label)) < 4200
                        if not pos.checked():
                            samples[expected % 10 == 9] += 1
                    pos = pos.play(m)
                    repeated = visits.add(pos)
                    if repeated is not None:
                        assert i == len(steps)-1
                    replies += 1
                expected += 1
            print(part, sha256(raw).hexdigest(), dict(outcomes), replies, '着手', flush=True)
    assert expected == 25000
    print('学習・検証の局面数', *samples)


if __name__ == '__main__':
    verify(sys.argv[1] if len(sys.argv) > 1 else ROOT/'build/Akatsuki-1.0-training.zip')
