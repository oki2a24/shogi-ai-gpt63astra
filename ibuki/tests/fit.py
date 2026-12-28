"""検証専用局のラベルだけ変えてもモデルが変化しないか調べる。"""
import subprocess

def fit(data):
    """小標本でも全係数を出力させる。"""
    return subprocess.check_output(['build/fit','3'],input=data,text=True,stderr=subprocess.PIPE)

# why: 検証棋譜から勝敗を学習する実装だと実際より良い結果に見える。
data=subprocess.check_output(['build/generate','7','3','600','2'],text=True).splitlines(True)
data[-1]='9 1 '+data[-1].split(' ',2)[2]
original=fit(''.join(data))
assert original==fit(''.join(data).replace('\n9 1 ','\n9 -1 '))
assert original!=fit(''.join(data[1:]))
print('対局単位の検証分離 OK')
