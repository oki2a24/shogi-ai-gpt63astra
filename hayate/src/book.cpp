#include "book.h"
#include <sstream>
#include <stdexcept>

namespace hayate {
Book::Book(){
    Position base;
    parse(base,Start);
    auto line=[&](Position p,const char* movesText){
        std::istringstream in(movesText);
        for(std::string s;in>>s;){
            auto m=findMove(p,s);
            if(!m)throw std::logic_error(s+" "+sfen(p)+" "+movesText);
            moves.emplace(p.id,m);
            play(p,m);
        }
        return p;
    };

    // 初手▲７六歩。角道を開け合う形からの居飛車。
    auto first=line(base,"7g7f");
    auto open=line(first,"3c3d");
    auto staticRook=line(open,"2g2f");
    auto yoko=line(staticRook,"8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d");
    auto grab=line(yoko,"8e8f 8g8f 8b8f 2d3d");
    auto bishop=line(grab,"2b3c");
    line(bishop,"3d3f 8f8d 3f2f P*2d 5i5h 5a4a 3i3h");
    line(bishop,"5i5h 8f7f 8i7g");
    line(grab,"2b8h+ 7i8h P*2h 3i2h B*4e 3d2d");
    line(yoko,"P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8d 3i4h 5a4b 5i6h");
    line(staticRook,"2b8h+ 7i8h 3a2b 8h7g 2b3c 2f2e 8c8d 6i7h 8d8e 3i3h 4a3b");
    line(staticRook,"2b8h+ 7i8h 2a3c 3i4h 8c8d 8h7g 8d8e 6i7h");
    line(staticRook,"5c5d 2f2e 2b3c 3i4h 8b5b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b");
    line(staticRook,"3a3b 8h2b+");
    line(staticRook,"8b3b 2f2e 2b3c 3i4h 5a6b 5i6h 6b7b 6h7h 7b8b 5g5f");

    // 石田流の出だし。早い角交換を警戒する。
    auto ishida=line(open,"7f7e 8c8d 2h7h 8d8e");
    line(ishida,"8h2b+ 3a2b 7i8h");
    line(ishida,"7h7f 2b8h+ 7i8h");
    auto counter=line(staticRook,"3d3e 2f2e 8b3b");
    line(counter,"4i5h 6a5b 5i6h 5a6b 6h7h 6b7b 3i4h 7b8b 5g5f 3b3d 6i6h");
    line(counter,"2e2d 2c2d 2h2d 3e3f 2d2c+");

    // 四間飛車・三間飛車・中飛車。居飛車側は左美濃と穴熊。
    auto closed=line(staticRook,"4c4d");
    auto normal=line(closed,"2f2e 2b3c 3i4h");
    auto fourth=line(normal,"8b4b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b");
    line(fourth,"8h7g 7a7b 7h8h 3a3b 9i9h 3b4c 6g6f 4a5b 8h9i 5c5d 7i8h 9c9d 6i7h");
    line(fourth,"4i5h 7a7b 4h5g 3a3b 9g9f 9c9d 7i6h 3b4c 3g3f");
    line(normal,"8b3b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b 6i5h 7a7b 4h5g 3a4b 8h7g 4b4c");
    line(normal,"5c5d 5i6h 8b5b 6h7h 5a6b 4i5h 6b7b 5g5f 7b8b 6g6f 7a7b 8h7g 3a4b");
    line(normal,"8b2b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b 4i5h 7a7b 4h5g 3a4b 9g9f");
    auto slow=line(closed,"3i4h 3a3b 5i6h 8b4b 6h7h 5a6b 5g5f 6b7b 4h5g 4a5b 2f2e 2b3c");
    line(slow,"6i5h 7b8b 8h7g 7a7b 7h8h 3b4c 9i9h 5c5d 8h9i 9c9d 7i8h");
    line(closed,"3i4h 8b4b 5i6h 3a3b 6h7h 5a6b 5g5f 6b7b 6i5h 7b8b 2f2e 2b3c 4h5g 7a7b 3g3f");
    line(closed,"2f2e 3a3b 3i4h 2b3c 5i6h 8b4b 6h7h 5a6b 5g5f 6b7b 8h7g");
    line(closed,"2f2e 8b4b 3i4h 2b3c 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b 8h7g");

    // ▲６六歩からの振り飛車と相振り飛車、矢倉への合流。
    auto block=line(open,"6g6f");
    auto swing=line(block,"8c8d 8h7g 8d8e");
    auto mino=line(swing,"2h6h 5a4b 5i4h 4b3b 4h3h 5c5d 3h2h 3a4b 3i3h 4a5b");
    line(mino,"7i7h 7a6b 7h6g 6b5c 6g5f 2b3c 4i5h 3b2b 9g9f 9c9d 5h6g");
    line(mino,"9g9f 9c9d 7i7h 7a6b 7h6g 6b5c 4i5h 2b3c");
    line(swing,"2h7h 5a4b 5i4h 4b3b 4h3h 5c5d 3h2h 3a4b 3i3h 4a5b 7i6h 7a6b 6h6g");
    line(swing,"2h8h 7a6b 7i6h 5a4b 6h6g 4b3b 5i4h 5c5d 4h3h 3a4b 3h2h 4a5b 3i3h");
    line(swing,"9g9f 5a4b 2h7h 4b3b 5i4h 5c5d 4h3h 3a4b 3h2h 4a5b 3i3h");
    auto doubleSwing=line(block,"4c4d 7i7h 3a3b");
    line(doubleSwing,"2h6h 8b4b 5i4h 5a6b 4h3h 6b7b 3h2h 7b8b 3i3h 7a7b 4i5h 4a5b");
    line(doubleSwing,"6i6h 4a4b 5g5f 5c5d 2h5h 8b5b 5i4h 5a6b 4h3h 6b7b");
    line(block,"5c5d 7i6h 8b5b 6h6g 5d5e 2g2f 5a6b 2f2e 2b3c 5i6h 6b7b");
    // 角換わり腰掛け銀・早繰り銀・棒銀。
    auto rook=line(first,"8c8d");
    auto kakuline=line(rook,"2g2f 8d8e 8h7g 3c3d 7i8h");
    auto silver=line(kakuline,"2b7g+ 8h7g 3a2b 6i7h 4a3b 3i3h 2b3c 2f2e 7a7b");
    line(silver,"3g3f 7c7d 3h3g 7b7c 3g4f 7c6d 5i6h 5a4b 3f3e 3d3e 4f3e");
    line(silver,"3h2g 7c7d 2g2f 7b7c 1g1f 1c1d");
    auto exchange=line(kakuline,"4a3b 6i7h 2b7g+ 8h7g");
    line(exchange,"3a2b 3i3h 2b3c 2f2e 7a7b 3g3f 7c7d 3h3g 7b7c 3g4f 7c6d");
    auto sit=line(exchange,"3a4b 3i3h 7a7b 2f2e 4b3c 3g3f 7c7d 3h3g 7b7c");
    line(sit,"3g4f 7c6d 5i6h 5a4b 3f3e 3d3e 4f3e");
    line(sit,"4g4f 6c6d 3g4h 7c6b 4h4g 6b6c 5i6h 5a4b 4g5f 6c5d 2i3g 8a7c");
    line(rook,"2g2f 3c3d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f 8g8f 8b8f 2d3d");
    // 矢倉と雁木
    auto yagura=line(rook,"7i6h 3c3d 6g6f 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b");
    auto castle=line(yagura,"6h7g 4b3c 8h7i 4c4d 7i6h 6a5b 5h6g");
    line(castle,"5b4c 2g2f 2b3a 3i4h 5a4a 5i6i 3a6d 6i7i 4a3a 7i8h 3a2b");
    line(yagura,"6h6g 4c4d 2g2f 4b4c 3i4h 6a5b 4h5g 6b5c 5i6h 5a4a 6h7i 4a3a");
    line(rook,"6g6f 3c3d 7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b 6h7g 4b3c");
    line(rook,"6g6f 3c3d 8h7g 8d8e 2h6h 5a4b 5i4h 4b3b");

    // 飛車先からの相掛かり。
    auto pawn=line(base,"2g2f");
    auto side=line(pawn,"8c8d");
    auto doubleRook=line(side,"2f2e 8d8e 6i7h 4a3b");
    auto climb=line(doubleRook,"3i3h 7a7b");
    line(climb,"9g9f 9c9d 5i5h 5a5b 3g3f 7c7d 2e2d 2c2d 2h2d P*2c 2d2f");
    line(climb,"5i5h 5a5b 9g9f 9c9d 3g3f 7c7d 2i3g 8a7c");
    line(climb,"2e2d 2c2d 2h2d P*2c 2d2f 1c1d 1g1f 9c9d 9g9f 7c7d 7g7f 8e8f 8g8f 8b8f");
    auto trade=line(doubleRook,"2e2d 2c2d 2h2d P*2c");
    auto retreat=line(trade,"2d2h 8e8f 8g8f 8b8f P*8g 8f8d");
    line(retreat,"3i3h 7a7b 7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c 8h7g 5a4b 5i6h");
    line(retreat,"7g7f 3c3d 7i6h 7a6b 5i6i 5a4a 3i4h 2b8h+ 7h8h");
    line(trade,"2d2f 7a7b 3i3h 3c3d 7g7f");
    line(doubleRook,"9g9f 9c9d 1g1f 1c1d 3i3h 7a7b 7g7f 3c3d 5i6h 5a4b 2e2d");
    line(side,"7g7f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+ 8h7g");
    line(side,"6i7h 4a3b 2f2e 8d8e 3i3h 7a7b 5i5h 5a5b");
    auto diagonal=line(pawn,"3c3d");
    line(diagonal,"7g7f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d");
    auto early=line(diagonal,"2f2e 2b3c 7g7f");
    line(early,"4c4d 3i4h 8b4b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b");
    line(early,"3c8h+ 7i8h 3a2b 8h7g 2b3c 6i7h 4a3b 3i3h 8c8d 5i6h 8d8e 3g3f 7a7b");

    // 中飛車と端歩からの様子見。
    auto center=line(base,"5g5f");
    line(center,"3c3d 2h5h 8c8d 7g7f 8d8e 8h7g 5a4b 5i4h 4b3b 4h3h 7a6b 3h2h 5c5d 3i3h");
    line(center,"8c8d 2h5h 8d8e 7i7h");
    line(open,"5g5f 8c8d 2h5h 5c5d 5f5e 5d5e 8h5e 2b5e 5h5e P*5b");
    line(open,"8h2b+ 3a2b 7i8h 2b3c 8h7g 8c8d 2g2f 8d8e 6i7h 4a3b 3i3h 7a7b");
    line(open,"1g1f 1c1d 2g2f 4c4d 2f2e 2b3c 3i4h 8b3b 5i6h 5a6b 6h7h 6b7b 9g9f");
    line(open,"1g1f 1c1d 8h2b+ 3a2b 7i8h 2b3c 8h7g 8c8d 2g2f");
    line(first,"5c5d 2g2f 8b5b 2f2e 3c3d 2e2d 2c2d 2h2d 2b8h+ 7i8h");
    line(first,"4c4d 2g2f 3c3d 2f2e 2b3c 3i4h 8b4b 5i6h");
    line(first,"1c1d 2g2f 3c3d 1g1f 4c4d 2f2e 2b3c");
    line(base,"1g1f 3c3d 7g7f 1c1d 2g2f 4c4d 2f2e 2b3c");
    line(base,"9g9f 8c8d 7g7f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h");
}

Move Book::probe(const Position& p) const {
    auto it=moves.find(p.id);
    if(it==moves.end())return 0;
    Moves all;
    generate(p,all);
    return all.contains(it->second)?it->second:0;
}
}
