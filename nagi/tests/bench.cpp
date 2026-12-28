#include "search.hpp"
#include <chrono>
#include <ctime>
#include <iostream>
#include <sstream>
#include <cassert>
using namespace nagi;
int main(int argc,char** argv){
    // why: 既存の独立検査へ探索手順も渡し、反則や取得節点数の差を検知する。
    if(argc!=2) return 1;
    Limit l;
    l.nodes=std::stoull(argv[1]);
    Search ai(64);
    for(std::string line;std::getline(std::cin,line);){
        ai.reset();
        auto b=parse(initial);
        std::istringstream text(line);
        Trail t={{b.hash,false}};
        for(std::string word;text>>word;){
            Move m=legal(b,word);
            assert(m);
            play(b,m);
            t.push_back({b.hash,bool(checkers(b))});
        }
        auto tick=std::chrono::steady_clock::now();
        auto cpu=std::clock();
        auto r=ai.run(b,t,l);
        auto usage=double(std::clock()-cpu)/CLOCKS_PER_SEC;
        auto dt=std::chrono::duration<double>(std::chrono::steady_clock::now()-tick).count();
        std::cout<<dt<<' '<<usage<<' '<<r.used<<' '<<r.depth<<' '<<r.score;
        for(auto m:r.pv) std::cout<<' '<<usi(m);
        std::cout<<std::endl;
    }
}
