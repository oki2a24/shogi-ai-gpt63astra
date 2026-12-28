#include "search.hpp"
#include <chrono>
#include <iostream>
#include <sstream>
using namespace ibuki;
int main(int argc,char** argv){
    // why: 時間による探索のばらつきを避け、同じ節点数で複数版の選択手と速さを比較する。
    Limits l;
    l.nodes=argc>1?std::stoi(argv[1]):400000;
    std::string line;
    while(std::getline(std::cin,line)){
        Board b=parse(start);
        History h;
        std::istringstream in(line);
        for(std::string m;in>>m;){
            auto a=find(b,m);
            if(!a) return 1;
            h.push_back({b.key,bool(checkers(b))});
            b=play(b,a);
        }
        Search s(64);
        auto begin=std::chrono::steady_clock::now();
        auto cpu=std::clock();
        auto r=s.run(b,h,l);
        double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
        double used=double(std::clock()-cpu)/CLOCKS_PER_SEC;
        std::cout<<seconds<<" "<<used<<" "<<r.nodes<<" "<<r.depth<<" "<<r.score;
        for(auto m:r.line) std::cout<<" "<<usi(m);
        std::cout<<std::endl;
    }
}
