#include "control.h"
#include <cassert>
#include <iostream>
using namespace minamo;

static void suddenDeath() {
    // why: 相手の残り時間や次に加算される時間を自分の持ち時間に含めない。
    auto r=parseGo("go btime 3600000 wtime 0 binc 3000 winc 3000");
    assert(r.timed);
    assert(allocate(r,White,50,30).ceiling==0);
    assert(allocate(r,Black,50,30).target>3000);
    assert(allocate(parseGo("go byoyomi 0"),Black,1,30).ceiling==0);
    assert(allocate(parseGo("go wtime 6000"),Black,1,30).ceiling==0);
}

static void byoAndMargin() {
    // why: 秒読みを有効活用しつつ応答と通信に使う時間を必ず確保する。
    auto r=parseGo("go btime 0 wtime 0 byoyomi 1000");
    auto b=allocate(r,Black,1,30);
    assert(b.target>=850 && b.target<=b.ceiling && b.ceiling<=970);
    assert(allocate(parseGo("go movetime 2000"),White,90,75).ceiling==1925);
    for (int ms=1;ms<=1500;++ms) {
        r.byo=ms;
        auto a=allocate(r,White,80,50);
        assert(0<=a.target && a.target<=a.ceiling && a.ceiling<ms);
        if (ms>=20) assert(a.ceiling>ms/2);
    }
}

static void constraintOrder() {
    // why: 候補手に続く制約も読み、GUIの解析条件から外れないようにする。
    auto r=parseGo("go ponder searchmoves 7g7f B*3c 8h2b+ depth 9 nodes 5000000123 wtime 200");
    assert(r.ponder && r.timed && r.depth==9 && r.nodes==5000000123ULL);
    assert(r.restricted && r.choices.size()==3 && r.choices.back()=="8h2b+");
    assert(r.remaining[White]==200);
    assert(!parseGo("go depth 7").timed);
    assert(!parseGo("go nodes 10").timed);
    assert(parseGo("go infinite").infinite);
    auto m=parseGo("go mate infinite");
    assert(m.mate && !m.timed);
    m=parseGo("go mate 600");
    assert(m.mate && m.timed && m.fixed==600);
}

static void shortMargin() {
    // why: 負荷時に約20ミリ秒の応答遅延があるため、短い時計でも設定した余裕を残す。
    for (auto text:{"go movetime 130","go btime 0 wtime 0 byoyomi 130",
                    "go wtime 130 winc 500"}) {
        auto r=parseGo(text);
        assert(allocate(r,White,160,30).ceiling<=100);
        assert(allocate(r,White,160,13).ceiling==117);
    }
    auto tiny=allocate(parseGo("go movetime 60"),Black,1,30);
    assert(tiny.ceiling>30 && tiny.ceiling<=40);
}

static void stableBoundaries() {
    // why: 不正な時間や加算のオーバーフローで無制限思考に入らせない。
    for (auto text:{"go movetime -1","go btime bad","go wtime 99999999999999999999999999",
                    "go byoyomi","go movetime 1x"}) {
        auto r=parseGo(text);
        assert(r.timed && allocate(r,White,1,30).ceiling==0);
    }
    auto r=parseGo("go btime 60000 wtime 60000 binc 3000 winc 0");
    assert(allocate(r,Black,12,30).target>allocate(r,White,12,30).target);
    assert(allocate(r,Black,100,30).target>allocate(r,Black,12,30).target);
    assert(allocate(parseGo("go"),White,1,30).ceiling>0);
}

int main() {
    suddenDeath();
    byoAndMargin();
    constraintOrder();
    shortMargin();
    stableBoundaries();
    std::cout<<"時計とgoの解析 OK\n";
}
