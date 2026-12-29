#include "tree.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
using namespace mio;
int main(int argc,char** argv){
    // why: 定跡と詰み判定を除外し同じ節点数で主変化と深さを比較する。
    if(argc!=2)return 1;
    init();prepare();reductions();
    auto e=std::make_unique<Engine>();
    for(std::string line;std::getline(std::cin,line);){
        Pos p=parse(initial);Path h;
        std::istringstream in(line);
        for(std::string s;in>>s;){
            Move m=readMove(p,s);
            if(!m)return 2;
            h.push_back({p.key,bool(checks(p))});p=next(p,m);
        }
        reset(*e,64);
        auto t=std::chrono::steady_clock::now();
        auto cpu=std::clock();
        auto r=think(*e,p,h,80,std::stoll(argv[1]));
        double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
        double used=double(std::clock()-cpu)/CLOCKS_PER_SEC;
        std::cout<<std::fixed<<std::setprecision(6)<<elapsed<<" "<<used<<" "<<e->nodes<<" "<<r.depth<<" "<<r.score;
        for(auto m:r.pv){if(!m)break;std::cout<<" "<<usi(m);}
        std::cout<<"\n";
    }
}
