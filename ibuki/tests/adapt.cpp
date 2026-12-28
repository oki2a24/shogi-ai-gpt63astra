#include "adjust.hpp"
#include <cassert>
#include <iostream>
using namespace ibuki;
int main(){
    // why: 同じ歩形で繰り返す読み落としだけを補正し、手番や対局が違えば引き継がない。
    Feedback fb{};
    Board b=parse(start);
    assert(!fb.read(b));
    for(int i=0;i<80;i++) fb.record(b,600,6);
    int v=fb.read(b);
    assert(v>0&&v<=160);
    b.turn=1;
    assert(!fb.read(b));
    b.turn=0;
    for(int i=0;i<80;i++) fb.record(b,-600,6);
    assert(fb.read(b)<0);
    Feedback next{};
    assert(!next.read(b));
    // why: 王手駒のマス番号で短縮量が変わらないよう王手の有無だけを渡す。
    assert(reduction(3,false,false,bit(79))==reduction(3,false,false,bit(4)));
    assert(reduction(3,false,false,bit(4))==reduction(3,false,false,0)-1);
    std::cout<<"対局内の補正と王手回避の短縮 OK\n";
}
