#include "board.hpp"
#include <cassert>
#include <iostream>
using namespace nagi;
static uint64_t countTree(const Board& b,int d){
    Moves moves;
    generate(b,moves);
    if(d==1) return moves.n;
    uint64_t total=0;
    for(int i=0;i<moves.n;i++){
        Board c=b;
        play(c,moves.m[i]);
        total+=countTree(c,d-1);
    }
    return total;
}
static void restrictions(){
    // why: 打ち歩詰めだけを禁じ、逃走路がある歩打ちと金打ちを許す。
    auto b=parse("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    assert(!legal(b,"P*1b") && legal(b,"G*1b"));
    assert(legal(parse("8k/7p1/7S1/9/9/9/9/9/K8 b P 1"),"P*1b"));
    // why: 二歩・強制成りと自玉の素抜きを区別する。
    b=parse("4r3k/P8/2P6/9/4G4/9/9/9/4K4 b PN 1");
    assert(!legal(b,"P*7d") && !legal(b,"N*2b") && legal(b,"N*2c"));
    assert(!legal(b,"9b9a") && legal(b,"9b9a+"));
    assert(legal(b,"7c7b") && legal(b,"7c7b+"));
    assert(!legal(b,"5e4e") && legal(b,"5e5d"));
    // why: 先手の宣言は28点以上で、敵陣の玉以外が10枚必要。
    assert(declareWin(parse("KRRBB4/PPPPPP3/9/9/9/9/9/9/8k b 2G 1")));
    assert(!declareWin(parse("KRRBB4/PPPPPP3/9/9/9/9/9/9/8k b G 1")));
}
int main(int argc,char**){
    // why: 初期局面の手の漏れと手の重複を既知の総数で発見する。
    uint64_t known[]={1,30,900,25470,719731,19861490,547581517};
    for(int d=1;d<=(argc>1?6:4);d++){
        auto n=countTree(parse(initial),d);
        std::cout<<d<<"手 "<<n<<std::endl;
        assert(n==known[d]);
    }
    restrictions();
}
