#include "search.hpp"
#include <atomic>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>
using namespace ibuki;
namespace {
std::string game(int number,int nodes){
    std::mt19937 roll(68197+number);
    Board b=parse(start);
    Search think(2);
    History trail;
    int opening=10+roll()%11,win=0;
    std::ostringstream moves;
    for(int ply=0;ply<240;ply++){
        int cycle=repetition(b,trail,0),sign=1-2*b.turn;
        if(cycle!=Fresh){win=cycle*sign;break;}
        if(declare(b)){win=sign;break;}
        std::vector<Move> candidates;
        Bits check=checkers(b);
        if(ply<opening&&!check&&roll()%100<71){
            Moves list;generate(b,list);
            std::shuffle(list.v,list.v+list.n,roll);
            candidates.assign(list.v,list.v+std::min(list.n,3+int(roll()%10)));
        }
        Limits lim;lim.nodes=ply<opening?650:nodes;
        Result r=think.run(b,trail,lim,candidates);
        if(r.line.empty()||std::abs(r.score)>=4300){
            win=sign*(r.score>0?1:-1);
            break;
        }
        Move m=r.line.front();
        int label=ply<opening||!r.depth||check?32000:r.score;
        moves<<' '<<usi(m)<<':'<<label;
        trail.push_back({b.key,bool(check)});
        b=play(b,m);
    }
    return std::to_string(number)+" "+std::to_string(win)+moves.str();
}
}
int main(int argc,char** argv){
    if(argc!=5) return 2;
    int begin=std::stoi(argv[1]),n=std::stoi(argv[2]),budget=std::stoi(argv[3]),jobs=std::stoi(argv[4]);
    if(begin<0||n<1||budget<1||jobs<1||jobs>64) return 2;
    for(int offset=0;offset<n;offset+=200){
        int size=std::min(n-offset,200);
        std::atomic<int> next=0;
        std::vector<std::string> result(size);
        std::vector<std::thread> pool;
        for(int j=0;j<jobs;j++) pool.emplace_back([&]{
            for(int i=next++;i<size;i=next++) result[i]=game(begin+offset+i,budget);
        });
        for(auto& t:pool) t.join();
        for(auto& row:result) std::cout<<row<<'\n';
        std::cout.flush();
    }
}
