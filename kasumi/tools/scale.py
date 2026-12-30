"""駒の基本価値を維持し、手番点の過大評価を抑える候補を作る。"""
import sys
w=list(map(int,open(sys.argv[1]).read().replace(',',' ').split()))
w[0]=15
for i in range(1,len(w)):
    w[i]=round(w[i]*(.4 if i<16 else .82))
print(*w)
