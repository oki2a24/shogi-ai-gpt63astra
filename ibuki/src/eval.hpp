#pragma once
#include "board.hpp"

namespace ibuki {
constexpr int value[]={0,100,305,334,475,800,980,540,15000,556,550,550,552,1060,1220};
constexpr int held[]={0,128,349,389,523,856,1050,605,0};
constexpr int gain(int t){return value[t]+held[t&7];}
constexpr int benefit(const Board& b,Move m){
    return gain(b.at(dst(m)))+(plus(m)?value[b.placed(m)]-value[b.at(src(m))]:0);
}
/// 非王手の局面で出力先があれば接触王手と桂打ちによる一手詰めも検査する。
int evaluate(const Board& b,Move* mate=nullptr);
}
