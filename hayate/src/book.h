#pragma once
#include "position.h"
#include <unordered_map>
namespace hayate {
/// 同じ局面に合流したときは先に登録した手順を優先する。
class Book {
    std::unordered_map<uint64_t,Move> moves;
public:
    /// 平手から全手順を検証し、手番と持ち駒を含む局面に対応付ける。
    Book();
    /// 登録手が現局面で合法である場合だけ返す。該当なしは0。
    Move probe(const Position& p) const;
    /// 重複を除いた局面数を返す。
    size_t size() const {return moves.size();}
};
}
