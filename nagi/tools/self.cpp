#include "search.hpp"
#include <atomic>
#include <random>
#include <thread>
#include <iostream>
#include <sstream>

using namespace nagi;
static std::string game(Search& ai,int seed,int budget){
    std::mt19937 rng(seed+79073);
    ai.reset();
    Board b=parse(initial);
    Trail path={{b.hash,false}};
    std::ostringstream text;
    int result=0,scatter=11+rng()%12;
    for(int t=0;t<236;t++){
        int sign=b.turn?-1:1;
        int cycle=repeat(path,0);
        if(cycle){
            if(cycle!=drawCode) result=cycle>0?sign:-sign;
            break;
        }
        if(declareWin(b)){result=sign;break;}
        Limit l;
        bool random=t<scatter;
        l.nodes=random?std::min(620,budget):budget;
        std::vector<Move> allowed;
        if(random&&!checkers(b)&&rng()%10<7){
            Moves choices;
            generate(b,choices);
            std::shuffle(choices.m,choices.m+choices.n,rng);
            allowed.assign(choices.m,choices.m+std::min(choices.n,3+int(rng()%10)));
        }
        Result r=ai.run(b,path,l,allowed);
        if(!random&&std::abs(r.score)>4600){
            result=r.score>0?sign:-sign;
            break;
        }
        if(r.pv.empty()){result=-sign;break;}
        text<<' '<<usi(r.pv[0])<<':'<<(random||!r.depth||checkers(b)?32000:r.score);
        play(b,r.pv[0]);
        path.push_back({b.hash,bool(checkers(b))});
    }
    return std::to_string(seed)+" "+std::to_string(result)+text.str();
}
int main(int argc,char** argv){
    if(argc!=5) return 1;
    int first=std::stoi(argv[1]),games=std::stoi(argv[2]),budget=std::stoi(argv[3]),workers=std::stoi(argv[4]);
    if(first<0||first>10000000||games<1||games>1000000||budget<50||workers<1||workers>64) return 1;
    for(int offset=0;offset<games;offset+=200){
        int n=std::min(200,games-offset);
        std::vector<std::string> batch(n);
        std::atomic<int> next{0};
        std::vector<std::thread> pool;
        for(int j=0;j<workers;j++) pool.emplace_back([&]{
            Search ai(2);
            for(int i=next++;i<n;i=next++) batch[i]=game(ai,first+offset+i,budget);
        });
        for(auto& job:pool) job.join();
        for(auto& row:batch) std::cout<<row<<'\n';
        std::cout.flush();
        std::cerr<<offset+n<<" 局\n";
    }
}
