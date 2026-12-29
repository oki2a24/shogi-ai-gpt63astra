#include "engine.hpp"
#include <thread>
#include <atomic>
#include <random>
using namespace sa;

std::string match(int id,int budget,Engine& engine){
    std::mt19937 rng(784766+id);
    reset(engine,1);
    auto b=load(flat);
    History previous;
    int result=0;
    std::ostringstream log;
    int mix=10+rng()%16;
    int randomPercent=id%4==2?48:76;
    for(int n=0;n<236;n++){
        int sign=b.turn?-1:1;
        if(declare(b)){result=sign;break;}
        std::vector<Move> mask;
        if(n<mix&&!check(b)&&int(rng()%100)<randomPercent){
            Batch a;generate(b,a);
            int cap=std::min(a.n,5+int(rng()%13));
            std::shuffle(a.m,a.m+a.n,rng);
            mask.assign(a.m,a.m+cap);
        }
        auto answer=think(engine,b,previous,20,n<mix?490:budget,mask);
        if(!answer.pv[0]){result=-sign;break;}
        if(n>=mix&&abs(answer.score)>5600){
            result=sign*(answer.score>0?1:-1);
            break;
        }
        int label=n<mix||check(b)||!answer.depth?32000:answer.score;
        log<<" "<<usi(answer.pv[0])<<"/"<<label;
        previous.push_back(mark(b));
        b=moved(b,answer.pv[0]);
        previous.push_back(mark(b));
        int rule=repetition(previous,0);
        previous.pop_back();
        if(rule!=2){result=-sign*rule;break;}
    }
    return std::to_string(id)+" "+std::to_string(result)+log.str();
}
int main(int argc,char** argv){
    if(argc!=5)return 1;
    int initial=std::stoi(argv[1]),n=std::stoi(argv[2]),nodes=std::stoi(argv[3]),jobs=std::stoi(argv[4]);
    if(initial<0||n<=0||nodes<=0||jobs<=0||jobs>32)return 1;
    initBoard();initValue();initEngine();
    constexpr int block=200;
    for(int start=0;start<n;start+=block){
        int size=std::min(n-start,block);
        std::vector<std::string> records(size);
        std::atomic<int> task{0};
        std::vector<std::thread> threads;
        for(int i=0;i<jobs;i++)threads.emplace_back([&](){
            auto work=std::make_unique<Engine>();
            for(int idx=task++;idx<size;idx=task++)records[idx]=match(initial+start+idx,nodes,*work);
        });
        for(auto& t:threads)t.join();
        for(auto& s:records)std::cout<<s<<"\n";
        std::cout.flush();
    }
}
