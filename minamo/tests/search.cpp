#include "../src/core.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace minamo;

namespace {
const std::atomic<bool> running{false};

void require(bool ok,const char* message) {
    if (!ok) {
        std::cerr<<message<<'\n';
        std::exit(1);
    }
}

State position(std::string_view sfen) {
    State s;
    require(load(sfen,s),"テスト用の局面を読み込めない");
    return s;
}

Move moveOf(const State& s,std::string_view name) {
    List moves;
    legal(s,moves);
    for (Move m:moves) if (notation(m)==name) return m;
    std::cerr<<"合法手に含まれない "<<name<<'\n';
    std::exit(1);
}

void mate() {
    // why: 王手の静止探索で回避手の有無を調べないと頭金を見逃す。
    auto s=position("4k4/9/4G4/9/9/9/9/9/4K4 b G 1");
    Limits l;
    l.depth=1;
    auto a=search(s,{},l,running);
    require(a.best==moveOf(s,"G*5b") && a.score==Mate-1,"一手詰の評価が違う");
    apply(s,a.best);
    a=search(s,{},l,running);
    require(!a.best && a.score==-Mate,"詰まされた局面で指し手を返した");
}

void forcedReply() {
    // why: 王手への唯一の応手の直後に、駒を取らない詰みが残ることがある。
    auto s=position("4ks3/2B6/4G4/9/9/9/9/9/4K4 b GP 1");
    Limits l;
    l.depth=1;
    l.allowed={moveOf(s,"P*5b")};
    auto a=search(s,{},l,running);
    require(a.score==Mate-3 && a.pv.size()==3 && notation(a.pv[1])=="4a5b"
            && notation(a.pv[2])=="G*4b","銀を動かしたあとの金打ちを見逃した");
}

void immobile() {
    // why: 王手がかかっていなくても指せる手がなくなれば手番側の負けになる。
    auto s=position("4k4/2B3B2/9/4G4/9/9/9/9/4K4 b - 1");
    Limits l;
    l.depth=1;
    l.allowed={moveOf(s,"5d5c")};
    auto a=search(s,{},l,running);
    require(a.score==Mate-1,"相手の合法手がない局面を駒得だけで評価した");
}

void threat() {
    // why: 唯一の候補に相手の頭金が続けば、１手の探索でも詰めろを検出したい。
    auto s=position("4k4/9/4G3p/9/9/9/9/9/4K4 w G 1");
    Limits l;
    l.depth=1;
    l.allowed={moveOf(s,"1c1d")};
    auto a=search(s,{},l,running);
    require(a.score==-Mate+2 && a.pv.size()==2 && notation(a.pv[1])=="G*5b",
            "相手の一手詰を見逃した");
}

void recapture() {
    // why: 見かけの駒得で探索を打ち切ると、金で守られた歩に飛車を捨てる。
    auto s=position("4k4/9/4g4/4p4/4R4/9/9/9/4K4 b - 1");
    Limits l;
    l.depth=1;
    l.allowed={moveOf(s,"5e5d"),moveOf(s,"5e4e")};
    require(search(s,{},l,running).best==l.allowed[1],"飛車の取り返しを見逃した");
}

void interrupted() {
    // why: 持ち時間や探索数が尽きても、指定手の中から合法手を返す必要がある。
    auto s=position(Initial);
    Limits l;
    Move m=moveOf(s,"7g7f");
    l.allowed={encode(80,0),m};
    l.nodes=1;
    auto a=search(s,{},l,running);
    require(a.nodes==1 && a.best==m,"ノード上限または候補制限を超えた");
    l.nodes=0;
    a=search(s,{},l,std::atomic<bool>{true});
    require(!a.nodes && a.best==m,"停止済みの探索で不正な応答");
    l.hard=Clock::now();
    a=search(s,{},l,running);
    require(!a.nodes && a.best==m,"期限後も探索を開始した");
}

void iterations() {
    // why: 反復の途中結果を含め、読み筋は合法手だけで再現できなければならない。
    auto s=position(Initial);
    Limits l;
    l.depth=3;
    int depth=0;
    auto a=search(s,{},l,running,[&](const Analysis& report) {
        require(report.depth==++depth && !report.pv.empty() &&
                report.pv.front()==report.best,"反復深化の報告が不正");
        auto copy=s;
        for (auto m:report.pv) {
            List all;
            legal(copy,all);
            require(std::find(all.begin(),all.end(),m)!=all.end(),"読み筋に非合法手");
            apply(copy,m);
        }
    });
    require(depth==l.depth && a.depth==depth,"指定の深さまで反復しない");
}

int cycle(std::string_view sfen,std::vector<std::string_view> moves,int rounds) {
    auto s=position(sfen);
    std::vector<Visit> history;
    for (int i=0;i<rounds*4-1;++i) {
        history.push_back({s.key,checked(s)});
        apply(s,moveOf(s,moves[i%4]));
    }
    history.push_back({s.key,checked(s)});
    Limits l;
    l.depth=1;
    l.allowed={moveOf(s,moves.back())};
    return search(s,history,l,running).score;
}

void repetition() {
    // why: 同一局面の出現は４回で千日手。連続王手側だけが反則負けになる。
    auto s="4k4/9/5R3/9/9/9/9/9/4K4 b - 1";
    auto safe="4k4/9/6R2/9/9/9/9/9/4K4 b - 1";
    std::vector<std::string_view> ordinary={"5i4i","5a4a","4i5i","4a5a"};
    require(cycle(safe,ordinary,2)<0,"３回で千日手と判定した");
    require(cycle(safe,ordinary,3)==0,"４回で千日手と判定しない");
    require(cycle(s,{"4c5c","5a4a","5c4c","4a5a"},3)>=MateBound,
            "連続王手を受けた側を勝ちにしない");
    require(cycle("4k4/9/4R4/9/9/9/9/9/4K4 w - 1",
                  {"5a4a","5c4c","4a5a","4c5c"},3)<=-MateBound,
            "連続王手をかけた側を負けにしない");
}
}

int main() {
    // why: ハッシュの再確保と新規対局をまたいで各契約を確認する。
    hashSize(1);
    mate();
    forcedReply();
    immobile();
    threat();
    recapture();
    interrupted();
    hashSize(2);
    newGame();
    iterations();
    repetition();
}
