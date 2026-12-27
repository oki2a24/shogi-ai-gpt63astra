#pragma once
#include "search.hpp"

namespace dawn {
/// 未解決は時間切れ、深さ制限、節点制限を含む。
enum class Verdict {Unknown, Mate, Escape};
/// 全応手に対する証明と、最も長い抵抗の一例。
struct Proof {
    Verdict verdict=Verdict::Unknown;
    std::vector<Move> line;
    int nodes=0;
};
/// 攻方の王手と玉方の合法応手をたどって詰みの証明を試みる。
Proof solve(const Board&,const Path&,const std::function<bool()> &abort,int capacity=1200000);
}
