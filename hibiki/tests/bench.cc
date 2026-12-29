#include "read.h"
#include <chrono>
#include <ctime>
using namespace hibiki;
// why: 盤面再生と表初期化は計測対象から外し、主変化は独立側で検査する。
int main(int argc,char** argv){
    if(argc!=2)return 2;
    setup();prepare();tune();
    auto w=std::make_unique<Workspace>();
    for(std::string seq;std::getline(std::cin,seq);){
        State s=decode(start);
        Trail history;
        std::istringstream in(seq);
        for(std::string text;in>>text;){
            Action m=legalMove(s,text);
            if(!m)return 1;
            history.push_back({s.hash,bool(checkers(s))});
            s=play(s,m);
        }
        clear(*w,64);
        using namespace std::chrono;
        auto t=steady_clock::now();auto u=clock();
        Decision d=run(*w,s,history,84,std::stoll(argv[1]));
        double cpu=double(clock()-u)/CLOCKS_PER_SEC;
        std::cout<<duration<double>(steady_clock::now()-t).count()<<" "<<cpu<<" "
                 <<w->visited<<" "<<d.depth<<" "<<d.points;
        for(Action m:d.line){if(!m)break;std::cout<<" "<<notation(m);}
        std::cout<<"\n";
    }
}
