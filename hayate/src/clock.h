#pragma once
#include <algorithm>
#include <cstdint>
namespace hayate {
/// 反復終了の目標と探索を必ず打ち切る上限。単位はミリ秒。
struct Allocation {int64_t soft,hard;};

/// 受け取った時間値は0～10億、未指定の固定時間と残り時間は-1とする。
inline Allocation allocate(int fixed,int remain,int byo,int inc,int overhead,int ply){
    int64_t left=std::max(0,remain);
    int64_t available=fixed>=0?fixed:left+byo;
    // 極短時間では原則4分の1を探索に残す。6ms以下では即答も許す。
    int64_t reserve=std::min<int64_t>(overhead,std::max<int64_t>(6,available-available/4));
    int64_t safe=std::max<int64_t>(0,available-reserve);
    if(fixed>=0||!left)return {safe,safe};
    int horizon=std::clamp(52-ply/3,18,44);
    // 加算分は次の着手まで使えないため上限には足さない。
    int64_t target=left/horizon+byo+int64_t(inc)*9/10;
    return {std::min(safe,target),std::min(safe,target+std::min(target*2,left/8))};
}
}
