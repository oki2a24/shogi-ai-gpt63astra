#include "tree.hpp"
#include <cassert>
using namespace mio;
int main(){
    init();prepare();reductions();
    auto e=std::make_unique<Engine>();
    reset(*e,2);
    // why: 双方の王手履歴から連続王手側のみを負けにする。
    Path h;
    for(int i=0;i<=12;i++){
        h.push_back({U(4+i%4),bool(i%2)});
        if(i<12)assert(repeat(h)==2);
    }
    assert(repeat(h)==-1);
    h[5].check=false;
    assert(repeat(h)==0);
    // why: 盤上の駒が移動する手でも王手後に応手がなければ一手詰み。
    Pos p=parse("3lkl3/9/3G1G3/9/9/9/9/9/K8 b - 1");
    auto result=think(*e,p,{},4,30000);
    assert(result.score==mate-1&&result.pv[0]);
    Pos q=next(p,result.pv[0]);Moves l;generate(q,l);
    assert(checks(q)&&!l.n);
    // why: 初回反復を途中で切っても候補以外を返さない。
    p=parse(initial);Move only=readMove(p,"2g2f");
    for(int n:{1,200,1700}){
        auto r=think(*e,p,{},60,n,{only});
        assert(r.pv[0]==only&&e->nodes<=n);
    }
    std::cout<<"反復・王手・候補制限・節点上限 OK\n";
}
