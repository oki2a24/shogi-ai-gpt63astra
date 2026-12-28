#pragma once
#include "board.hpp"
#include <functional>
#include <vector>

namespace ibuki {
enum Answer{Unknown,No,Yes};
/// 全応手に対する結論と、最長の抵抗を選んだ代表手順。
struct Proof{
    Answer state=Unknown;
    int nodes=0;
    std::vector<Move> line;
};
Proof solve(const Board& b,const std::function<bool()>& stop,int cap);
}
