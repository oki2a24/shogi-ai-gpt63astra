#include "board.hpp"
using namespace mio;
int main(){
    // why: 実戦手が合法なだけでは好手の欠落や余分な手を発見できない。
    init();
    Pos p{};
    for(std::string s;std::cin>>s;){
        if(s=="startpos")p=parse(initial);
        else{
            Move m=readMove(p,s);
            if(!m)return 1;
            p=next(p,m);
        }
        std::cout<<!!checks(p)<<' '<<declaration(p);
        for(int set:{0,1,2}){
            Moves l; generate(p,l,set==1);
            std::cout<<"|";
            for(int i=0;i<l.n;i++)
                if(set||checks(next(p,l.a[i])))std::cout<<' '<<usi(l.a[i]);
        }
        std::cout<<std::endl;
    }
}
