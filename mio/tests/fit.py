"""学習対象と検証対象を別の対局に固定する。"""
import subprocess

def test_split():
    """検証用の勝敗が勾配計算に入っていないことを確かめる。"""
    # why: 教師の変更で検証値は変わるが出力する係数は変わってはならない。
    def fit(id,result):
        # 整数丸めで変化が消えないよう訓練例を複数局与える。
        s=''.join(f"{i*10} 1 7g7f:210 3c3d:-80\n" for i in range(32))
        s+=f"{id} {result} 2g2f:105 8c8d:-20\n"
        return subprocess.run(['build/fit','3','0.8'],input=s,text=True,
                              check=True,capture_output=True)
    a,b=fit(9,1),fit(9,-1)
    assert a.stdout==b.stdout and a.stderr!=b.stderr
    assert any(int(x) for x in a.stdout.replace(',',' ').split())
    import tempfile
    with tempfile.NamedTemporaryFile('w') as coeff:
        coeff.write(a.stdout)
        coeff.flush()
        run=subprocess.run(['build/fit','0','0',coeff.name],text=True,check=True,
                           input='9 1 2g2f:105 8c8d:-20\n',capture_output=True)
        assert run.stderr.splitlines()[-1].split()[-1]==a.stderr.splitlines()[-1].split()[-1]
    print('学習・検証の分離と係数の読込 OK')

if __name__=='__main__':
    test_split()
