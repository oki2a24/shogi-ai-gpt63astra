#pragma once
#include "eval.hpp"
#include <vector>
namespace ibuki {
constexpr int Features=9216;
/// 係数を含まない点数と、手番を符号で表した特徴番号の列。
struct Sample{
    int base;
    std::vector<int16_t> terms;
};
int weight(int feature);
Sample features(const Board& b);
}
