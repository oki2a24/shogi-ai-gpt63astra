#include "shogi.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>

using namespace shogi;

namespace {

Position load(const std::string& sfen) {
    Position p;
    if (!parse_sfen(sfen, p)) {
        std::cerr << "不正なテスト局面 " << sfen << '\n';
        std::abort();
    }
    return p;
}

Move find_move(const Position& p, const std::string& text) {
    Moves moves;
    generate(p, moves);
    for (Move m : moves)
        if (usi(m) == text) return m;
    std::cerr << "テスト手順に非合法手 " << text << '\n';
    std::abort();
}

void interrupt_test() {
    // why: 思考時間がない場合も探索の未完了を投了と取り違えない。
    Position p = load(START);
    Limits limits;
    limits.allowed = {find_move(p, "7g7f")};
    std::atomic<bool> stop{true};
    Result r = search(p, {}, limits, stop);
    assert(r.best == limits.allowed.front() && r.nodes == 0);
    stop = false;
    limits.hard = Clock::now();
    r = search(p, {}, limits, stop);
    assert(r.best == limits.allowed.front() && r.nodes == 0);
    limits.hard = Clock::time_point::max();
    limits.nodes = 53;
    r = search(p, {}, limits, stop);
    assert(r.best == limits.allowed.front());
    assert(r.nodes > 0 && r.nodes <= limits.nodes);
}

void pv_test() {
    // why: 読み筋は合法手列であり、中断時は直近の完了した反復を採用する。
    Position p = load(START);
    Limits limits;
    limits.depth = 5;
    std::atomic<bool> stop{false};
    int depth = 0;
    Move last = 0;
    auto report = [&](const Result& r) {
        assert(r.depth > depth);
        depth = r.depth;
        assert(!r.pv.empty() && r.best == r.pv.front());
        last = r.best;
        Position q = p;
        for (Move m : r.pv) {
            assert(find_move(q, usi(m)) == m);
            play(q, m);
        }
        if (depth == 3) stop = true;
    };
    Result r = search(p, {{p.key, false}}, limits, stop, report);
    assert(depth == 3 && r.depth == depth && r.best == last);
}

void mate_test() {
    // why: 金打ちによる即詰みを駒得より優先し、詰まされた側には手を返さない。
    Position p = load("8k/9/7G1/9/9/9/9/9/4K4 b G 1");
    Limits limits;
    limits.depth = 2;
    std::atomic<bool> stop{false};
    Result r = search(p, {}, limits, stop);
    assert(r.score == MATE-1 && drop(r.best));
    play(p, r.best);
    Moves replies;
    generate(p, replies);
    assert(in_check(p) && replies.size == 0);
    r = search(p, {}, limits, stop);
    assert(!r.best && r.score == -MATE);
}

void capture_test() {
    // why: 直後に取り返される歩よりも、ただで取れる飛車を選ぶ。
    Position p = load("8k/9/9/5s3/1r2Rp3/9/9/9/4K4 b - 1");
    Limits limits;
    limits.depth = 2;
    limits.allowed = {find_move(p, "5e4e"), find_move(p, "5e8e")};
    std::atomic<bool> stop{false};
    Result r = search(p, {}, limits, stop);
    assert(usi(r.best) == "5e8e");
}

int repetition(Position p, const std::vector<std::string>& cycle, int rounds) {
    std::vector<Record> history{{p.key, in_check(p)}};
    for (int i=0; i < rounds*4-1; ++i) {
        play(p, find_move(p, cycle[i%4]));
        history.push_back({p.key, in_check(p)});
    }
    Limits limits;
    limits.allowed = {find_move(p, cycle[3])};
    limits.depth = 1;
    std::atomic<bool> stop{false};
    Result r = search(p, history, limits, stop);
    assert(r.best == limits.allowed.front());
    return r.score;
}

void repetition_test() {
    // why: 3回目は駒損を維持し、4回目に初めて通常の千日手を引き分けとする。
    Position p = load("4k4/9/9/1R7/9/9/9/9/4K4 b - 1");
    std::vector<std::string> moves{"5i4i", "5a4a", "4i5i", "4a5a"};
    assert(repetition(p, moves, 2) < 0);
    assert(repetition(p, moves, 3) == 0);
    // why: 同じ局面の4回目が連続王手なら王手をかけた側の負けになる。
    p = load("4k4/9/4R4/9/9/9/9/9/4K4 w - 1");
    assert(repetition(p, {"5a4a", "5c4c", "4a5a", "4c5c"}, 3) < -29000);
}

void transposition_test() {
    // why: 同一局面の再探索では置換表を利用し、前の候補に限定した探索を持ち越さない。
    Position p = load(START);
    Limits limits;
    limits.depth = 4;
    std::atomic<bool> stop{false};
    clear_hash();
    Result cold = search(p, {}, limits, stop);
    Result warm = search(p, {}, limits, stop);
    assert(cold.depth == 4 && warm.depth == 4 && warm.nodes < cold.nodes);
    Move a = find_move(p, "7g7f"), b = find_move(p, "2g2f");
    limits.allowed = {a == warm.best ? b : a};
    assert(search(p, {}, limits, stop).best == limits.allowed.front());
}

void knight_defense_test() {
    // why: 飛車を取ると桂打ちの即詰み。読みの境界でも玉の逃げ道を作る歩を優先する。
    Position p=load("7lk/7np/9/9/9/p8/R8/9/K8 w N 1");
    Limits limits;
    limits.depth=1;
    limits.allowed={find_move(p,"9f9g"),find_move(p,"1b1c")};
    Result r=search(p,{},limits,false);
    assert(usi(r.best)=="1b1c");
}

void slider_defense_test() {
    // why: 飛角香の接触王手は合駒ができない。駒得を諦めて打ち場所を塞ぐ必要がある。
    for (auto t:{"R","B","L"}) {
        bool bishop=std::string(t)=="B";
        std::string board=bishop ? "3lkn3/3pp4" : "3lkl3/3p1p3";
        Position p=load(board+"/4S4/9/9/p8/R8/9/K8 w "+t+"g 1");
        Limits limits;
        limits.depth=1;
        limits.allowed={find_move(p,"9f9g"),find_move(p,bishop ? "G*4b" : "G*5b")};
        Position q=p;
        play(q,limits.allowed[0]);
        play(q,find_move(q,std::string(t)+(bishop ? "*4b" : "*5b")));
        Moves replies;
        generate(q,replies);
        assert(in_check(q) && !replies.size);
        Result r=search(p,{},limits,false);
        assert(r.best==limits.allowed[1]);
    }
}

void quiet_depth_test() {
    // why: 取り合いの途中に保存した値で、次の探索の入口で調べる桂の即詰みを隠さない。
    Position p=load("6kl1/4S1pn1/9/2P1N4/9/p8/9/9/K8 b BN2p 1");
    Limits limits;
    limits.depth=2;
    limits.allowed={find_move(p,"7d7c+"),find_move(p,"B*9g")};
    clear_hash();
    auto r=search(p,{},limits,false);
    // 角の王手には歩で取るか合駒。いずれも桂打ちを防げない。
    assert(r.best==limits.allowed[1] && r.score==MATE-3);
    assert(r.pv.size()==3);
    for (auto m:r.pv) play(p,find_move(p,usi(m)));
    Moves replies;
    generate(p,replies);
    assert(in_check(p) && !replies.size);
}

void branching_test() {
    // why: 横歩取りで駒取りや成りを総当たりすると、10万ノードでも3手の反復を終えられない。
    Position p = load(START);
    for (auto s : {"7g7f","3c3d","2g2f","8c8d","2f2e","8d8e","6i7h","4a3b",
                   "2e2d","2c2d","2h2d","8e8f","8g8f","8b8f"})
        play(p, find_move(p, s));
    Limits limits;
    limits.depth = 3;
    limits.nodes = 100000;
    std::atomic<bool> stop{false};
    clear_hash();
    Result r = search(p, {}, limits, stop);
    assert(r.depth == 3 && r.nodes <= limits.nodes);
    assert(find_move(p, usi(r.best)) == r.best);
}

void forced_reply_test() {
    // why: 金打ちから玉の2通りの応手を追い、3手詰めを深さ2の反復で読み切る。
    Position p = load("9/8k/6G2/9/9/9/9/9/4K4 b 2G 1");
    Limits limits;
    limits.depth = 2;
    std::atomic<bool> stop{false};
    clear_hash();
    Result r = search(p, {}, limits, stop);
    assert(r.score == MATE-3 && r.pv.size() == 3);
    for (Move m : r.pv) {
        assert(find_move(p, usi(m)) == m);
        play(p, m);
    }
    Moves replies;
    generate(p, replies);
    assert(in_check(p) && replies.size == 0);
}

void selective_test() {
    // why: 静かな分岐を選択的に読み、初期局面で20万ノード以内に7手の反復を終える。
    Position p = load(START);
    Limits limits;
    limits.depth = 7;
    limits.nodes = 200000;
    std::atomic<bool> stop{false};
    clear_hash();
    Result r = search(p, {}, limits, stop);
    assert(r.depth == 7 && r.nodes <= limits.nodes);
    assert(find_move(p, usi(r.best)) == r.best);
}

void defender_test() {
    // why: 角を取ると次に玉頭の金打ちで即詰みになるため、歩で打ち場所を埋める。
    Position p = load("3lkl3/3p1p3/4S4/9/9/9/9/7Br/K8 w Gp 1");
    Limits limits;
    limits.depth = 1;
    limits.allowed = {find_move(p, "1h2h"),find_move(p, "P*5b")};
    Position line = p;
    play(line, limits.allowed.front());
    play(line, find_move(line, "G*5b"));
    Moves replies;
    generate(line, replies);
    assert(!replies.size && in_check(line));
    std::atomic<bool> stop{false};
    clear_hash();
    Result r = search(p, {}, limits, stop);
    assert(r.best == limits.allowed.back() && r.score > -29000);
}

} // namespace

int main() {
    // why: ハッシュ表の再確保、初期化、複数回の探索を実際の手順で検証する。
    resize_hash(1);
    interrupt_test();
    pv_test();
    clear_hash();
    mate_test();
    capture_test();
    resize_hash(2);
    repetition_test();
    branching_test();
    slider_defense_test();
    knight_defense_test();
    quiet_depth_test();
    transposition_test();
    forced_reply_test();
    selective_test();
    defender_test();
    std::cout << "探索テスト成功\n";
}
