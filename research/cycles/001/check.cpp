#include "engine.hpp"
using namespace sa;

int main() {
    initBoard();
    initValue();
    initEngine();
    auto engine = std::make_unique<Engine>();
    Board board = load(flat);
    // why: 世代タグの異なる上下界だけで探索を打ち切ることを防ぐ。
    for (int tag : {1, 0, 63}) {
        reset(*engine, 2);
        engine->generation = 1;
        engine->quota = 10000;
        engine->nodes = 0;
        engine->history = {mark(board)};
        auto& slot = engine->table[4 * (board.id & engine->mask)];
        slot = {board.id, lookup(board, "2g2f"), 20000, 0, 8, uint8_t(4 * tag + 2)};
        int value = visit(*engine, board, 1, 0, 0, 1, 0, 0, check(board), true);
        if (tag == 1) {
            assert(value == 20000 && engine->nodes == 1);
        } else {
            assert(engine->nodes > 1 && value != 20000);
        }
    }
}
