#pragma once
#include "rules.hpp"
#include <vector>

namespace dawn {
constexpr int FeatureCount=4096;
inline constexpr int16_t weights[FeatureCount]={
#include "model.inc"
};
/// 手番から見た基本点と符号付きの補正特徴を分けて返す。
int extract(const Board&,std::vector<int16_t>&);
}
