#include "mate.h"
#include <iostream>
#include <cassert>
#include <random>

using namespace hayate;
namespace {
bool force(const Position& p,int depth,bool offense){
    Moves all;
    generate(p,all);
    if(!all.n)return !offense;
    if(!depth)return false;
    for(Move m:all){
        auto q=p;
        play(q,m);
        if(offense&&!inCheck(q))continue;
        if(force(q,depth-1,!offense)==offense)return offense;
    }
    return !offense;
}
void replay(Position p,const Solution& result){
    // why: 一つの手順だけ偶然詰ます回答を防ぐため、各攻め手に対する別の受けも試す。
    int n=0,len=int(result.pv.size());
    assert(len%2==1);
    for(auto m:result.pv){
        assert(m&&findMove(p,name(m))==m);
        play(p,m);
        if(!(n%2)){
            assert(inCheck(p));
            if(len<=7)assert(force(p,len-1-n,false));
        }
        ++n;
    }
    Moves all;
    generate(p,all);
    assert(!all.n);
}
void puzzles(Mate& mate){
    // why: 打ち歩詰め、合駒、逃げがない初期局面と不詰を切り分ける。
    Position p;
    auto end=Time::time_point::max();
    assert(parse(p,Start));
    assert(mate.solve(p,end,false).state==Proof::Escape);
    assert(parse(p,"7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1"));
    auto one=mate.solve(p,end,false);
    assert(one.state==Proof::Mate && one.pv.size()==1 && name(one.pv[0])=="G*1b");
    replay(p,one);
    assert(parse(p,"3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1"));
    auto three=mate.solve(p,end,false,20000);
    assert(three.state==Proof::Mate && three.pv.size()==3);
    replay(p,three);
    assert(parse(p,"7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1"));
    assert(!force(p,5,true) && force(p,7,true));
    auto seven=mate.solve(p,end,false,30000);
    assert(seven.state==Proof::Mate && seven.pv.size()>=7);
    replay(p,seven);
    std::cout<<"7手詰の解答 "<<seven.pv.size()<<"手 "<<seven.nodes<<"節点\n";
    assert(parse(p,"4k4/9/9/9/9/9/9/9/K8 b RBSGrbsg 1"));
    assert(mate.solve(p,end,false,1).state==Proof::Unknown);
    assert(mate.solve(p,end,true).state==Proof::Unknown);
    assert(mate.solve(p,Time::now(),false).state==Proof::Unknown);
}

void randomPositions(Mate& mate){
    // why: 駒種と玉の位置を変え、単純な全幅3手読みで証明できる詰みを見逃さないか照合する。
    std::mt19937 random(109);
    int found=0;
    for(int i=0;i<100;i++){
        Position p;
        assert(parse(p,"7lk/6pp1/9/9/9/9/9/9/K8 b RGS 1"));
        Moves all;
        generate(p,all);
        play(p,all.data[random()%all.n]);
        Moves escapes;
        generate(p,escapes);
        if(!escapes.n)continue;
        play(p,escapes.data[random()%escapes.n]);
        auto sol=mate.solve(p,Time::time_point::max(),false,5000);
        if(sol.state==Proof::Mate)replay(p,sol);
        if(force(p,3,true)){
            ++found;
            assert(sol.state==Proof::Mate);
        }
    }
    std::cout<<"全幅3手読みで詰み "<<found<<"問\n";
    assert(found>0);
}
}
int main(){
    // why: 同じ作業領域を繰り返し使った場合も以前の結果が漏れないことを確認する。
    Mate mate;
    puzzles(mate);
    randomPositions(mate);
}
