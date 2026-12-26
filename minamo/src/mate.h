#pragma once
#include "core.h"

namespace minamo {
/// 詰みの証明、全ての王手の否定、または未決着。
enum class Verdict { Won, Escaped, Pending };

/// 証明に用いた代表手順と検査した局面数。
struct Proof {
    Verdict verdict=Verdict::Pending;
    std::vector<Move> pv;
    uint64_t nodes=0;
};

Proof prove(const State& s,std::span<const Visit> past,Clock::time_point until,
            const std::atomic<bool>& stop,int horizon=63);
}
