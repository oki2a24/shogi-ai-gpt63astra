#include "mate.hpp"
#include <iostream>
#include <cassert>
using namespace nagi;
int main(){
    // why: 王手がない場合、詰みを確認した場合、資源切れを区別する。
    Proof p;
    assert(p.solve(parse(initial),[]{return false;},10000).status==-1);
    // why: 飛車の前の歩が射線上に残る場合は開き王手にならない。
    assert(p.solve(parse("4k4/9/9/9/4P4/9/9/4R4/K8 b - 1"),[]{return false;},1000).nodes==0);
    for(auto [text,n]:{
        std::pair{"7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1",1},
        std::pair{"3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1",3},
        std::pair{"7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1",7},
        std::pair{"8k/1r7/9/9/9/9/9/KPP6/1L7 w gs 1",7}}){
        auto b=parse(text);
        auto r=p.solve(b,[]{return false;},500000);
        std::cout<<r.status<<" 詰み "<<r.moves.size()<<"手 "<<r.nodes<<"節点"<<std::endl;
        assert(r.status==1&&int(r.moves.size())==n);
        for(auto m:r.moves){assert(legal(b,usi(m))==m);play(b,m);}
        Moves replies;
        generate(b,replies);
        assert(checkers(b)&&!replies.n);
    }
    assert(p.solve(parse(initial),[]{return true;},1).status==0);
}
