#pragma once
#include "position.h"
namespace hayate {
// 成駒を取ると持ち駒に戻るのは生駒。手の並べ替えと交換値判定で共用する。
constexpr int BoardValue[16]={0,100,304,344,490,555,825,992,20000,568,552,549,553,0,1125,1310};
constexpr int InHand[9]={0,109,340,392,538,607,920,1118,0};
constexpr int swing(int t){return BoardValue[t]+InHand[base(t)];}
int evaluate(const Position& p);
}
