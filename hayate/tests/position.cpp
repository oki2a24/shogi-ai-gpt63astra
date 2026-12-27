#include "position.h"
#include <iostream>
#include <cassert>
#include <random>
#include <algorithm>
using namespace hayate;

namespace {
Position read(std::string_view sfen) {
    Position p;
    assert(parse(p,sfen));
    return p;
}

void positions() {
    // why: 手番、駒の成りと持駒を読み落とすと同一局面の判定が壊れる。
    Position p=read(Start);
    assert(p.cell[0]==(16|L) && p.cell[10]==(16|B) && p.cell[70]==B);
    assert(p.king[0]==76 && p.king[1]==4);
    auto key=p.id;
    for (auto invalid:{"9/9/9/9/9/9/9/9/9 b - 1","k8/9/9/9/9/9/9/9/8K b 19P 1",
                       "k8/9/9/9/9/9/9/9/8K b K 1","2k6/9/9/9/9/9/9/9/8K w 99999999r 0",
                       "k8/9/9/9/9/9/9/9/7+GK b - 1","k8/9/9/9/9/9/9/9/8K x - 1"}) {
        assert(!parse(p,invalid) && p.id==key);
    }
    for (auto m:{"7g7f","3c3d","8h2b+","3a2b","B*3e"}) {
        auto a=findMove(p,m);
        assert(a && name(a)==m);
        play(p,a);
        Position q=read(sfen(p));
        assert(p.id==q.id && p.turn==q.turn && p.side[0]==q.side[0] && p.side[1]==q.side[1]);
    }
    assert(p.hand[0][B]==0 && p.hand[1][B]==1 && p.cell[38]==B);
}

void constraints() {
    // why: 二歩、打ち歩詰め、行き所のない駒、ピン、非強制の不成を区別する。
    auto p=read("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    assert(!findMove(p,"P*1b") && findMove(p,"G*1b"));
    p=read("8k/9/9/9/9/9/4P4/9/K8 b PNLS 1");
    assert(!findMove(p,"P*5f") && findMove(p,"P*1b"));
    assert(!findMove(p,"N*2b") && !findMove(p,"L*2a") && findMove(p,"N*2c"));
    p=read("4r3k/1P7/6P2/9/9/9/9/4S4/4K4 b - 1");
    assert(!findMove(p,"5h4g") && findMove(p,"5h5g"));
    assert(!findMove(p,"8b8a") && findMove(p,"8b8a+"));
    assert(findMove(p,"3c3b") && findMove(p,"3c3b+"));
    assert(declareWin(read("K8/LLLLSSSSG/4G4/9/9/9/9/9/8k b 2RB3P 1")));
    assert(!declareWin(read("K8/LLLLSSSSG/4G4/9/9/9/9/9/8k b 2RB2P 1")));
}

void modes() {
    // why: 王手と静止探索の専用生成は全合法手を適用した結果と一致する必要がある。
    std::mt19937 rng(2771);
    for(int game=0;game<80;game++){
        auto p=read(Start);
        for(int ply=0;ply<160;ply++){
            Moves all,checks,forcing;
            generate(p,all);
            // why: 探索から渡す王手駒の集合を使っても合法手の順序と件数を変えない。
            Moves cached;
            generateKnown(p,cached,All,checkers(p));
            assert(cached.n==all.n);
            for(int j=0;j<all.n;j++)assert(cached.data[j]==all.data[j]);
            generate(p,checks,Checks);
            generate(p,forcing,Tactics);
            int c=0,t=0;
            bool checked=inCheck(p);
            for(auto m:all){
                auto child=p;
                play(child,m);
                assert(!threatened(child,p.turn));
                if(inCheck(child)){ assert(checks.contains(m)); ++c; }
                if(checked || up(m) || p.cell[to(m)]){assert(forcing.contains(m));++t;}
            }
            assert(c==checks.n && t==forcing.n);
            if(!all.n)break;
            play(p,all.data[rng()%all.n]);
            assert(read(sfen(p)).id==p.id);
        }
    }
}

uint64_t count(const Position& p,int depth) {
    Moves moves;
    generate(p,moves);
    if(depth==1)return moves.n;
    uint64_t total=0;
    for(auto m:moves){
        auto q=p;
        play(q,m);
        total+=count(q,depth-1);
    }
    return total;
}
}

int main(int argc,char**) {
    // why: 平手からの既知の手列数で両手番の生成漏れや重複を検出する。
    positions();
    constraints();
    modes();
    constexpr uint64_t totals[]={1,30,900,25470,719731,19861490,547581517};
    for(int d=1;d<=(argc>1?6:4);d++){
        auto n=count(read(Start),d);
        std::cout<<"perft "<<d<<" "<<n<<std::endl;
        assert(n==totals[d]);
    }
}
