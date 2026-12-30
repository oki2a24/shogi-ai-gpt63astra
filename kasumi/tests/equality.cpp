#include "../src/eval.hpp"
#include <cassert>
#include <random>
int main(){
    // why: 玉が端にいる時も特徴の列挙と評価値がずれないことを確かめる。
    mt19937 rng(123);
    for(int& w:weights)w=int(rng()%31)-15;
    Board p=parse(start);
    for(int i=0;i<5000;i++){
        vector<int> ids;
        int v=evaluate<true>(p,&ids);
        for(int id:ids)v+=(id*p.s>0?1:-1)*weights[abs(id)-1];
        assert(v==evaluate(p));
        cout<<v<<"\n";
        auto moves=legal(p);
        p=moves.empty()||i%180==179?parse(start):play(p,moves[rng()%moves.size()]);
    }
}
