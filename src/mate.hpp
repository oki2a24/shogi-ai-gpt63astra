#pragma once
#include "shogi.hpp"

namespace shogi {
/// 連続王手の証明結果。上限に達した場合は不詰と区別する。
enum class Proof { Mate, Escape, Unknown };

/// 詰む場合は最長の抵抗に対する代表手順を返す。
struct MateResult {
    Proof status=Proof::Unknown;
    std::vector<Move> line;
    uint64_t nodes=0;
};

MateResult solve_mate(const Position&, int depth, Clock::time_point deadline,
                      const std::atomic<bool>& stop, const std::vector<Record>& history={});
}
