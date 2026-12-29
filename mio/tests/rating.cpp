#include "rating.hpp"
#include <random>
#include <cassert>
using namespace mio;
int main(){
    // why: 学習時の特徴抽出と実戦の事前計算が食い違えば検証値を再現できない。
    init(); prepare();
    Pos p=parse(initial);
    std::mt19937 dice(31);
    for(int n=0;n<1600;n++){
        Trace t;
        int v=rate(p,&t);
        assert(v==rate(p));
        int sum=t.base;
        for(int j:t.list)sum+=(j>0?1:-1)*weight[abs(j)];
        assert(sum==v);
        Moves l;generate(p,l);
        if(!l.n||n%180==179)p=parse(initial);
        else p=next(p,l.a[dice()%l.n]);
    }
    // why: 手番を維持したまま飛車の保有側を逆にしたときの符号を検査する。
    assert(rate(parse("4k4/9/9/9/9/9/9/9/4K4 b R 1"))>0);
    assert(rate(parse("4k4/9/9/9/9/9/9/9/4K4 b r 1"))<0);
    std::cout<<"評価の一致 1600局面\n";
}
