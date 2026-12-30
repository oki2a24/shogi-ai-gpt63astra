#include "tree.hpp"
#include <chrono>
#include <ctime>
using namespace tk;
int main(int argc,char** argv){
    // why: 他世代と同じ固定局面でCPU時間と実時間、深さ、節点数、合法な主変化を確かめる。
    if(argc!=2)return 2;
    init();initEval();initSearch();
    auto s=make_unique<Search>();
    for(string seq;getline(cin,seq);){
        istringstream in(seq);
        Board b=read(initial);Trail path;
        for(string move;in>>move;){
            Move m=parse(b,move);if(!m)return 1;
            path.push_back(stamp(b));b=play(b,m);
        }
        reset(*s,64);
        auto start=chrono::steady_clock::now();
        auto ticks=clock();
        auto r=decide(*s,b,path,60,stoull(argv[1]));
        double cpu=double(clock()-ticks)/CLOCKS_PER_SEC;
        double wall=chrono::duration<double>(chrono::steady_clock::now()-start).count();
        cout<<wall<<" "<<cpu<<" "<<s->nodes<<" "<<r.depth<<" "<<r.score;
        for(auto m:r.line){if(!m)break;cout<<" "<<notation(m);}
        cout<<endl;
    }
}
