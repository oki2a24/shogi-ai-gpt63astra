#pragma once
#include "shogi.hpp"
#include <algorithm>

namespace shogi {
/// USIから渡される時計。単位はミリ秒、-1は未指定。
struct TimeControl {
    int remaining[2]{-1,-1};
    int increment[2]{};
    int byoyomi=0;
    int movetime=-1;
};

/// 次の深さに進む目安と探索を打ち切る時刻までのミリ秒。
struct Budget { int soft, hard; };

/// 手番側の残り時間と秒読みだけを支出上限とする。加算は配分の目安にのみ使う。
inline Budget budget(const TimeControl& t, int side, int ply, int overhead) {
    const int bank=std::max(0,t.remaining[side]);
    const int byo=t.byoyomi;
    const int fixed=t.movetime;
    const int total=fixed>=0 ? fixed : bank+byo;
    // ごく短い秒読みでも余白を残し、設定値が大きすぎる場合は上限を設ける。
    const int margin=std::min(overhead,std::max(8,total/5));
    const int usable=std::max(0,total-margin);
    if (fixed>=0 || bank==0) return {usable,usable};

    const int left=std::clamp(48-ply/4,16,42);
    const int aim=bank/left+byo+t.increment[side]*4/5;
    const int soft=std::clamp(aim-margin, std::min(usable,5), usable);
    const int hard=std::min(usable,soft*2+soft/2);
    return {soft,hard};
}
}
