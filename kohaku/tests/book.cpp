#include "shogi.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <sstream>

using namespace shogi;

namespace {
Position after(const std::string& line) {
    Position p;
    if (!parse_sfen(START,p)) std::abort();
    std::istringstream stream(line);
    std::string text;
    while (stream >> text) {
        Moves moves;
        generate(p,moves);
        auto it=std::find_if(moves.begin(),moves.end(),[&](Move m) { return usi(m)==text; });
        if (it==moves.end()) {
            std::cerr << "テスト局面の非合法手 " << text << '\n';
            std::abort();
        }
        play(p,*it);
    }
    return p;
}

void main_line() {
    // why: 平手から角交換後の駒組みまで両者の着手が合法で、必ず探索に戻る。
    auto p=after("");
    assert(usi(book(p))=="7g7f");
    int ply=0;
    while (Move m=book(p)) {
        Moves legal;
        generate(p,legal);
        assert(std::find(legal.begin(),legal.end(),m)!=legal.end());
        play(p,m);
        ++ply;
        assert(ply<100);
    }
    assert(ply>=24);
    assert(p.hand[BLACK][B] && p.hand[WHITE][B]);
}

void transposition() {
    // why: 飛車先と角道を突く順序が入れ替わっても角換わりへの進行は同じになる。
    auto p=after("2g2f 8c8d 7g7f 8d8e");
    auto q=after("7g7f 8c8d 2g2f 8d8e");
    assert(usi(book(p))=="8h7g");
    assert(book(p)==book(q));
    assert(usi(book(after("7g7f 8c8d 2g2f 3c3d")))=="2f2e");
}

void branches() {
    // why: 相掛かり・横歩取り・矢倉・四間飛車の各分岐で応手を持たせる。
    assert(usi(book(after("2g2f 8c8d 2f2e 8d8e")))=="6i7h");
    assert(usi(book(after("7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d")))=="2h2d");
    assert(usi(book(after("7g7f 8c8d 6g6f 3c3d")))=="7i6h");
    assert(usi(book(after("7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 8b4b")))=="5i6h");
}

void tactical_safety() {
    // why: ２六に飛車がいるとき８六に後手の飛車を出せば横からただで取られる。
    auto a=after("2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d P*2c 2d2f 8e8f 8g8f");
    Move reply=book(a);
    assert(!reply || usi(reply)!="8b8f");
    // why: ８筋に歩がない横歩取りで角を動かす前に飛車の侵入を防ぐ。
    auto b=after("7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f "
                 "8g8f 8b8f 2d3d 2b3c 3d3f 8f8d 3f2f 3a2b");
    assert(usi(book(b))=="P*8g");
    // why: ３二銀で２二角の守りが外れたら角成を優先する。
    assert(usi(book(after("7g7f 3c3d 2g2f 3a3b")))=="8h2b+");
}

void out_of_book() {
    // why: 未登録の局面で別の局面の手を返すと持ち時間を使った探索が失われる。
    assert(book(after("5i4h 5a4b 4h3h"))==0);
}
}

int main() {
    main_line();
    transposition();
    branches();
    tactical_safety();
    out_of_book();
    std::cout << "定跡テスト OK\n";
}
