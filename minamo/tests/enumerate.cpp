#include "core.h"
#include <algorithm>
#include <iostream>

using namespace minamo;

int main() {
    // why: 盤面の差分更新も検査するため、比較元から盤面を借りず棋譜を一手ずつ読み込む。
    State s;
    List all;
    std::string text;
    std::ios::sync_with_stdio(false);
    while (std::cin>>text) {
        if (text=="startpos") {
            if (!load(Initial,s)) return 1;
        } else {
            auto it=std::find_if(all.begin(),all.end(),[&](Move m){return notation(m)==text;});
            if (it==all.end()) return 1;
            apply(s,*it);
        }
        std::cout<<checked(s)<<' '<<canDeclare(s);
        for (auto mode:{Gen::Checks,Gen::Tactical,Gen::All}) {
            std::cout<<'|';
            legal(s,all,mode);
            for (Move m:all) std::cout<<' '<<notation(m);
        }
        std::cout<<std::endl;
    }
}
