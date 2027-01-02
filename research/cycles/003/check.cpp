#include "engine.hpp"
using namespace sa;

int main() {
    initBoard();
    initValue();
    initEngine();
    auto engine = std::make_unique<Engine>();
    Board board = load(flat);
    for (int tag : {1, 0, 63}) {
        for (int bound : {20, -20, 20000}) {
            reset(*engine, 2);
            engine->generation = 1;
            engine->quota = 10000;
            engine->nodes = 0;
            engine->history = {mark(board)};
            auto& slot = engine->table[4 * (board.id & engine->mask)];
            slot = {board.id, lookup(board, "2g2f"), int16_t(bound), 0, 8,
                    uint8_t(4 * tag + (bound > 0 ? 2 : 1))};
            int value = visit(*engine, board, 1, 0, 0, 1, 0, 0, check(board), true);
            if (tag == 1) {
                // why: 同世代の上下界なら直接打ち切れる。
                assert(value == bound && engine->nodes == 1);
            } else if (bound == 20000) {
                // why: 古い下界でも静的評価の補正による枝刈りは残す。
                assert(engine->nodes == 1 && value > 1 && value != bound);
            } else {
                // why: 補正だけで枝刈りできない小さな上下界なら子を読む。
                assert(engine->nodes > 1);
            }
        }
    }
}
