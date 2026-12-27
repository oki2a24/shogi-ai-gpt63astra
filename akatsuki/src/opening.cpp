#include "opening.hpp"
#include <algorithm>
#include <sstream>
#include <unordered_map>

namespace dawn {
const std::vector<std::string_view> &openings() {
    // 先手は飛車先から入り、後手は相手の角道と飛車先を見て応じる。
    static const std::vector<std::string_view> lines={
        // 相掛かり。早い歩交換と端歩を突く進行。
        "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 7a7b 9g9f 1c1d 1g1f 9c9d 2e2d 2c2d 2h2d P*2c 2d2f 8e8f 8g8f 8b8f P*8g 8f8d 7g7f 7c7d 3g3f",
        "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 7a7b 9g9f 9c9d 5i5h 5a5b 3g3f 7c7d 3h3g",
        "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 8e8f 8g8f 8b8f P*8g 8f8d 2e2d 2c2d 2h2d P*2c 2d2f",
        "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8b 3i3h 7a7b 7g7f",
        // 角換わりから腰掛け銀、早繰り銀。
        "2g2f 8c8d 2f2e 3c3d 7g7f 2b8h+ 7i8h 8d8e 8h7g 3a2b 3i3h 2b3c 6i7h 4a3b 3g3f 7a7b 3h3g 7c7d 4g4f 7b7c 3g4h",
        "2g2f 3c3d 2f2e 2b3c 7g7f 3c8h+ 7i8h 3a2b 3i3h 2b3c 3g3f 8c8d 8h7g 4a3b 6i7h 7a7b 3h3g",
        "7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+ 8h7g 3a2b 2f2e 2b3c 3i3h 7a7b 3g3f 7c7d 3h3g 7b7c 3g4f 5a4b 5i6h 6c6d",
        // 角道を止める振り飛車には左美濃または舟囲い。
        "2g2f 3c3d 2f2e 2b3c 7g7f 4c4d 3i4h 8b4b 5i6h 3a3b 6h7h 5a6b 5g5f 6b7b 8h7g 7b8b 7i6h 7a7b 6h5g",
        "2g2f 3c3d 2f2e 2b3c 7g7f 4c4d 3i4h 8b3b 5i6h 3a4b 6h7h 5a6b 5g5f 6b7b 4i5h 7b8b 9g9f",
        "7g7f 8c8d 6g6f 3c3d 8h7g 8d8e 2h6h 5a4b 5i4h 4b3b 4h3h 4a5b 3h2h 5c5d 3i3h 7a6b 7i7h 6b5c",
        "7g7f 8c8d 7f7e 8d8e 8h7g 3c3d 2h7h 5a4b 5i4h 4b3b 4h3h 4a5b",
        "5g5f 8c8d 2h5h 3c3d 7g7f 5a4b 5i4h 4b3b 4h3h 8d8e 8h7g 5c5d 3h2h 7a6b",
        // 矢倉と雁木。
        "7g7f 8c8d 7i6h 3c3d 6g6f 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b 6h7g 4b3c 8h7i 4c4d 7i6h 6a5b 5h6g 5b4c",
        "7g7f 8c8d 6g6f 3c3d 7i6h 7a6b 5g5f 5c5d 6h6g 3a4b 4i5h 4c4d 3i4h 4b4c 4h5g 4a3b",
        "7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f 8g8f 8b8f 2d3d 2b3c 5i5h 5a4a 3i4h",
        "7g7f 3c3d 6g6f 8c8d 8h7g 8d8e 2h6h 5a4b 5i4h 4b3b 4h3h 4a5b 3h2h 5c5d",
    };
    return lines;
}

Move book(const Board &b) {
    if (b.ply>40) return 0;
    static const auto index=[] {
        std::unordered_map<Key,Move> table;
        for (auto line:openings()) {
            Board p=read(Start);
            std::istringstream input{std::string(line)};
            for (std::string text;input>>text;) {
                Move m=findMove(p,text);
                if (!m) throw std::logic_error("定跡手が不正です");
                table.emplace(p.key,m);
                p=play(p,m);
            }
        }
        return table;
    }();
    auto it=index.find(b.key);
    if (it==index.end()) return 0;
    List moves;
    generate(b,moves);
    return std::find(moves.begin(),moves.end(),it->second)==moves.end()?0:it->second;
}
}
