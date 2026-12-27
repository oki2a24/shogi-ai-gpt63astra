#include "search.hpp"
#include <chrono>
#include <iostream>
#include <sstream>
using namespace dawn;

/// 固定局面を独立に探索して読み筋を実際に再生する。
int main(int argc,char **argv) {
    // why: 秒間節点数と到達深さを分けて測り、違法な読み筋による短縮を見逃さない。
    Search search;
    Limits l;
    l.nodes=argc>1?std::stoull(argv[1]):400000;
    double seconds=0;
    uint64_t total=0;
    std::string line;
    while (std::getline(std::cin,line)) {
        Board b=read(Start);
        Path path{{b.key,false}};
        std::istringstream moves(line);
        std::string token;
        while (moves>>token) {
            auto m=findMove(b,token);
            if (!m) return 1;
            b=play(b,m);
            path.push_back({b.key,bool(b.check)});
        }
        search.reset();
        auto start=std::chrono::steady_clock::now();
        auto r=search.run(b,path,l);
        seconds+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        total+=r.nodes;
        std::cout<<r.nodes<<" "<<r.depth<<" "<<r.score;
        for (auto m:r.pv) {
            if (findMove(b,notation(m))!=m) return 2;
            std::cout<<" "<<notation(m);
            b=play(b,m);
        }
        std::cout<<std::endl;
    }
    if (seconds<=0) return 3;
    std::cout<<total<<" nodes "<<seconds<<" s "<<long(total/seconds)<<" nps\n";
}
