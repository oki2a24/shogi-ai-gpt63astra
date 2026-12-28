#pragma once
#include "board.hpp"
namespace nagi {
constexpr int value[16]={0,100,302,334,452,535,835,985,16000,558,551,550,555,0,1115,1300};
constexpr int pocket[8]={0,122,326,372,498,595,908,1090};
inline int gain(int p){return value[p]+(p==K?0:pocket[base(p)]);}
inline int profit(const Board& b,Move m){
    return gain(kind(b.sq[to(m)]))+((m&Plus)?value[after(b,m)]-value[piece(b,m)]:0);
}
constexpr int dimensions=15360;
extern const int16_t weights[dimensions];
/// 手番からの正負を番号に持たせる疎な特徴ベクトル。
struct Features {
    int16_t ids[576];
    int n=0;
};
int extract(const Board&,Features&);
int evaluate(const Board&,Move* finish=nullptr);
}
