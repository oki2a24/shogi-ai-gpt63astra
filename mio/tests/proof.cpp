#include "proof.hpp"
#include <cassert>
using namespace mio;
int main(){
    init();
    // why: 一手詰めがなくても連続王手なら詰む。最長応手を代表手順にする。
    for(auto [s,d]:{std::pair{"7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1",1},
                     {"3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1",3},
                     {"7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1",7},{"8k/1r7/9/9/9/9/9/KPP6/1L7 w gs 1",7}}){
        Pos p=parse(s);
        auto ans=solve(p,[]{return false;});
        std::cout<<"詰み "<<ans.pv.size()<<"手 "<<ans.visits<<"展開"<<std::endl;
        assert(ans.status==1&&int(ans.pv.size())==d);
        for(Move m:ans.pv){assert(readMove(p,usi(m)));p=next(p,m);}
        Moves l;generate(p,l);assert(checks(p)&&!l.n);
    }
    // why: 時間切れと王手なしは別の応答が必要。
    assert(solve(parse(initial),[]{return true;}).status==0);
    assert(solve(parse(initial),[]{return false;}).status==-1);
}
