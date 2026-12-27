#include "book.h"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace hayate;
namespace {
Position start(std::string_view text){
    Position p;
    assert(parse(p,Start));
    std::istringstream in{std::string(text)};
    for(std::string s;in>>s;){
        auto m=findMove(p,s);
        assert(m);
        play(p,m);
    }
    return p;
}
void openings(const Book& book){
    // why: 異なる手順から合流する角換わりと主要な戦型の入口が引けることを検査する。
    assert(name(book.probe(start("")))=="7g7f");
    auto a=start("2g2f 8c8d 7g7f 8d8e");
    auto b=start("7g7f 8c8d 2g2f 8d8e");
    assert(name(book.probe(a))=="8h7g"&&book.probe(b)==book.probe(a));
    for(auto moves:{"2g2f 8c8d 2f2e 8d8e","7g7f 3c3d 6g6f","7g7f 3c3d 2g2f 4c4d",
                    "7g7f 3c3d 2g2f 3d3e","7g7f 8c8d 7i6h","5g5f 3c3d","7g7f 3c3d 7f7e"}){
        auto p=start(moves);
        assert(book.probe(p)&&findMove(p,name(book.probe(p)))==book.probe(p));
    }
    assert(!book.probe(start("4i5h 9a9b")));
}
}

int main(){
    // why: 全収録手順を合法手として再生し、誤記で後半が欠落するのを防ぐ。
    Book book;
    openings(book);
    std::cout<<"内蔵定跡 "<<book.size()<<"局面\n";
}
