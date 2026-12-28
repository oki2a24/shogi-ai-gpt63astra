#include "search.hpp"
#include <cassert>
#include <iostream>
using namespace nagi;
int main(){
    // why: 同じ盤面と持駒が4回現れるまで引き分けとしない。王手の継続は反則。
    Trail history;
    for(int i=0;i<3;i++){
        history.push_back({1,true});
        history.push_back({2,false});
    }
    assert(repeat(history,1)==0);
    history.push_back({1,true});
    assert(repeat(history,0)>28000);
    history[2].checked=false;
    assert(repeat(history,0)==drawCode);
    // why: 静かな手に紛れた詰みと、指定された唯一手を落とさない。
    Search ai;
    Limit l;
    l.depth=3;
    auto b=parse("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    auto r=ai.run(b,{},l);
    assert(r.score==mateValue-1&&usi(r.pv[0])=="G*1b");
    b=parse(initial);
    l.nodes=5000;
    l.depth=80;
    r=ai.run(b,{},l,{legal(b,"7g7f")});
    assert(r.used<=5000&&usi(r.pv[0])=="7g7f");
    for(Move m:r.pv){
        assert(legal(b,usi(m))==m);
        play(b,m);
    }
    // why: 取った駒を相手が取り返せる場合の損得を区別する。
    b=parse("k8/9/4p4/4s4/9/4R4/9/9/8K b - 1");
    assert(exchange(b,legal(b,"5f5d"))<0);
    std::cout<<"詰み・反復・候補制限・節点数・交換 OK\n";
}
