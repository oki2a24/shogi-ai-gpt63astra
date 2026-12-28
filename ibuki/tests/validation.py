"""検証用の対局だけで全候補係数を同じ条件で比べる。"""
import subprocess

def run(paths,data):
    """標準入力は棋譜、引数は整数化した係数ファイル。"""
    return subprocess.run(['build/validation']+paths,input=data,text=True,capture_output=True)

if __name__=='__main__':
    # why: 検証記録のラベルのみを集計し、係数ファイルの不足は拒否する必要がある。
    data=subprocess.check_output(['build/generate','8','2','600','1'],text=True)
    only=data.splitlines(True)[1]
    a=run(['src/weights.inc'],data)
    b=run(['src/weights.inc'],only)
    assert a.returncode==0 and a.stdout==b.stdout and 'src/weights.inc' in a.stdout
    assert run(['tests/starts.txt'],only).returncode!=0
    print('同一集合による比較 OK')
