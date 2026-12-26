#include "core.h"
#include <cstdlib>
#include <iostream>

namespace {
using namespace minamo;

#define REQUIRE(expr) do { if (!(expr)) { \
    std::cerr << __FILE__ << ':' << __LINE__ << " 条件不成立 " << #expr << '\n'; \
    std::exit(1); \
} } while (false)

State position(std::string_view sfen) {
    State s;
    REQUIRE(load(sfen,s));
    return s;
}

void readBoard() {
    // why: 9一と1九の取り違え、成駒と持駒の読み落としを検出する。
    State s=position("+r3k4/9/9/9/9/9/9/9/8K w B10P2s 128");
    REQUIRE(s.turn==White && s.king[0]==80 && s.king[1]==4);
    REQUIRE(s.sq[0]==piece(White,Dragon) && s.type[Dragon]==bit(0));
    REQUIRE(s.side[Black]==bit(80) && s.side[White]==(bit(0)|bit(4)));
    REQUIRE(s.stock[0][Pawn]==10 && s.stock[0][Bishop]==1 && s.stock[1][Silver]==2);
    REQUIRE(position("4k4/9/9/9/9/9/9/9/9 b - 1").king[Black]==None);
    REQUIRE((s.key ^ 1)==position("+r3k4/9/9/9/9/9/9/9/8K b B10P2s 7").key);
}

void rejectInvalid() {
    // why: 不正な外部入力が盤外参照や既存の局面の部分更新を招かないようにする。
    State s=position(Initial);
    for (auto bad : {"","9/9/9/9/9/9/9/9/8 b - 1","9/9/9/9/9/9/9/9/9K b - 1",
                     "9/9/9/9/9/9/9/9/9/K8 b - 1","9/9/9/9/9/9/9/9/+K8 b - 1",
                     "9/9/9/9/9/9/9/9/KK7 b - 1","9/9/9/9/9/9/9/9/K8 x - 1",
                     "9/9/9/9/9/9/9/9/K8 b 9999999999999999P 1",
                     "9/9/9/9/9/9/9/9/K8 b K 1","9/9/9/9/9/9/9/9/K8 b 3 1",
                     "9/9/9/9/9/9/9/9/K8 b - -1","9/9/9/9/9/9/9/9/K8 b - 1 X"}) {
        REQUIRE(!load(bad,s));
        REQUIRE(s.key==position(Initial).key && s.king[Black]==76);
    }
}

void checkMoveText() {
    // why: 盤上の着手、成り、後手の駒打ちをすべて先手から見たUSI表記にする。
    REQUIRE(notation(encode(56,47))=="7g7f");
    REQUIRE(notation(encode(64,16,true))=="8h2b+");
    REQUIRE(notation(encode(80+Knight,80))=="N*1i");
}

void compare(const State& s,std::string_view sfen) {
    auto expected=position(sfen);
    REQUIRE(s.turn==expected.turn && s.key==expected.key);
    for (int i=0;i<81;i++) REQUIRE(s.sq[i]==expected.sq[i]);
    for (int i=0;i<15;i++) REQUIRE(s.type[i]==expected.type[i]);
    for (int c=0;c<2;c++) {
        REQUIRE(s.side[c]==expected.side[c] && s.king[c]==expected.king[c]);
        for (int t=1;t<=Gold;t++) REQUIRE(s.stock[c][t]==expected.stock[c][t]);
    }
}

void updatePosition() {
    // why: 成駒の捕獲、玉移動、駒打ちのたびに盤面と反復判定用のキーを同期させる。
    auto s=position("8k/9/2+p6/3B5/9/9/9/9/K8 b P 1");
    apply(s,encode(30,20,true));
    compare(s,"8k/9/2+B6/9/9/9/9/9/K8 w 2P 2");
    apply(s,encode(8,17));
    compare(s,"9/8k/2+B6/9/9/9/9/9/K8 b 2P 3");
    apply(s,encode(80+Pawn,36));
    compare(s,"9/8k/2+B6/9/P8/9/9/9/K8 w P 4");
}
}

int main() {
    // why: 最適化ビルドでも検査を省略せず、失敗を終了コードに反映する。
    readBoard();
    rejectInvalid();
    checkMoveText();
    updatePosition();
}
