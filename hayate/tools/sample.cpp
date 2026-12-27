/// 自作探索のみを用いる自己対局。評価値は先手から見た点数にそろえる。
#include "search.h"
#include <iostream>
#include <random>
#include <sstream>
#include <thread>
#include <algorithm>

namespace {
using namespace hayate;
/// 局面と対局中の探索結果を勝敗確定まで保持する。
struct Row {std::string sfen; int value;};
std::string playGame(Search& engine,int seed,int limit){
    std::mt19937 rnd(seed+5689127);
    Position p;
    parse(p,Start);
    engine.reset();
    std::vector<Event> trail;
    std::vector<Row> data;
    int outcome=0;
    for(int ply=0;ply<256;ply++){
        if(std::count_if(trail.begin(),trail.end(),[&](auto e){return e.id==p.id;})==3)break;
        trail.push_back({p.id,inCheck(p)});
        int sign=p.turn?-1:1;
        if(declareWin(p)){outcome=sign;break;}
        Moves moves;
        generate(p,moves);
        if(!moves.n){outcome=-sign;break;}
        // 序盤は複数の候補から読む。乱数は対局番号のみに依存する。
        Budget b;
        b.nodes=limit;
        if(ply<14 && rnd()%100<70 && !inCheck(p)){
            for(Move m:moves){
                int t=p.mover(m),w=t==P?25:13;
                if(t==P&&(to(m)%9==int(p.turn?7:1)||to(m)%9==int(p.turn?2:6)))w=70;
                if(p.cell[to(m)]||up(m)||int(rnd()%100)<w)b.choices.push_back(m);
            }
            b.nodes=std::max(limit/3,250);
        }
        Result r=engine.think(p,trail,b,false);
        if(!r.best())break;
        if(ply>=12 && b.choices.empty() && r.depth>0 && !inCheck(p)){
            data.push_back({sfen(p),r.score*sign});
        }else data.push_back({{},0});
        if(std::abs(r.score)>4000 && r.depth>0){outcome=sign*(r.score>0?1:-1);break;}
        Move chosen=r.best();
        if(ply>=14 && rnd()%100<8 && moves.n>1 && !inCheck(p)){
            b.choices.clear();
            for(Move m:moves)if(m!=chosen)b.choices.push_back(m);
            auto other=engine.think(p,trail,b,false);
            if(other.score>=r.score-95&&other.depth>0)chosen=other.best();
        }
        play(p,chosen);
    }
    std::ostringstream out;
    for(size_t i=0;i<data.size();i++){
        auto& row=data[i];
        if(!row.sfen.empty())out<<seed<<' '<<i<<' '<<row.value<<' '<<outcome<<' '<<row.sfen<<'\n';
    }
    return out.str();
}
}

int main(int argc,char** argv){
    if(argc!=5)return 1;
    int start=std::atoi(argv[1]),games=std::atoi(argv[2]),nodes=std::atoi(argv[3]),workers=std::atoi(argv[4]);
    if(start<0||games<1||nodes<250||workers<1||workers>64)return 1;
    std::vector<std::thread> pool;
    std::vector<std::string> results(games);
    std::atomic<int> next{0};
    for(int j=0;j<workers;j++)pool.emplace_back([&]{
        Search engine(4);
        for(int i;(i=next++)<games;)results[i]=playGame(engine,start+i,nodes);
    });
    for(auto& thread:pool)thread.join();
    for(auto& s:results)std::cout<<s;
}
