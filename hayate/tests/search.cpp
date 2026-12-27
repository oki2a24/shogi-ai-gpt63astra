#include "search.h"
#include <cassert>
#include <iostream>
using namespace hayate;
namespace {
Position load(std::string_view text){
    Position p;
    assert(parse(p,text));
    return p;
}
void limits(Search& search){
    // why: 指定候補が1手のときも、中止直後の反則や不必要な投了を防ぐ。
    auto p=load(Start);
    Budget b;
    b.nodes=1;
    b.choices={findMove(p,"2g2f"),move(1,35)};
    auto r=search.think(p,{},b,false);
    assert(r.nodes==1 && r.best()==b.choices[0]);
    b.nodes=0;
    r=search.think(p,{},b,true);
    assert(!r.nodes && r.best()==b.choices[0]);
    b.hard=Time::now();
    assert(search.think(p,{},b,false).best()==b.choices[0]);
}
void tactics(Search& search){
    // why: 王手の全回避と非捕獲の詰み、打ち歩詰めの除外を同時に確認する。
    auto p=load("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    Budget b;
    b.depth=2;
    auto r=search.think(p,{},b,false);
    assert(r.score==Win-1 && name(r.best())=="G*1b");
    play(p,r.best());
    r=search.think(p,{},b,false);
    assert(!r.best() && r.score==-Win);
    p=load("4k4/9/4g4/4p4/4R4/9/9/9/4K4 b - 1");
    b.choices={findMove(p,"5e5d"),findMove(p,"5e4e")};
    assert(search.think(p,{},b,false).best()==b.choices[1]);
    p=load("4k4/9/4G3p/9/9/9/9/9/4K4 w G 1");
    b.choices={findMove(p,"1c1d")};
    assert(search.think(p,{},b,false).score==-Win+2);
}
void repeat(Search& search){
    // why: 4回目に同じ盤面に戻るときだけ連続王手をした側の反則負けにする。
    Budget b;
    b.depth=1;
    for(bool check:{true,false}){
        auto p=load(check?"4k4/9/5R3/9/9/9/9/9/4K4 b - 1":"4k4/9/9/9/9/9/9/9/4K4 b - 1");
        std::vector<Event> past;
        auto line=check?std::vector{"4c5c","5a4a","5c4c","4a5a"}:std::vector{"5i4i","5a4a","4i5i","4a5a"};
        for(int i=0;i<12;i++){
            past.push_back({p.id,inCheck(p)});
            auto m=findMove(p,line[i%4]);
            assert(m);
            if(i==11){
                b.choices={m};
                assert(search.think(p,past,b,false).score==(check?Win-1:0));
                // why: 検索用の短い索引が衝突しても実際に一致する局面だけを数える。
                auto earlier=past;
                for(auto& e:earlier)e.id^=0x80;
                assert(std::abs(search.think(p,earlier,b,false).score)<Terminal);
            }
            play(p,m);
        }
    }
}
void reports(Search& search){
    // why: 各反復の読み筋を再生し、置換表を再利用しても非合法な手を表示しない。
    auto p=load(Start);
    Budget b;
    b.depth=5;
    for(int i=0;i<3;i++){
        int n=0;
        search.think(p,{},b,false,[&](const Result& r){
            assert(r.best() && r.depth==++n);
            auto q=p;
            for(auto m:r.pv){
                assert(m==findMove(q,name(m)));
                play(q,m);
            }
        });
        assert(n==b.depth);
    }
}
}
int main(){
    // why: 対局をリセットした後と連続した呼び出しの双方を検査する。
    Search search(4);
    limits(search);
    tactics(search);
    search.reset();
    repeat(search);
    reports(search);
    std::cout<<"探索 OK\n";
}
