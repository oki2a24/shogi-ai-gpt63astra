#include "shogi.hpp"
#include <algorithm>
#include <cassert>
#include <sstream>
#include <unordered_map>

namespace shogi {
namespace {
// 平手からの手順。重複局面では先に書いた順を採用し、他の手は相手の変化に備える。
constexpr const char* lines[] = {
    // 角換わり腰掛け銀
    "7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+ 8h7g 3a2b "
    "3i3h 2b3c 2f2e 7a6b 4g4f 6c6d 3h4g 6b6c 5i6h 5a4b 3g3f 7c7d "
    "2i3g 8a7c 9g9f 9c9d 1g1f 1c1d 2h2i 8b8a 4i4h 6a6b 4g5f 6c5d 6h7i 4b3a",
    "7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 3i3h 2b7g+ 8h7g 3a2b 6i7h 2b3c",
    "7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 2b7g+ 8h7g 4a3b 6i7h 3a2b 3i3h 2b3c",
    "7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 7a6b 3i3h 2b7g+ 8h7g 3a2b 2f2e 2b3c",
    "7g7f 8c8d 2g2f 8d8e 8h7g 4a3b 7i8h 3c3d 6i7h 2b7g+",
    "7g7f 8c8d 2g2f 8d8e 8h7g 7a6b 7i8h 3c3d 6i7h 4a3b 3i3h 2b7g+ 8h7g 3a2b 2f2e 2b3c",

    // 先後の角交換と、一手損角換わり
    "7g7f 3c3d 2g2f 2b8h+ 7i8h 3a2b 3i3h 2b3c 2f2e 4a3b 6i7h 8c8d 8h7g 7a6b "
    "3g3f 5a4b 3h3g 6c6d 3g4f 6b6c 5i6h",
    "7g7f 3c3d 8h2b+ 3a2b 7i8h 8c8d 8h7g 2b3c 2g2f 4a3b 6i7h 7a6b 3i3h",
    "7g7f 3c3d 2g2f 3a3b 8h2b+",

    // 横歩取り
    "7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f "
    "8g8f 8b8f 2d3d 2b3c 3d3f 8f8d 3f2f 3a2b P*8g 5a4a 2f2h P*2c",
    "7g7f 3c3d 2g2f 4a3b 2f2e 8c8d 6i7h 8d8e 2e2d 2c2d",
    "7g7f 3c3d 2g2f 8c8d 2f2e 4a3b 6i7h 8d8e 2e2d 2c2d",

    // 相掛かり、早めの飛車先交換
    "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 7a7b 9g9f 9c9d 2e2d 2c2d 2h2d P*2c "
    "2d2h 8e8f 8g8f 8b8f P*8g 8f8d 7g7f 3c3d 5i5h 5a5b",
    "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8d 7g7f 3c3d",
    "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 7g7f 3c3d 2e2d 2c2d",
    "2g2f 8c8d 7g7f 8d8e 8h7g 3c3d 7i8h 4a3b",
    "2g2f 3c3d 2f2e 2b3c 7g7f 4c4d 3i4h 8b4b",

    // 矢倉
    "7g7f 8c8d 6g6f 3c3d 7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b "
    "5i6i 5a4a 6h7g 6a5b 2g2f 4b3c 3i4h 2b3a 5h6g 4c4d 8h7i 5b4c "
    "7i6h 3a6d 6i7i 4a3a 7i8h 3a2b",
    "7g7f 8c8d 7i6h 3c3d 6g6f 7a6b 5g5f 5c5d",
    "7g7f 3c3d 6g6f 8c8d 7i6h 7a6b 5g5f 5c5d",
    "7g7f 8c8d 6g6f 8d8e 8h7g 3c3d 7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b",

    // 後手の四間飛車・三間飛車・中飛車に対して急戦の駒組み
    "7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 8b4b 5i6h 7a7b 6h7h 5a6b "
    "5g5f 6b7a 4i5h 7a8b 7i6h 3a3b 6h5g 3b4c 3g3f 5c5d 5g4f",
    "7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 8b3b 5i6h 5a6b 6h7h 6b7b "
    "5g5f 7b8b 4i5h 7a7b 9g9f 9c9d 7i6h 3a4b 6h5g",
    "7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 5c5d 5i6h 8b5b 6h7h 5a6b 5g5f 6b7b 4i5h 7b8b",
    "7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 3a3b 5i6h 8b4b 6h7h 5a6b 5g5f 6b7b 4i5h 7b8b",
    "7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 8b4b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b 4i5h 7a7b",
    "7g7f 3c3d 2g2f 5c5d 2f2e 2b3c 3i4h 8b5b 5i6h 5a6b 6h7h 6b7b 4i5h 7b8b",
    "7g7f 5c5d 2g2f 3c3d 2f2e 2b3c 3i4h 8b5b",
    "7g7f 3c3d 2g2f 3d3e 4g4f 8b3b 4i4h 5a6b 3i3h 6b7b",

    // 先手の振り飛車に対する居飛車
    "7g7f 8c8d 6g6f 3c3d 8h7g 8d8e 7i7h 5a4b 2h6h 4b3b 5i4h 7a6b "
    "4h3h 5c5d 3h2h 4a5b 3i3h 6b5c",
    "7g7f 8c8d 7f7e 8d8e 8h7g 3c3d 6g6f 5a4b 2h7h 4b3b 5i4h 7a6b 4h3h 5c5d 3h2h 4a5b",
    "5g5f 8c8d 2h5h 8d8e 7g7f 3c3d 8h7g 5a4b 5i4h 4b3b 4h3h 7a6b 3h2h 5c5d",
    "7g7f 8c8d 5g5f 8d8e 8h7g 3c3d 2h5h 5a4b 5i4h 4b3b 4h3h 7a6b 3h2h 5c5d"
};

using Book = std::unordered_map<uint64_t,Move>;

Book make_book() {
    Book entries;
    Position initial;
    if (!parse_sfen(START,initial)) return entries;
    for (auto line:lines) {
        Position p=initial;
        std::istringstream stream(line);
        std::string text;
        while (stream >> text) {
            Moves legal;
            generate(p,legal);
            auto it=std::find_if(legal.begin(),legal.end(),[&](Move m){ return usi(m)==text; });
            assert(it!=legal.end() && "定跡に非合法手があります");
            if (it==legal.end()) break;
            entries.emplace(p.key,*it);
            play(p,*it);
        }
    }
    return entries;
}
}

/// 手順前後を局面キーで吸収し、登録手が現局面で合法な場合だけ返す。
Move book(const Position& p) {
    static const auto entries=make_book();
    auto it=entries.find(p.key);
    if (it==entries.end()) return 0;
    Moves legal;
    generate(p,legal);
    return std::find(legal.begin(),legal.end(),it->second)!=legal.end() ? it->second : 0;
}
}
