#include "../src/board.hpp"
#include <cassert>
long tree(const Board& p,int d){
    if(!d)return 1;
    long total=0;
    generate(p,false,[&](int m){
        Board q=play(p,m);
        if(valid(q,m))total+=tree(q,d-1);
        return false;
    });
    return total;
}
int main(){
    // why: 歩の交換と持駒のある局面を含めて既知の手数と比較する。
    const long known[]={1,30,900,25470,719731,19861490,547581517};
    for(int d=1;d<=6;d++){
        long n=tree(parse(start),d);
        cout<<d<<" "<<n<<endl;
        assert(n==known[d]);
    }
}
