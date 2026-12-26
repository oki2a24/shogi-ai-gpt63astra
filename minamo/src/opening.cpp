#include "core.h"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace minamo {
namespace {
using Book=std::unordered_map<uint64_t,Move>;

// 盤面から合法手を選び直し、登録時に手順全体を検査する。
// 同じ局面に合流したときは先に書いた本線を採用し、別の着手以降も分岐として残す。
Book makeBook() {
    Book table;
    auto add=[&](State s,const char* moves) {
        std::istringstream in(moves);
        std::string token;
        while (in>>token) {
            List list;
            legal(s,list);
            auto move=std::find_if(list.begin(),list.end(),[&](Move m){return notation(m)==token;});
            if (move==list.end()) throw std::logic_error("定跡に非合法手 "+token+" / "+moves);
            table.try_emplace(s.key,*move);
            apply(s,*move);
        }
        return s;
    };
    State start;
    if (!load(Initial,start)) throw std::logic_error("初期局面を読み込めません");

    // 相掛かり。飛車先の歩を交換し、飛車を引いてから角道を開ける。
    auto rook=add(start,"2g2f 8c8d");
    auto push=add(rook,"2f2e 8d8e");
    auto golds=add(push,"6i7h 4a3b");
    auto silvers=add(golds,"3i3h 7a7b");
    auto edge=add(silvers,"9g9f 1c1d 1g1f 9c9d");
    auto exchange=add(edge,"2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8b");
    add(exchange,"7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c 8h7g 5a4b 5i6h");
    add(silvers,"9g9f 9c9d 1g1f 1c1d");
    add(silvers,"1g1f 1c1d 9g9f 9c9d");
    add(silvers,"2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8b");
    add(silvers,"7g7f 8e8f 8g8f 8b8f 2h2f");
    auto quick=add(golds,"2e2d 2c2d 2h2d P*2c");
    auto retreat=add(quick,"2d2h 8e8f 8g8f 8b8f P*8g");
    add(retreat,"8f8b 3i3h 7a7b 9g9f 1c1d 1g1f 9c9d");
    add(retreat,"8f8d 3i3h 7a7b 7g7f 3c3d 8h2b+ 3a2b 7i8h");
    add(quick,"2d2f 7a7b 3i3h 9c9d 9g9f 1c1d 1g1f");
    add(push,"6i7h 8e8f 8g8f 8b8f P*8g 8f8d");
    add(rook,"2f2e 3c3d 2e2d 2c2d 2h2d");

    // 角換わり。飛車先を受け、角交換後は腰掛け銀の形を目指す。
    auto bishop=add(start,"7g7f 8c8d");
    auto diagonal=add(bishop,"2g2f 8d8e 8h7g 3c3d");
    auto trade=add(diagonal,"7i8h 4a3b 6i7h 2b7g+ 8h7g 3a4b");
    add(trade,"3i3h 7a7b 2f2e 4b3c 3g3f 7c7d 3h3g 7b7c 5i6h 5a4b");
    add(diagonal,"7i8h 2b7g+ 8h7g 3a2b 6i7h 2b3c 3i3h 4a3b 2f2e 7a7b");
    add(diagonal,"7i8h 4a3b 6i7h 2b7g+ 8h7g 3a2b 3i3h 2b3c 2f2e 7a7b");
    add(rook,"7g7f 8d8e 8h7g 3c3d");
    add(bishop,"2g2f 3c3d 2f2e 8d8e 6i7h 4a3b");
    add(start,"7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c 8h7g 8c8d 2g2f 8d8e 6i7h 4a3b");

    // 後手が角道を開けた場合。角で飛車先を受けたら対振り飛車の駒組みへ。
    auto open=add(start,"2g2f 3c3d 2f2e");
    auto closed=add(open,"2b3c 7g7f 4c4d");
    add(closed,"3i4h 3a3b 5i6h 8b4b 6h7h 4a5b 5g5f 5a6b");
    add(open,"4c4d 2e2d 2c2d 2h2d");
    add(open,"8c8d 7g7f 8d8e 6i7h 4a3b");
    add(open,"2b3c 7g7f 3c8h+ 7i8h 3a2b 8h7g 2b3c 6i7h 4a3b 3i3h 8c8d");
    auto fourth=add(closed,"3i4h 8b4b 5i6h 3a3b 6h7h 5a6b 5g5f 6b7b");
    add(fourth,"6i5h 7b8b 8h7g 7a7b 9g9f 9c9d");
    add(closed,"3i4h 8b3b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b 6i5h");
    add(closed,"3i4h 5c5d 5i6h 8b5b 6h7h 5a6b 5g5f 6b7b 6i5h");
    add(start,"7g7f 3c3d 2g2f 4c4d 2f2e 2b3c");
    add(start,"2g2f 3c3d 7g7f 2b8h+ 7i8h 2a3c 3i4h 5a4b");

    // 横歩取り。双方が飛車先の歩を交換する。
    auto cross=add(start,"7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b");
    add(cross,"2e2d 2c2d 2h2d 8e8f 8g8f 8b8f 2d3d 2b3c 3d3f 8f8d 3f2f");
    add(cross,"2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8b");
    add(cross,"2e2d 2c2d 2h2d 8e8f 8g8f 8b8f 2d3d 2b8h+ 7i8h 8f7f");

    // 矢倉と雁木。角道を止めた後、銀を上がる順の違いも局面で合流する。
    auto block=add(bishop,"6g6f 3c3d");
    auto yagura=add(block,"7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b");
    add(yagura,"6h7g 4b3c 2g2f 4c4d 5h6g 5a4a 3i4h 6a5b");
    add(yagura,"6h6g 4c4d 2g2f 4b4c 3i4h 6a5b 4h5g 6b5c");
    add(bishop,"7i6h 3c3d 6g6f 7a6b");
    add(bishop,"6g6f 8d8e 8h7g 3c3d");
    add(start,"7g7f 3c3d 6g6f 8c8d");

    // 振り飛車に対しては玉を飛車から離し、角頭の歩を伸ばしておく。
    auto ranging=add(block,"8h7g 8d8e");
    auto mino=add(ranging,"2h6h 5a4b 5i4h 4b3b 4h3h 5c5d 3h2h 3a4b");
    add(mino,"3i3h 4a5b 7i7h 7a6b 7h6g 6b5c");
    add(ranging,"2h7h 5a4b 5i4h 4b3b 4h3h 5c5d 3h2h 3a4b 3i3h 4a5b");
    add(ranging,"2h8h 7a6b 7i6h 5a4b 6h6g 4b3b 5i4h 5c5d 4h3h 3a4b");
    add(ranging,"9g9f 5a4b 2h7h 4b3b 5i4h 5c5d 4h3h 3a4b");
    add(bishop,"7f7e 8d8e 7i7h");

    // 中飛車には居飛車で玉を右側に囲う。
    add(start,"5g5f 8c8d 2h5h 8d8e 7g7f 8e8f 8g8f 8b8f");
    add(start,"5g5f 8c8d 2h5h 8d8e 7g7f 3c3d 8h7g 5a4b 5i4h 4b3b");
    add(start,"5g5f 8c8d 7g7f 8d8e 8h7g 3c3d 2h5h");
    add(bishop,"5g5f 8d8e 8h7g 3c3d 2h5h");
    add(start,"2g2f 5c5d 2f2e 3a3b 7g7f 8b5b 3i4h 5a6b 5i6h");
    add(start,"1g1f 8c8d 7g7f 8d8e 8h7g 3c3d 6g6f 5a4b");
    add(start,"9g9f 8c8d 7g7f 8d8e 8h7g 3c3d 6g6f 5a4b");
    return table;
}
}

/// 手番と持駒も含む局面キーで定跡手を引く。未登録なら探索に委ねる。
Move opening(const State& s) {
    static const auto book=makeBook();
    auto entry=book.find(s.key);
    if (entry==book.end()) return 0;
    List list;
    legal(s,list);
    return std::find(list.begin(),list.end(),entry->second)!=list.end() ? entry->second : 0;
}
}
