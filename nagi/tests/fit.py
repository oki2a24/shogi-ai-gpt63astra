"""教師の検証ラベルだけを書き換え、係数と検証損失への影響を分けて調べる。"""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]

def test_split():
    """番号が9で終わる対局の勝敗は学習係数に影響させない。"""
    # why: 検証用局面を学習に使うと予測精度を過大に見積もる。
    binary=root/'build/fit'
    assert binary.exists(),'学習器が未実装'
    def run(validation,training):
        """2局だけのデータで分離を検査する。"""
        data=f'8 {training} 7g7f:80 3c3d:10\n9 {validation} 2g2f:52\n'
        result=subprocess.run([binary,'3','0.60'],input=data,capture_output=True,text=True,check=True)
        assert len(result.stdout.strip().strip(',').split(','))>100
        return result.stdout,result.stderr
    a,b=run(1,1)
    c,d=run(-1,1)
    e,_=run(1,-1)
    assert a==c and a!=e and b!=d
    print('学習用・検証用の分離 OK')
if __name__=='__main__':
    test_split()
