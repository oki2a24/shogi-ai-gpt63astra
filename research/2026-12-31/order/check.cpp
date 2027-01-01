#include "order.hpp"
using namespace sa;

int main(){
    // why: 探索の深さと静止探索の境界で加点が漏れ出さないようにする。
    assert(activeOrder(0,false) && activeOrder(1,false));
    assert(!activeOrder(2,false) && !activeOrder(1,true));
    initBoard();
    auto b=load(flat);
    Move m=lookup(b,"7g7f");
    // why: 加点がある手でも置換表に載っていれば優先度は固定する。
    assert(m && orderBonus(b,m,0)==bonusTable[5] && orderBonus(b,m,0)!=0);
    assert(orderBonus(b,m,m)==0);
}
