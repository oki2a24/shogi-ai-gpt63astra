#include "engine.hpp"
using namespace sa;

int main() {
    initBoard();
    initValue();
    initEngine();
    auto engine = std::make_unique<Engine>();
    for (auto sfen : {"7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1","3lkl3/9/3G1G3/9/9/9/9/1p7/K8 b - 1"}) {
        // why: 静止探索の途中で登録した局面でも、入口の再訪で一手詰めを拾う。
        Board b = load(sfen);
        reset(*engine, 2);
        engine->history = {mark(b)};
        engine->quota = 100000;
        engine->nodes = 0;
        visit(*engine,b,-1,0,-inf,inf,0,0,check(b),true);
        auto slot = engine->table.data()+4*(b.id&engine->mask);
        assert(std::any_of(slot,slot+4,[&](const Slot& x){return x.stamp && x.position==b.id;}));
        int result = visit(*engine,b,0,0,-inf,inf,0,0,check(b),true);
        assert(result == mate-1);
        auto move = engine->rows[6].line[0];
        assert(move && lookup(b,usi(move))==move);
        Board child = moved(b,move);
        Batch replies;
        generate(child,replies);
        assert(check(child) && !replies.n);
    }
}
