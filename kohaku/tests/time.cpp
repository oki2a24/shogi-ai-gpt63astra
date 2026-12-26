#include "time_control.hpp"
#include <cassert>
#include <iostream>
using namespace shogi;

static void exhausted_clock() {
    // why: 秒読みも切れた局面で既定思考時間を使うと即座に時間切れになる。
    TimeControl t;
    t.remaining[0]=0;
    t.increment[0]=1000;
    assert(budget(t, BLACK, 60, 80).hard == 0);
    t.byoyomi=1000;
    auto b=budget(t, BLACK, 60, 80);
    assert(700 <= b.soft && b.soft <= b.hard && b.hard <= 920);
}

static void sides_and_increments() {
    // why: 相手の残り時間や未獲得の加算分を使ってはいけない。
    TimeControl t;
    t.remaining[BLACK]=300000;
    t.remaining[WHITE]=150;
    t.increment[WHITE]=5000;
    auto w=budget(t, WHITE, 1, 80);
    auto b=budget(t, BLACK, 1, 80);
    assert(w.hard < 150 && b.soft > 1000 && b.hard < 30000);
    t.increment[BLACK]=3000;
    assert(budget(t, BLACK, 1, 80).soft > b.soft);
}

static void fixed_time() {
    // why: 固定時間には時計配分を適用せず通信の余裕だけを残す。
    TimeControl t;
    t.movetime=500;
    auto b=budget(t, WHITE, 80, 60);
    assert(b.soft == 440 && b.hard == 440);
    t.movetime=30;
    assert(budget(t, BLACK, 1, 80).hard < 30);
}

static void ranges() {
    // why: 短い持ち時間でも負の値や時間上限の逆転を防ぐ。
    for (int i=0;i<=10000;++i) {
        TimeControl t;
        t.remaining[0]=i;
        t.byoyomi=i%97;
        t.increment[0]=1234;
        auto b=budget(t, BLACK, 170, 100);
        assert(0<=b.soft && b.soft<=b.hard && b.hard<=i+t.byoyomi);
    }
}

int main() {
    exhausted_clock();
    sides_and_increments();
    fixed_time();
    ranges();
    std::cout << "time: OK\n";
}
