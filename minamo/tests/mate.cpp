#include "mate.h"
#include <algorithm>
#include <cassert>
#include <iostream>

using namespace minamo;
namespace {
State position(std::string_view text) {
    State s;
    assert(load(text,s));
    return s;
}

Proof solve(const State& s,int bound) {
    auto proof=prove(s,{},Clock::now()+std::chrono::seconds(3),false,bound);
    if (proof.verdict==Verdict::Won) {
        State p=s;
        assert(!proof.pv.empty() && int(proof.pv.size())<=bound);
        for (Move move:proof.pv) {
            List options;
            legal(p,options);
            assert(std::find(options.begin(),options.end(),move)!=options.end());
            apply(p,move);
            if (p.turn!=s.turn) assert(checked(p));
        }
        List reply;
        legal(p,reply);
        assert(reply.count==0 && checked(p));
    } else assert(proof.pv.empty());
    return proof;
}

void mateAndFoul() {
    // why: 玉頭を守る銀がある場合に、合法な金打ちと反則の歩打ちを区別する。
    State s=position("7lk/7p1/7S1/9/9/9/9/9/9 b GP 1");
    auto proof=solve(s,1);
    assert(proof.verdict==Verdict::Won && notation(proof.pv.front())=="G*1b");
    assert(solve(position("7lk/7p1/7S1/9/9/9/9/9/9 b P 1"),1).verdict!=Verdict::Won);
    assert(solve(position("9/9/9/9/9/9/1s7/1P7/KL7 w gp 1"),1).verdict==Verdict::Won);
}

void jail() {
    // why: 飛車で角を取る王手に対して、守備側に持駒があるので合駒を必ず読まなければならない。
    State s=position("3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1");
    assert(solve(s,1).verdict==Verdict::Pending);
    auto proof=solve(s,3);
    assert(proof.verdict==Verdict::Won && proof.pv.size()==3);
    assert(notation(proof.pv[1])=="L*5b");
}

void escape() {
    // why: 攻方に王手なしなら不詰、途中打ち切りの場合は未決着とする。
    auto s=position(Initial);
    assert(solve(s,7).verdict==Verdict::Escaped);
    assert(prove(s,{},Clock::now(),false).verdict==Verdict::Pending);
    assert(prove(s,{},Clock::time_point::max(),true).verdict==Verdict::Pending);
    assert(solve(position("4k4/9/9/9/9/9/9/9/4K4 b S 1"),5).verdict!=Verdict::Won);
}

// 全合法手から王手だけを選び直す小さな全幅探索。証明数や専用生成器には依存しない。
bool exhaustive(const State& s,int remaining,bool attacker) {
    List all;
    legal(s,all);
    if (!all.count) return !attacker && checked(s);
    if (!remaining) return false;
    for (Move m:all) {
        State next=s;
        apply(next,m);
        if (attacker && !checked(next)) continue;
        if (exhaustive(next,remaining-1,!attacker)==attacker) return attacker;
    }
    return !attacker;
}

void compare() {
    // why: 受け方の持駒や退路が異なる場合に、代表手順以外の逃れを見落とさない。
    int wins=0,escapes=0;
    for (auto board:{"3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8",
                     "7lk/7p1/7S1/9/9/9/9/9/8K",
                     "3pk4/3p5/4S4/9/9/9/9/9/K8",
                     "8k/6g2/6N2/9/9/9/9/9/K8",
                     "9/9/9/9/9/5s3/8K/6P2/4k4"}) {
        bool white=board[0]=='9';
        for (auto hand:{"-","R","B","S","G","N","P","l","p","Gg","Rp","Bs"}) {
            std::string stock=hand;
            if (white) for (auto& c:stock) if (c!='-') c^=32;
            State s=position(std::string(board)+(white ? " w " : " b ")+stock+" 1");
            assert(!attacked(s,s.king[s.turn^1],s.turn));
            bool expected=exhaustive(s,3,true);
            expected ? ++wins : ++escapes;
            auto proof=solve(s,3);
            assert((proof.verdict==Verdict::Won)==expected);
        }
    }
    assert(wins && escapes);
}

void shortFinish() {
    // why: 3手で詰む局面で、先に発見した長い追い回しを読み筋にしない。
    auto s=position("+R1sgk2+Ll/4p1g2/p1ppLp2p/4Ks3/9/2g6/P+rG2+b2P/2P3s2/8L w BS4NP8p 82");
    assert(!exhaustive(s,1,true) && exhaustive(s,3,true));
    auto answer=solve(s,63);
    assert(answer.verdict==Verdict::Won && answer.pv.size()==3);
}

void repeated() {
    // why: 履歴上で4度目になる中間局面を通る詰み筋を勝ちと誤判定しない。
    State s=position("3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1");
    std::vector<Visit> history;
    List list;
    legal(s,list,Gen::Checks);
    for (Move m:list) {
        State child=s;
        apply(child,m);
        for (int i=0;i<3;++i) history.push_back({child.key,true});
    }
    history.push_back({s.key,false});
    assert(prove(s,history,Clock::time_point::max(),false,3).verdict!=Verdict::Won);
}
}

int main() {
    // why: 両手番、片玉、受けのある問題、中断を同一の公開APIで検証する。
    mateAndFoul();
    jail();
    escape();
    repeated();
    shortFinish();
    compare();
    std::cout<<"詰み証明 OK\n";
}
