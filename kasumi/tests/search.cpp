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
    // why: 実際の往復で鍵が元に戻り、4回目に初めて裁定することを確認する。
    for(bool chase:{false,true}){
        Board b=parse("4k4/9/3R5/9/9/9/9/9/K8 b - 1");
        Key initial=b.key;
        h.clear();
        for(int i=0;i<3;i++){
            assert(repeatScore(h,b.key,check(b))==none);
            for(string word:{chase?"6c5c":"9i8i",chase?"5a6a":"5a4a",chase?"5c6c":"8i9i",chase?"6a5a":"4a5a"}){
                int move=findMove(b,word);
                assert(move);
                h.push_back({b.key,check(b)});
                b=play(b,move);
            }
            assert(b.key==initial);
        }
        assert(repeatScore(h,b.key,check(b))==(chase?-mate:0));
    }
}
