#include "board.hpp"
#include <cassert>
#include <iostream>
using namespace ibuki;

uint64_t perft(const Board& p,int d){
    Moves list;
    generate(p,list);
    if(d==1) return list.n;
    uint64_t count=0;
    for(auto m:list) count+=perft(play(p,m),d-1);
    return count;
}

int main(int argc,char**){
    // why: 誤った成りや王手回避は初手の一致だけでは見つからない。
    uint64_t expected[]={1,30,900,25470,719731,19861490,547581517};
    Board p=parse(start);
    for(int i=1;i<=(argc>1?6:4);i++){
        auto n=perft(p,i);
        std::cout<<i<<"手 "<<n<<std::endl;
        assert(n==expected[i]);
    }
    // why: 打ち歩詰めの禁止を金打ちに広げない。
    Board t=parse("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    assert(!find(t,"P*1b") && find(t,"G*1b"));
    // why: 行き所、二歩、任意成り、強制成りを分ける。
    t=parse("k8/4P4/9/6S2/9/9/9/9/K8 b PNL 1");
    assert(!find(t,"P*5e") && !find(t,"N*6b") && !find(t,"L*1a"));
    assert(find(t,"P*6b") && find(t,"3d3c") && find(t,"3d3c+"));
    assert(!find(t,"5b5a") && find(t,"5b5a+"));
    // why: ピンのある金は横へ動くと自玉を王手にさらす。
    t=parse("k3r4/9/9/9/9/9/9/4G4/4K4 b - 1");
    assert(!find(t,"5h4h") && find(t,"5h5g"));
    // why: 敵陣の玉を枚数と点数から除外する。
    assert(declare(parse("RBGSKGSBR/PP7/9/9/9/9/9/9/4k4 b 2P 1")));
    assert(!declare(parse("RBGSKGSBR/PP7/9/9/9/9/9/9/4k4 b P 1")));
    // why: 局面識別子の経路依存は千日手と置換表を壊す。
    for(auto m:{"7g7f","3c3d","8h2b+","3a2b"}){
        assert(find(p,m));
        p=play(p,find(p,m));
    }
    assert(p.key==parse("lnsgkg1nl/1r5s1/pppppp1pp/6p2/9/2P6/PP1PPPPPP/7R1/LNSGKGSNL b Bb 5").key);
    for(auto bad:{"","9/9/9/9/9/9/9/9/9 b 25P 1","9/9/9/9/9/9/9/9/9 z - 1"}){
        try { parse(bad); assert(false); } catch(const std::invalid_argument&){}
    }
}
