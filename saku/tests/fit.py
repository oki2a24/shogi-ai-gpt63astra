"""局番号で分けた検証局が更新に混入しないことを検査する。"""
import subprocess
from tempfile import NamedTemporaryFile

def test_split():
    """同じ学習入力に、異なる検証結果を結合する。"""
    # why: 評価用に残した局のラベルを学習器が参照すると誤差を過小評価する。
    body=''.join(f'{i*10+1} 1 7g7f/80 8c8d/-20 2g2f/100\n' for i in range(64))
    def model(outcome):
        return subprocess.run(['build/fit','6','0.8','0.5'],text=True,capture_output=True,
                              input=body+f'0 {outcome} 7g7f/92\n',check=True)
    x,y=model(1),model(-1)
    assert x.stdout==y.stdout and x.stderr!=y.stderr
    with NamedTemporaryFile(mode='w') as tmp:
        tmp.write(x.stdout)
        tmp.flush()
        data=subprocess.run(['build/fit','0','0','0',tmp.name],input='0 1 7g7f/92\n',
                            capture_output=True,text=True,check=True)
        assert x.stderr.splitlines()[-1]==data.stderr.splitlines()[-1]
    print('局単位の分離と整数係数の往復 OK')

if __name__=='__main__':test_split()
