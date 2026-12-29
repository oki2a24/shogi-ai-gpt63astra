#include "game.h"
using namespace hibiki;
int main(){
    setup();
    State s{};
    // why: 指した手以外にも王手・回避と静止探索の候補を照合する。
    for(std::string word;std::cin>>word;){
        if(word=="startpos")s=decode(start);
        else{
            Action m=legalMove(s,word);
            if(!m)return 2;
            s=play(s,m);
        }
        List all,noisy;list(s,all);list(s,noisy,true);
        std::cout<<bool(checkers(s))<<" "<<win(s)<<"|";
        for(int i=0;i<all.size;i++)
            if(checkers(play(s,all.items[i])))std::cout<<notation(all.items[i])<<" ";
        for(auto group:{&noisy,&all}){
            std::cout<<"|";
            for(int i=0;i<group->size;i++)std::cout<<" "<<notation(group->items[i]);
        }
        std::cout<<std::endl;
    }
}
