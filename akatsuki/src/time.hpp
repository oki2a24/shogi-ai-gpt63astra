#pragma once
#include <algorithm>
namespace dawn {
/// ミリ秒単位で受け取った手番側の時計。
struct Clock {
    long long remain=0,increment=0,byoyomi=0,fixed=-1;
};
/// 次の反復を控える時刻と現在の反復を中断する時刻。
struct Budget {
    long long soft,hard;
};

/// 加算前の残高を限度とし、切れ負けでは通信時間を先の手数分も残す。
inline Budget budget(Clock t,int overhead,int ply) {
    using I=long long;
    I available=t.fixed>=0?t.fixed:t.remain+t.byoyomi;
    if (available<=6) return {0,0};
    I usable=available-std::min<I>(overhead,available*3/4);
    if (t.fixed>=0) return {usable,usable};
    int horizon=std::clamp(52-ply/4,24,46);
    if (!t.increment&&!t.byoyomi) {
        I reserve=std::max(0,260-ply)*2;
        I share=std::max<I>(0,usable-reserve)/horizon;
        return {share,std::min(usable,2*share+1)};
    }
    I period=t.byoyomi+t.increment;
    I base=period-std::min<I>(overhead,period*3/4);
    I target=base+t.remain/horizon;
    return {std::min(target,usable),std::min(usable,base+3*t.remain/horizon+1)};
}
}
