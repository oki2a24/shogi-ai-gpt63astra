#include "score.h"
#include <cassert>
#include <random>
using namespace hibiki;
int main(){
    setup();prepare();
    // why: 特徴抽出時の加算と高速な事前計算の差は棋力に直接影響する。
    std::mt19937 rng(914);
    State s=decode(start);
    for(int n=0;n<2400;n++){
        Sample trace;
        int predicted=score(s,&trace);
        int total=trace.fixed;
        for(int id:trace.terms)total+=(id>0?1:-1)*parameters[abs(id)];
        assert(predicted==total&&total==score(s));
        List legal;list(s,legal);
        if(!legal.size||n%170==169)s=decode(start);
        else s=play(s,legal.items[rng()%legal.size]);
    }
    // why: 盤を回転し手番も替えた局面では、同じ側が飛車を持つ。
    auto b=decode("5k3/9/9/9/9/9/9/9/3K5 b R 1");
    auto w=decode("5k3/9/9/9/9/9/9/9/3K5 w r 1");
    assert(score(b)==score(w)&&score(b)>0);
    std::cout<<"評価の一致2400局面と反転を確認\n";
}
