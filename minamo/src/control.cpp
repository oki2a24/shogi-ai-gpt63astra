#include "control.h"
#include <algorithm>
#include <charconv>
#include <sstream>

namespace minamo {
namespace {
constexpr int Week=7*24*60*60*1000;
uint64_t readCount(std::istream& input) {
    std::string token;
    if (!(input>>token)) return 0;
    uint64_t n=0;
    auto end=token.data()+token.size();
    auto r=std::from_chars(token.data(),end,n);
    return (r.ec==std::errc{} && r.ptr==end) ? n : 0;
}
}

/// GUIのコマンドを探索条件に変換する。数値の欠落や桁あふれは0として扱う。
Request parseGo(std::string_view text) {
    std::istringstream input{std::string(text)};
    Request r;
    bool hasLimit=false;
    for (std::string word;input>>word;) {
        if (word=="go") continue;
        if (word=="infinite") r.infinite=true;
        else if (word=="ponder") r.ponder=true;
        else if (word=="searchmoves") r.restricted=true;
        else if (word=="depth") {
            r.depth=int(std::clamp<uint64_t>(readCount(input),1,96));
            hasLimit=true;
        } else if (word=="nodes") {
            r.nodes=std::max<uint64_t>(1,readCount(input));
            hasLimit=true;
        } else if (word=="mate") {
            r.mate=true;
        } else {
            int* slot=nullptr;
            if (word=="btime") slot=&r.remaining[Black];
            if (word=="wtime") slot=&r.remaining[White];
            if (word=="binc") slot=&r.increment[Black];
            if (word=="winc") slot=&r.increment[White];
            if (word=="byoyomi") slot=&r.byo;
            if (word=="movetime" || r.mate) slot=&r.fixed;
            if (slot) {
                r.timed=true;
                if (r.mate) {
                    std::istringstream value(word);
                    *slot=int(std::min<uint64_t>(Week,readCount(value)));
                } else *slot=int(std::min<uint64_t>(Week,readCount(input)));
            } else if (r.restricted) r.choices.push_back(word);
        }
    }
    if (!hasLimit && !r.timed && !r.infinite) {
        r.timed=true;
        r.fixed=1000;
    }
    return r;
}

/// 秒読みを加えた実残高の範囲で、終盤ほど残りの一手に長く配分する。
Allocation allocate(const Request& r,int turn,int ply,int margin) {
    int bank=r.remaining[turn];
    int available=r.fixed>=0 ? r.fixed : bank+r.byo;
    // 短い時計でも設定した通信余裕を優先する。極端に短ければ原則2/3を思考に残す。
    int reserve=std::min(margin,std::max(5,available/3));
    int usable=std::max(0,available-reserve);
    if (r.fixed>=0 || bank==0) return {usable,usable};
    int horizon=std::clamp(45-ply/4,15,40);
    int64_t goal=bank/horizon+r.byo+int64_t(r.increment[turn])*9/10;
    // 反復一回の長さにはばらつきがある。余裕がある場合にも残高を使い切らない。
    int target=int(std::min<int64_t>(usable,std::max<int64_t>(4,goal-reserve)));
    int hard=int(std::min<int64_t>(usable,2LL*target+target/3));
    return {target,hard};
}
}
