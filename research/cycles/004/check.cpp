#include "engine.hpp"
using namespace sa;

int main() {
    initBoard();
    initValue();
    initEngine();
    // why: 失敗が上下に反転しても、成功側の境界を維持し有限回で全幅に達する。
    int lower = 52, upper = 52;
    widen(lower, upper, true);
    assert(lower == 156 && upper == 52);
    widen(lower, upper, false);
    assert(lower == 156 && upper == 156);
    for (int i = 0; i < 10; ++i) {
        widen(lower, upper, true);
        widen(lower, upper, false);
    }
    assert(lower == 2*inf && upper == 2*inf);
    // why: 自玉から2マスの駒打ちだけを優遇し、3マスや盤上の移動は除外する。
    Board b = load("4k4/9/9/9/9/9/9/4G4/4K4 b S 1");
    assert(guardDrop(b, lookup(b, "S*3g")));
    assert(!guardDrop(b, lookup(b, "S*2g")));
    assert(!guardDrop(b, lookup(b, "5h5g")));
}
