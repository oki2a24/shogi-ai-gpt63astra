"""朔1.0から単独・併用の試作と計測専用版を隔離して作る。"""
import json
from pathlib import Path
import subprocess
import sys
import tarfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
WORK = Path(sys.argv[1]).resolve()
HELPERS = """
/// 探索窓から外れた側の幅だけを広げる。
inline void widen(int& lower, int& upper, bool failLow) {
    int& width = failLow ? lower : upper;
    width = std::min(2*inf, width*3);
}

/// 手番側の玉から2マス以内に打つ手を判別する。
inline bool guardDrop(const Board& b, Move m) {
    return drop(m) && dist[dest(m)][b.king[b.turn]] <= 2;
}
"""


def replace(text, old, new):
    """基準の変更箇所が一意であることを確認する。"""
    assert text.count(old) == 1, old
    return text.replace(old, new)


def build(variant, positions):
    """候補のビルド後に別の計測用ヘッダで固定節点の診断を行う。"""
    folder = WORK/variant
    folder.mkdir(parents=True, exist_ok=False)
    with subprocess.Popen(['git', 'archive', '1bd2fb7', 'saku'], cwd=ROOT, stdout=subprocess.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout, mode='r|') as archive:
            archive.extractall(folder, filter='data')
        assert proc.wait() == 0
    project = folder/'saku'
    header = project/'src/engine.hpp'
    code = header.read_text()
    if variant != 'base':
        usi = project/'src/saku.cpp'
        usi.write_text(replace(usi.read_text(), 'id name Saku 1.0', 'id name Saku 1.1'))
        code = replace(code, 'inline int visit(', HELPERS+'inline int visit(')
    if 'A' in variant:
        code = replace(code, 'int delta=d>=5?52:2*inf;', 'int lower=d>=5?52:2*inf, upper=lower;')
        code = replace(code, 'finished.score-delta', 'finished.score-lower')
        code = replace(code, 'finished.score+delta', 'finished.score+upper')
        code = replace(code, 'delta*=3;', 'widen(lower, upper, x<=low);')
    clamp = 'reduce=std::clamp(reduce,0,childDepth-1);'
    if 'B' in variant:
        code = replace(code, clamp, clamp+'\n            if (reduce>0 && quiet && guardDrop(b,m)) --reduce;')
    header.write_text(code)
    if variant == 'AB':
        subprocess.run(['c++', '-O3', '-std=c++20', '-Isrc', HERE/'check.cpp', '-o', 'check'],
                       cwd=project, check=True, stdout=sys.stderr)
        subprocess.run(['./check'], cwd=project, check=True, stdout=sys.stderr)
    subprocess.run(['make', '-s', 'Saku', 'build/search'], cwd=project, check=True, stdout=sys.stderr)
    subprocess.run(['build/search'], cwd=project, check=True, stdout=sys.stderr)

    code = replace(code, 'struct Engine{', 'struct Engine{\n    int lowMiss, highMiss, guarded;')
    code = replace(code, 'Analysis finished{};', 'Analysis finished{}; e.lowMiss=e.highMiss=e.guarded=0;')
    code = replace(code, 'if(x>low&&x<high){',
                   'e.lowMiss += x<=low; e.highMiss += x>=high;\n            if(x>low&&x<high){')
    if 'B' in variant:
        code = replace(code, 'guardDrop(b,m)) --reduce;', 'guardDrop(b,m)) { --reduce; ++e.guarded; }')
    (folder/'engine.hpp').write_text(code)
    measure = (project/'tests/measure.cpp').read_text()
    start = measure.index('        auto ticks=')
    end = measure.index('        std::cout<<std::endl;', start)
    (folder/'measure.cpp').write_text(measure[:start]+'''
        std::cout << e->lowMiss << " " << e->highMiss << " " << a.depth << " " << e->guarded;
''' + measure[end:])
    subprocess.run(['c++', '-O3', '-std=c++20', '-Isaku/src', 'measure.cpp', '-o', 'measure'],
                   cwd=folder, check=True)
    output = subprocess.check_output(['./measure', '160000'], cwd=folder, text=True,
                                     input=''.join(row['opening']+'\n' for row in positions))
    for row, line in zip(positions, output.splitlines(), strict=True):
        print(variant, row['index'], line)


if __name__ == '__main__':
    data = ROOT/'research/2026-12-31/matches/openings.jsonl'
    positions = [r for r in map(json.loads, data.read_text().splitlines()) if 258 <= r['index'] <= 273]
    print('variant index low high depth guarded')
    for variant in ('base', 'A', 'B', 'AB'):
        build(variant, positions)
