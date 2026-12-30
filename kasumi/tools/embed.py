"""学習した整数列をビルド時に埋め込める配列にする。"""
import sys
values = list(map(int,open(sys.argv[1]).read().split()))
assert len(values) in (8192,12288)
for i in range(0,len(values),32):
    print(','.join(map(str,values[i:i+32]))+',')
