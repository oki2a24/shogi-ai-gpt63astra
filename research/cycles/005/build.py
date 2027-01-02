"""履歴の再計算と候補走査を単独・併用で隔離ビルドする。"""
from pathlib import Path
import subprocess
import sys
import tarfile

here = Path(__file__).resolve().parent
root = here.parents[2]
work = Path(sys.argv[1]).resolve()
helper = """
/// 非空の候補列で最大の優先度を持つ先頭の要素を返す。
inline int* topPriority(int* begin, int* end) {
    if (end-begin < 16) return std::max_element(begin, end);
    int best = *begin;
    for (int* p=begin+1; p!=end; ++p) best = std::max(best, *p);
    return std::find(begin, end, best);
}

"""


def replace(code, before, after):
    """想定した基準ソースの一箇所だけを書き換える。"""
    assert code.count(before) == 1, before
    return code.replace(before, after)


for name in ['base', 'A', 'B', 'AB']:
    folder = work/name
    folder.mkdir(parents=True)
    with subprocess.Popen(['git', 'archive', 'c9e5b0c', 'saku'], cwd=root, stdout=subprocess.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout, mode='r|') as archive:
            archive.extractall(folder, filter='data')
        assert proc.wait() == 0
    project = folder/'saku'
    if name != 'base':
        usi = project/'src/saku.cpp'
        usi.write_text(replace(usi.read_text(), 'id name Saku 1.0', 'id name Saku 1.1'))
    header = project/'src/engine.hpp'
    code = header.read_text()
    if 'A' in name:
        code = replace(code, 'int history=quiet?rankOf(m,k):0;', '''int history=0;
        bool ranked=false;''')
        code = replace(code, 'late=(depth<=7&&quietCount>=quota)', '''if (depth<=4 && quietCount<quota) {
                    history=rankOf(m,k);
                    ranked=true;
                }
                late=(depth<=7&&quietCount>=quota)''')
        code = replace(code, 'if(quiet)reduce-=std::clamp(history/5250,-2,3)+(priority>=600000);',
                       '''if(quiet){
                if (!ranked) history=rankOf(m,k);
                reduce-=std::clamp(history/5250,-2,3)+(priority>=600000);
            }''')
    if 'B' in name:
        code = replace(code, 'inline int visit(', helper+'inline int visit(')
        code = replace(code, 'std::max_element(s->order+i,s->order+list.n)',
                       'topPriority(s->order+i,s->order+list.n)')
    header.write_text(code)
    if 'B' in name:
        subprocess.run(['c++', '-std=c++20', '-O3', '-Isrc', here/'check.cpp', '-o', 'check'],
                       cwd=project, check=True)
        subprocess.run(['./check'], cwd=project, check=True)
    subprocess.run(['make', '-s', '-j3', 'Saku', 'build/measure', 'build/search'], cwd=project, check=True)
    subprocess.run(['build/search'], cwd=project, check=True)
