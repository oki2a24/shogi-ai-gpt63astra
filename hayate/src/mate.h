#pragma once
#include "search.h"
namespace hayate {
enum class Proof {Mate,Escape,Unknown};

/// 結論が確定した場合だけ詰みの代表手順または不詰を返す。
struct Solution {
    Proof state=Proof::Unknown;
    uint64_t nodes=0;
    std::vector<Move> pv;
};

/// 連続王手だけを攻め手とし、受け手には全合法手を許す証明数探索。
class Mate {
    struct Data;
    std::unique_ptr<Data> data;
public:
    /// 世代を切り替えて繰り返し使える作業領域を確保する。
    Mate();
    /// 探索中の作業領域を解放する。
    ~Mate();
    /// 節点数0は無制限。中断・探索限界を不詰と区別する。
    Solution solve(const Position& p,Time::time_point deadline,const std::atomic<bool>& stop,
                   uint64_t limit=0);
};
}
