"""響1.0から3案を隔離してビルドし、優先度を診断する。"""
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
    with subprocess.Popen(['git', 'archive', '39af36d', 'hibiki'],
                          cwd=here.parents[2], stdout=subprocess.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout, mode='r|') as archive:
            archive.extractall(folder, filter='data')
        assert proc.wait() == 0
    project = folder/'hibiki'
    replace(project/'src/main.cc', 'id name Hibiki 1.0', 'id name Hibiki 1.1')
    header = project/'src/read.h'
    if 'A' in variant:
        term = 'w.takes[arriving][target][captured]'
        replace(header, term, term+'/2')
    if 'B' in variant:
        replace(header, 'adequate(s,m,-45)', 'adequate(s,m,0)')
    subprocess.run(['make','-s','-j2','Hibiki','build/read'],cwd=project,check=True,stdout=sys.stderr)
    subprocess.run(['build/read'],cwd=project,check=True,stdout=sys.stderr)
    subprocess.run([sys.executable,'-B',here/'probe.py',project,variant],check=True)
