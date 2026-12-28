"""隣接する利きの数に正則化を加えられるか検査する。"""
import subprocess

def model(data,smoothing):
    """整数表を比較可能な配列に直す。"""
    text=subprocess.check_output(['build/fit','5','0.56',str(smoothing)],input=data,text=True,stderr=subprocess.PIPE)
    return list(map(int,text.strip().rstrip(',').split(',')))

def roughness(w):
    """盤全体の利きが1マス変わったときの変動を数える。"""
    return sum((w[i+1]-w[i])**2 for i in range(7300,7381))

# why: 数え上げ特徴の隣り合う値同士で不自然な得点差が生じると静かな手を見誤る。
data=subprocess.check_output(['build/generate','7','12','420','2'],text=True)
base=model(data,0)
smooth=model(data,1)
assert len(base)==len(smooth)==9216
assert roughness(smooth)<roughness(base)
print('利きの個数の平滑化 OK')
