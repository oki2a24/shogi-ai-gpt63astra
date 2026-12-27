#pragma once
#include "rules.hpp"

namespace dawn {
constexpr int material[]={0,100,300,340,445,810,975,535,20000,550,555,555,555,1090,1250};
constexpr int pocket[]={0,122,330,395,520,905,1100,615};
constexpr int exchange(int k) {return material[k]+pocket[k&7];}
constexpr int bonus(int k) {return material[k+8]-material[k];}
/// 手番から見た局面の価値を歩100点で返す。
int value(const Board&);
}
