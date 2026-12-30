#include "shogi.h"
using namespace tk;
int main(){
    // why: 独立審判と着手以外の全候補、王手、静止探索集合も比較する。
    init();Board b{};
    for(string input;cin>>input;){
        if(input=="startpos")b=read(initial);
        else{
            auto m=parse(b,input);if(!m)return 1;
            b=play(b,m);
        }
        Moves a,q;generate(b,a);generate(b,q,true);
        cout<<bool(checks(b))<<" "<<win(b)<<"|";
        for(int i=0;i<a.n;i++)if(checks(play(b,a.m[i])))cout<<notation(a.m[i])<<" ";
        for(auto* x:{&q,&a}){
            cout<<"|";
            for(int i=0;i<x->n;i++)cout<<notation(x->m[i])<<" ";
        }
        cout<<endl;
    }
}
