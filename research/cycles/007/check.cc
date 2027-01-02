#include "read.h"
#include <cassert>
using namespace hibiki;

int main() {
    setup();
    prepare();
    tune();
    // why: 先後で進む方向を反転し、味方へのひも付けや別の駒打ちを除く。
    for (auto sfen : {"4k4/9/9/4s4/9/4S4/9/9/4K4 b PG 1",
                      "4k4/9/9/4s4/9/4S4/9/9/4K4 w pg 1"}) {
        State s = decode(sfen);
        auto test = [&](const char* move, bool expected) {
            Action m = legalMove(s, move);
            assert(m && pawnAttack(s,m) == expected);
        };
        test("P*5e", true);
        test("P*4e", false);
        test("G*5e", false);
        test(s.side ? "P*5c" : "P*5g", false);
        test(s.side ? "5d5e" : "5f5e", false);
    }
}
