#include "engine.hpp"
using namespace sa;
int main(){
    initBoard();initValue();initEngine();
    auto test=std::make_unique<Engine>();
    reset(*test,2);
    // why: 連続王手による4回目の反復で、王手した側の手番かどうかを区別する。
    auto cycle=[](auto sfen,std::array<std::string,4> moves,int expected){
        History h;
        Board b=load(sfen);
        for(int n=0;n<=12;n++){
            h.push_back(mark(b));
            assert(repetition(h,0)==(n==12?expected:2));
            assert(repetition(h,1)==2);
            Move m=lookup(b,moves[n%4]);assert(m);b=moved(b,m);
        }
    };
    cycle("k8/9/9/9/9/9/9/9/8K b - 1",{"1i2i","9a8a","2i1i","8a9a"},0);
    cycle("k8/9/1R7/9/9/9/9/9/8K b - 1",{"8c9c","9a8a","9c8c","8a9a"},-1);
    cycle("k8/9/R8/9/9/9/9/9/8K w - 1",{"9a8a","9c8c","8a9a","8c9c"},1);
    // why: 反復の途中で停止しても制限手の外に出ず、節点上限を超えない。
    Board b=load(flat);
    Move m=lookup(b,"2g2f");
    for(int n:{1,128,30000}){
        auto ans=think(*test,b,{},16,n,{m});
        assert(ans.pv[0]==m&&test->nodes<=n);
    }
    // why: 静止探索の入口でも持駒の一手詰めと移動の詰みを拾う。
    for(auto sfen:{"7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1","3lkl3/9/3G1G3/9/9/9/9/9/K8 b - 1"}){
        b=load(sfen);Net zones;valueOf<false,true>(b,zones,nullptr);
        Move killer=finisher(b,zones);
        assert(killer&&lookup(b,usi(killer)));
        auto a=think(*test,b,{},4,15000);
        assert(a.score==mate-1);
        b=moved(b,a.pv[0]);Batch def;generate(b,def);assert(check(b)&&!def.n);
    }
    std::cout<<"反復、節点、候補、詰み確認済み\n";
}
