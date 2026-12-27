#pragma once
#include "rules.hpp"
#include <string_view>
#include <vector>
namespace dawn {
/// 自作手順を平手からのUSI列で返す。
const std::vector<std::string_view> &openings();
/// 開始から40手未満で盤面・持駒・手番に一致する定跡手を返す。未登録は0。
Move book(const Board&);
}
