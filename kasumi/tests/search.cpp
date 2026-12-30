#include "../src/search.hpp"
#include <cassert>
int main(){
    // why: 金打ち以外にも合法手がある局面で詰みを選べるか確かめる。
    Board p=parse("3lkl3/9/4G4/9/9/9/9/9/K8 b G 1");
    reset(1);
    auto m=solve(p,{},4,20000);
    Board q=play(p,m);
    assert(valid(q,m)&&check(q)&&legal(q).empty());
    // why: 同じ4回目でも王手の継続者だけを負けにする。
    vector<Record> h;
    for(int i=0;i<3;i++){h.push_back({1,false});h.push_back({2,true});}
    assert(repeatScore(h,1,false)==-mate);
    h[3].checked=false;
    assert(repeatScore(h,1,false)==0);
    assert(repeatScore(h,2,true)==none);
}
