#include "rules.hpp"
#include <iostream>
using namespace dawn;

int main() {
    // why: 実際の選択手だけでは不成や合駒などの生成漏れが見つからない。
    Board b=read(Start);
    std::string word;
    while (std::cin>>word) {
        if (word=="startpos") b=read(Start);
        else {
            Move m=findMove(b,word);
            if (!m) return 1;
            b=play(b,m);
        }
        List all,forcing;
        generate(b,all);
        generate(b,forcing,true);
        std::cout<<bool(b.check)<<" "<<declaration(b)<<"|";
        for (auto m:all) if (play(b,m).check) std::cout<<" "<<notation(m);
        std::cout<<"|";
        for (auto m:forcing) std::cout<<" "<<notation(m);
        std::cout<<"|";
        for (auto m:all) std::cout<<" "<<notation(m);
        std::cout<<std::endl;
    }
}
