#include "read.h"
#include <cassert>
using namespace hibiki;
int main(){
    setup();prepare();tune();
    auto workspace=std::make_unique<Workspace>();
    clear(*workspace,2);
    // why: 4回目の同一局面だけを判定し、王手が途切れた瞬間を区別する。
    Trail trail;
    for(int i=0;i<13;i++){
        trail.push_back({Key(i%4+17),bool(i&1)});
        if(i<12)assert(outcome(trail,0)==ongoing);
    }
    assert(outcome(trail,0)==-1);
    trail[7].inCheck=false;
    assert(outcome(trail,0)==0&&outcome(trail,1)==ongoing);
    // why: 手を制限した解析で打ち切っても、合法な許可手を返す必要がある。
    State s=decode(start);
    auto selected=legalMove(s,"7g7f");
    for(int budget:{1,2300,20000}){
        auto result=run(*workspace,s,{},20,budget,{selected});
        assert(result.line[0]==selected&&workspace->visited<=budget);
    }
    // why: 金を移動する詰み手を選び、全応手が尽きることを確認する。
    s=decode("3lkl3/9/3G1G3/9/9/9/9/9/K8 b - 1");
    auto result=run(*workspace,s,{},4,25000);
    assert(result.points==victory-1);
    State after=play(s,result.line[0]);
    List moves;list(after,moves);
    assert(checkers(after)&&!moves.size);
    std::cout<<"反復・時間内の候補制限・移動詰み OK\n";
}
