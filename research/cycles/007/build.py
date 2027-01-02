"""響1.0から3案を隔離してビルドし、歩打ち判定を検査する。"""
from pathlib import Path
import subprocess
import sys
import tarfile

here = Path(__file__).resolve().parent
work = Path(sys.argv[1]).resolve()


def replace(path, old, new):
    """想定した変更箇所が一つのときだけ置換する。"""
    data = path.read_text()
    assert data.count(old) == 1, old
    path.write_text(data.replace(old, new))


for variant in ('A', 'B', 'AB'):
    folder = work/variant
    folder.mkdir(parents=True)
    with subprocess.Popen(['git', 'archive', '96d09ed', 'hibiki'],
                          cwd=here.parents[2], stdout=subprocess.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout, mode='r|') as archive:
            archive.extractall(folder, filter='data')
        assert proc.wait() == 0
    project = folder/'hibiki'
    replace(project/'src/main.cc', 'id name Hibiki 1.0', 'id name Hibiki 1.1')
    header = project/'src/read.h'
    anchor = 'inline int readNode('
    replace(header, anchor, """
/// 合法な歩打ちで、直前方に相手の駒があるかを返す。
inline bool pawnAttack(const State& s, Action m) {
    return placed(m) && pieceAfter(s,m)==Pawn &&
           (jumps[16*s.side+Pawn][goal(m)] & s.army[1-s.side]);
}

"""+anchor)
    if 'A' in variant:
        line = 'weight=history(m);'
        replace(header, line, line+'\n            if (pawnAttack(s,m)) weight+=1800;')
    if 'B' in variant:
        line = 'reduction=std::clamp(reduction,0,nextDepth-1);'
        replace(header, line, line+'\n            if (reduction>0 && pawnAttack(s,m)) --reduction;')
    subprocess.run(['c++','-std=c++20','-O3','-Isrc',here/'check.cc','-o','check'],
                   cwd=project,check=True)
    subprocess.run(['./check'],cwd=project,check=True)
    subprocess.run(['make','-s','-j2','Hibiki','build/read'],cwd=project,check=True,stdout=sys.stderr)
    subprocess.run(['build/read'],cwd=project,check=True,stdout=sys.stderr)
