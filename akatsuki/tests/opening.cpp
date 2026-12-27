#include "opening.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <sstream>
using namespace dawn;

int main(int argc,char**) {
    // why: 全手順を再生し、手順前後を含めて参照時にも合法手であることを保証する。
    std::set<Key> keys;
    for (auto line:openings()) {
        if (argc>1) std::cout<<line<<"\n";
        std::istringstream stream{std::string(line)};
        Board b=read(Start);
        std::string text;
        while (stream>>text) {
            Move m=findMove(b,text);
            if (!m) {std::cerr<<line<<" で "<<text<<" は非合法\n"; return 1;}
            keys.insert(b.key);
            auto choice=book(b);
            assert(choice && findMove(b,notation(choice))==choice);
            b=play(b,m);
        }
    }
    assert(book(read(Start))==findMove(read(Start),"2g2f"));
    assert(keys.size()>=80);
    Board b=read(Start); b.ply=41;
    assert(!book(b));
    if (argc==1) std::cout<<keys.size()<<"定跡局面 OK\n";
}
