"""学習用の局を独立した検証用の局から隔離する。"""
import subprocess
import tempfile

def test_weights():
    """末尾0の局の勝敗が学習結果を変えないことを調べる。"""
    # why: 検証局の棋譜が更新に使われれば学習の改善を過大に見積もる。
    learn=''.join(f"{10*i+1} 1 7g7f:126 3c3d:-12 2g2f:82\n" for i in range(36))
    def train(y):
        return subprocess.run(['build/train','4','0.7','0.4'],input=learn+f'0 {y} 7g7f:225\n',
                              capture_output=True,check=True,text=True)
    a,b=train(1),train(-1)
    assert a.stdout==b.stdout and a.stderr!=b.stderr
    assert max(map(int,a.stdout.replace(',',' ').split()))>0
    with tempfile.NamedTemporaryFile('w') as file:
        file.write(a.stdout)
        file.flush()
        replay=subprocess.run(['build/train','0','0','0',file.name],input='0 1 7g7f:225\n',
                              capture_output=True,check=True,text=True)
        assert replay.stderr.splitlines()[-1]==a.stderr.splitlines()[-1]
    print('対局分割・整数係数の検証成功')

if __name__=='__main__':
    test_weights()
