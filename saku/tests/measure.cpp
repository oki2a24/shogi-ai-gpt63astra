#include "engine.hpp"
#include <chrono>
#include <ctime>
using namespace sa;
int main(int argc,char** argv){
    if(argc!=2)return 1;
    initBoard();initValue();initEngine();
    auto e=std::make_unique<Engine>();
    // why: 表を局面ごとに消し、探索以外の再生時間を比較から除外する。
    for(std::string line;std::getline(std::cin,line);){
        reset(*e,64);
        auto b=load(flat);
        std::istringstream sequence(line);
        History past;
        for(std::string text;sequence>>text;){
            auto m=lookup(b,text);
            if(!m)return 1;
            past.push_back(mark(b));b=moved(b,m);
        }
        auto begin=std::chrono::steady_clock::now();
        auto cpu=clock();
        auto a=think(*e,b,past,85,std::stoll(argv[1]));
        auto ticks=clock()-cpu;
        std::chrono::duration<double> elapsed=std::chrono::steady_clock::now()-begin;
        std::cout<<elapsed.count()<<" "<<double(ticks)/CLOCKS_PER_SEC<<" "<<e->nodes<<" "<<a.depth<<" "<<a.score;
        for(auto m:a.pv){if(!m)break;std::cout<<" "<<usi(m);}
        std::cout<<std::endl;
    }
}
