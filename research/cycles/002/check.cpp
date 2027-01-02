#include "engine.hpp"
using namespace sa;

int main() {
    initBoard();
    initValue();
    initEngine();
    auto engine = std::make_unique<Engine>();
    Board board = load(flat);
    for (int tag : {1, 0, 63}) {
        for (int depth : {8, 0}) {
            reset(*engine, 2);
            engine->generation = 1;
            engine->quota = 10000;
            engine->nodes = 0;
            engine->history = {mark(board)};
            auto& slot = engine->table[4 * (board.id & engine->mask)];
            slot = {board.id, lookup(board, "2g2f"), 20000, 0,
                    uint8_t(depth), uint8_t(4 * tag + 2)};
            int value = visit(*engine, board, 1, 0, 0, 1, 0, 0, check(board), true);
            // why: 十分深い下界による直接の打ち切りは世代を問わず許す。
            if (depth >= 1) {
                assert(value == 20000 && engine->nodes == 1);
            } else if (tag == 1) {
                // why: 同世代なら浅い下界も静的評価の補正に使う。
                assert(engine->nodes == 1 && value > 1 && value != 20000);
            } else {
                // why: 古く浅い下界だけでは子を読まずに打ち切れない。
                assert(engine->nodes > 1);
            }
        }
    }
}
