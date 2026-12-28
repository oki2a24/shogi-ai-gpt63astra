#include "search.hpp"
#include <cassert>
#include <iostream>
using namespace ibuki;

int main(){
    // why: 節点制限と途中停止のどちらでも指定範囲の合法手を返す。
    Search engine(2);
    Board p=parse(start);
    Move only=find(p,"7g7f");
    Limits limit;
    limit.nodes=2600;
    auto r=engine.run(p,{},limit,{only});
    assert(r.depth>0&&r.nodes<=limit.nodes&&r.line[0]==only);
    limit.halt=[] {return true;};
    assert(engine.run(p,{},limit,{only}).line[0]==only);
    // why: 静止探索で合駒を落とすと通常探索が偽の詰みを報告し得る。
    limit={};
    limit.depth=4;
    p=parse("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    auto win=engine.run(p,{},limit);
    assert(win.score==Mate-1&&find(p,usi(win.line[0])));
    assert(checkers(play(p,win.line[0])));
    // why: 静止探索の境界で金打ちの詰めろを無視して歩を突くと、次の一手で負ける。
    Board danger=parse("7lk/7p1/p6S1/9/9/9/9/9/K8 w G 1");
    auto ignore=find(danger,"9c9d");
    assert(ignore);
    limit.depth=1;
    auto lost=engine.run(danger,{},limit,{ignore});
    assert(lost.score==2-Mate&&lost.line.size()==2&&usi(lost.line.back())=="G*1b");
    // why: 同一局面を4回たどり、連続王手だけを反則にする。
    for(bool checks:{false,true}){
        Board t=parse(checks?"4k4/4R4/9/9/9/9/9/9/K8 w - 1":"4k4/9/9/9/9/9/9/9/K8 w - 1");
        History h;
        for(int k=0;k<3;k++){
            for(auto m:{"5a4a",checks?"5b4b":"9i8i","4a5a",checks?"4b5b":"8i9i"}){
                assert(repetition(t,h,0)==Fresh);
                h.push_back({t.key,bool(checkers(t))});
                auto a=find(t,m);
                assert(a); t=play(t,a);
            }
        }
        assert(repetition(t,h,0)==(checks?1:0));
        assert(repetition(t,h,1)==Fresh);
    }
    // why: 駒を差し出しても同所で取り返されなければ交換損にはならない。
    Board f=parse("k8/9/4p4/9/4R4/9/9/9/K8 b - 1");
    assert(exchange(f,find(f,"5e5c+"))>=200);
    std::cout<<"探索・反復・制限・交換 OK\n";
}
