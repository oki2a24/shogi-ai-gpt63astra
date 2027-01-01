#pragma once
#include "board.hpp"

namespace sa {
constexpr int bonusTable[18]={
#include "order.inc"
};

/// 初手とその応手の通常探索だけを並べ替える。
inline bool activeOrder(int height, bool quietSearch){
    return height<=1 && !quietSearch;
}

/// 置換表の手には加点せず、他の手だけ両玉までの距離に応じて並べ替える。
inline int orderBonus(const Board& b, Move m, Move first){
    if(m==first)return 0;
    auto bucket=[&](int side){
        int d=dist[dest(m)][b.king[side]];
        return (d>=3)+(d>=5);
    };
    return bonusTable[9*int(drop(m))+3*bucket(b.turn)+bucket(b.turn^1)];
}

#ifdef ORDER_MEASURE
/// 計測実行時だけ、最初の反復の全候補と再探索数を保持する。
struct OrderTrace {
    std::vector<std::pair<Move,int>> original;
    std::vector<Move> moves;
    int rechecks=0, raises=0;
};
inline OrderTrace trace;
#endif
}
