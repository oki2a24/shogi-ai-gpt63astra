#include "tree.hpp"
#include <cassert>
using namespace tk;
int main(){
    init();initEval();initSearch();
    auto engine=make_unique<Search>();reset(*engine,4);
    // why: 王手を続けた側が反復で引き分け以上を得ないようにする。
    for(bool check:{false,true}){
        auto b=read(check?"4k4/9/5R3/9/9/9/9/9/K8 b - 1":"4k4/9/9/9/9/9/9/9/K8 b - 1");
        Trail path;
        for(int i=0;i<3;i++){
            istringstream words(check?"4c5c 5a4a 5c4c 4a5a":"9i8i 5a4a 8i9i 4a5a");
            for(string s;words>>s;){
                path.push_back(stamp(b));auto m=parse(b,s);assert(m);b=play(b,m);
            }
            assert(repetition(path,b)==(i==2?(check?-1:0):2));
        }
    }
    // why: 探索の節点上限に触れても合法な着手を返し、候補制限を無視しない。
    Board b=read(initial);
    Move target=parse(b,"7g7f");
    auto r=decide(*engine,b,{},8,5000,{target});
    assert(r.line[0]==target&&engine->nodes<=5000&&r.depth>=2);
    // why: 王手中の静止探索で評価をそのまま返すと一手詰めを見逃す。
    b=read("7lk/9/7G1/9/9/9/9/9/4K4 b G 1");
    r=decide(*engine,b,{},4,10000);
    assert(r.score>30000);
    cout<<"反復・王手・詰み・節点制限・候補制限 OK"<<endl;
}
