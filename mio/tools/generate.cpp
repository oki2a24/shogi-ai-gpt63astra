#include "tree.hpp"
#include <atomic>
#include <thread>
#include <random>
using namespace mio;

/// 固定節点で自己対局する。序盤だけ合法手をいくつか無作為に選び、その中で探索する。
std::string game(Engine& e,int id,int budget){
    std::mt19937 rng(392714+id);
    reset(e,1);
    Pos p=parse(initial);
    Path path;
    int noisy=10+rng()%15,outcome=0;
    std::ostringstream log;
    for(int ply=0;ply<224;ply++){
        int sign=p.turn?-1:1;
        if(declaration(p)){outcome=sign;break;}
        bool check=checks(p);
        std::vector<Move> options;
        if(ply<noisy&&!check&&rng()%10<7){
            Moves l;generate(p,l);
            std::shuffle(l.a,l.a+l.n,rng);
            options.assign(l.a,l.a+std::min(l.n,4+int(rng()%10)));
        }
        auto r=think(e,p,path,20,ply<noisy?400:budget,options);
        if(!r.pv[0]){outcome=-sign;break;}
        if(ply>=noisy&&abs(r.score)>4600){outcome=r.score<0?-sign:sign;break;}
        log<<' '<<usi(r.pv[0])<<':'<<(check||ply<noisy||!r.depth?32000:r.score);
        path.push_back({p.key,check});
        p=next(p,r.pv[0]);
        path.push_back({p.key,bool(checks(p))});
        int rep=repeat(path);path.pop_back();
        if(rep!=2){outcome=-rep*sign;break;}
    }
    return std::to_string(id)+" "+std::to_string(outcome)+log.str();
}
int main(int argc,char** argv){
    if(argc!=5)return 1;
    int id=std::stoi(argv[1]),n=std::stoi(argv[2]),budget=std::stoi(argv[3]),jobs=std::stoi(argv[4]);
    if(id<0||n<1||jobs<1||budget<1||jobs>32)return 1;
    init();prepare();reductions();
    for(int base=0;base<n;base+=200){
        int size=std::min(n-base,200);
        std::vector<std::string> logs(size);
        std::atomic<int> counter{0};
        std::vector<std::thread> pool;
        for(int j=0;j<jobs;j++)pool.emplace_back([&]{
            auto e=std::make_unique<Engine>();
            for(int k;(k=counter++)<size;)logs[k]=game(*e,id+base+k,budget);
        });
        for(auto& worker:pool)worker.join();
        for(auto& line:logs)std::cout<<line<<'\n';
        std::cout.flush();
    }
}
