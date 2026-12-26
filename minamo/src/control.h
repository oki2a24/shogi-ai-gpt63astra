#pragma once
#include "core.h"

namespace minamo {
/// go の時計。値はミリ秒、手番別の残り時間は省略時にゼロとして扱う。
struct Request {
    int remaining[2]{}, increment[2]{}, byo=0, fixed=-1;
    int depth=96;
    uint64_t nodes=0;
    bool timed=false, ponder=false, infinite=false, mate=false, restricted=false;
    std::vector<std::string> choices;
};

/// 次の反復に進む期限と、読みを打ち切る期限。単位は開始からのミリ秒。
struct Allocation { int target, ceiling; };

Request parseGo(std::string_view text);
Allocation allocate(const Request& r,int turn,int ply,int margin);
}
