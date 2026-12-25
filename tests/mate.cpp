#include "mate.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
using namespace shogi;

static MateResult solve(const std::string& sfen, int depth) {
    Position p;
    assert(parse_sfen(sfen,p));
    auto result=solve_mate(p,depth,Clock::now()+std::chrono::seconds(2),false);
    if (result.status==Proof::Mate) {
        for (auto m:result.line) {
            Moves list;
            generate(p,list);
            assert(std::find(list.begin(),list.end(),m)!=list.end());
            play(p,m);
            if (p.side==WHITE) assert(in_check(p));
        }
        Moves list;
        generate(p,list);
        assert(in_check(p) && list.size==0);
    }
    return result;
}

static void one_move() {
    // why: 玉頭の金は支えがあれば詰み、同じ形の歩打ちは反則となる。
    auto r=solve("3lkl3/3p1p3/4S4/9/9/9/9/9/K8 b G 1",1);
    assert(r.status==Proof::Mate && r.line.size()==1 && usi(r.line[0])=="G*5b");
    assert(solve("3lkl3/3p1p3/4S4/9/9/9/9/9/K8 b P 1",1).status!=Proof::Mate);
}

static void interpose() {
    // why: 飛車で銀を取る王手には金の合駒が可能。さらに桂の利きでその金を取れば詰む。
    const char* s="3lkl3/3p1p3/4s4/4RN3/9/9/9/9/K8 b g 1";
    assert(solve(s,1).status==Proof::Unknown);
    auto r=solve(s,3);
    assert(r.status==Proof::Mate && r.line.size()==3);
    assert(usi(r.line[1])=="G*5b");
}

static void repeated_blocks() {
    // why: 5七の歩を飛車で取れば、合駒は5六から5二まで最大5回。全ての取り返しを読む。
    auto r=solve("3lkl3/3p1p3/9/5N3/9/9/4p4/4R4/K8 b 2l3n4s4g2br 1",11);
    assert(r.status==Proof::Mate && r.line.size()<=11 && !r.line.empty());
}

static void third_occurrence() {
    // why: 現局面の出現は3回目まで合法。過去の千日手判定が根の詰みを妨げてはいけない。
    Position p;
    assert(parse_sfen("3lkl2g/3p1p3/4S4/9/9/9/9/9/K8 b G 1",p));
    std::vector<Record> history{{p.key,false}};
    for (int i=0;i<2;++i) {
        for (const char* text:{"9i8i","1a2a","8i9i","2a1a"}) {
            Moves moves;
            generate(p,moves);
            auto found=std::find_if(moves.begin(),moves.end(),[&](Move m){return usi(m)==text;});
            assert(found!=moves.end());
            play(p,*found);
            history.push_back({p.key,in_check(p)});
        }
    }
    auto r=solve_mate(p,1,Clock::time_point::max(),false,history);
    assert(r.status==Proof::Mate && usi(r.line.front())=="G*5b");
}

static void escapes() {
    // why: 王手がない場合と、王手の後に逃げ道がある場合を誤って詰みとしない。
    assert(solve(START,5).status==Proof::Escape);
    assert(solve("4k4/9/9/9/9/9/9/9/K8 b G 1",3).status!=Proof::Mate);
}

static void interrupt() {
    // why: 時間切れや外部停止は不詰の証明にならない。
    Position p;
    assert(parse_sfen(START,p));
    assert(solve_mate(p,9,Clock::now(),false).status==Proof::Unknown);
    assert(solve_mate(p,9,Clock::time_point::max(),true).status==Proof::Unknown);
}

int main() {
    one_move();
    interpose();
    repeated_blocks();
    third_occurrence();
    escapes();
    interrupt();
    std::cout << "mate: OK\n";
}
