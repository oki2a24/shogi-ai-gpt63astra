#include "search.hpp"
#include <cassert>
#include <iostream>
using namespace dawn;

void cycles() {
    // why: 同一局面の3回目で千日手とせず、仮想パスより前の記録も混ぜない。
    Path h{{1,false}};
    for (int i=0;i<3;i++) {
        assert(repetition(h)==Repeat::None);
        h.insert(h.end(),{{2,false},{3,false},{4,false},{1,false}});
    }
    assert(repetition(h)==Repeat::Draw);
    assert(repetition(h,1)==Repeat::None);
    // why: 連続して王手をかけた側だけが負け、途中で途切れれば通常の千日手。
    for (int i=1;i<=11;i+=2) h[i].checked=true;
    assert(repetition(h)==Repeat::Loss);
    h[7].checked=false;
    assert(repetition(h)==Repeat::Draw);
    for (int i=0;i<=12;i+=2) h[i].checked=true;
    assert(repetition(h)==Repeat::Win);
}

void actualHistory() {
    // why: 棋譜を進めるときの王手記録が1手ずれると、反則側と勝者が逆になる。
    Board b=read("4k4/5R3/9/9/9/9/9/9/K8 b - 1");
    Path path={{b.key,false}};
    for (int i=0;i<3;i++) {
        assert(repetition(path)==Repeat::None);
        for (auto text:{"4b5b","5a4a","5b4b","4a5a"}) {
            auto m=findMove(b,text);
            assert(m);
            b=play(b,m);
            path.push_back({b.key,bool(b.check)});
        }
    }
    assert(repetition(path)==Repeat::Loss);
    Search ai(1);
    Limits l; l.depth=2;
    assert(ai.run(b,path,l).score==-Mate);
}

void tactics() {
    // why: 通常探索でも詰みを得点と手順の両方で確かめ、反則の歩打ちを選ばせない。
    Search ai(2);
    Limits l; l.depth=3;
    auto p=read("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    auto r=ai.run(p,{},l);
    assert(r.score==Mate-1 && r.pv.size()==1);
    auto child=play(p,r.pv[0]);
    List replies; generate(child,replies);
    assert(!replies.size && child.check);
    assert(ai.run(child,{},l).pv.empty());
    // why: 根で手を制限した結果が次回の通常探索を汚さないことを確認する。
    l.restricted=true;
    l.candidates={findMove(p,"9i8h")};
    auto limited=ai.run(p,{},l);
    assert(!limited.pv.empty() && limited.pv[0]==l.candidates[0]);
    l.restricted=false;
    assert(ai.run(p,{},l).score==Mate-1);
}

void limits() {
    // why: 読みを打ち切っても最後の完了深さと合法な手順を返す。
    Search ai(2);
    Limits l; l.nodes=20000;
    Board b=read(Start);
    int last=0;
    auto r=ai.run(b,{},l,[&](const Result &x){assert(x.depth==++last);});
    assert(last>=2 && last==r.depth && r.nodes==20000 && r.pv.size()>=2);
    for (auto m:r.pv) {
        assert(findMove(b,notation(m))==m);
        b=play(b,m);
    }
    l.nodes=1;
    auto quick=ai.run(b,{},l);
    assert(quick.pv.size()==1 && findMove(b,notation(quick.pv[0])));
    l.restricted=true;
    assert(ai.run(b,{},l).pv.empty());
}

int main() {
    cycles(); actualHistory(); tactics(); limits();
    std::cout<<"探索・連続王手・中断 OK\n";
}
