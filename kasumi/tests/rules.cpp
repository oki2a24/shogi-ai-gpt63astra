#include "../src/board.hpp"
#include <cassert>
long countMoves(const Board& p,int d){
    if(!d)return 1;
    long n=0;
    for(int m:legal(p)) n+=countMoves(play(p,m),d-1);
    return n;
}
int main(){
    // why: 平手からの既知の総数で手番、遮蔽、成りの漏れを検出する。
    Board p=parse(start);
    assert(countMoves(p,4)==719731);
    // why: 逃げ場を塞ぐ金がある場合だけ歩打ちが反則になる。
    assert(!findMove(parse("3lkl3/9/4G4/9/9/9/9/9/K8 b P 1"),"P*5b"));
    assert(findMove(parse("3lkl3/9/9/9/9/9/9/9/K8 b P 1"),"P*5b"));
    assert(!findMove(parse("4k4/9/9/9/4P4/9/9/9/K8 b P 1"),"P*5d"));
    assert(!findMove(parse("k8/4P4/9/9/9/9/9/9/K8 b - 1"),"5b5a"));
    assert(findMove(parse("k8/4P4/9/9/9/9/9/9/K8 b - 1"),"5b5a+"));
    // why: 王手中の宣言と点数不足を除外する。
    assert(declare(parse("RBGGKGGLL/PP7/9/9/9/9/9/9/4k4 b RB2P 1")));
    assert(!declare(p));
    cout<<"perft(4) 719731 OK\n";
}
