#include "core.h"
#include <charconv>
#include <sstream>

namespace minamo {
namespace {
constexpr std::string_view symbols=" PLNSBRGK";

int decode(char c) {
    bool white=c>='a' && c<='z';
    auto index=symbols.find(white ? c-'a'+'A' : c);
    return index==symbols.npos ? 0 : piece(white,index);
}

// 持駒は枚数分を加算する。下位1ビットは手番だけで使う。
constexpr auto keys=[] {
    struct Keys { uint64_t square[81][32],hand[2][8]; } k{};
    uint64_t seed=0x41c9dbcc40176a49ULL;
    auto next=[&] {
        seed^=seed<<13;
        seed^=seed>>7;
        seed^=seed<<17;
        return seed<<1;
    };
    for (auto& row:k.square) for (auto& key:row) key=next();
    for (auto& row:k.hand) for (auto& key:row) key=next();
    return k;
}();

void place(State& s,int i,int p) {
    s.sq[i]=p;
    s.side[owner(p)]|=bit(i);
    s.type[kind(p)]|=bit(i);
    if (kind(p)==King) s.king[owner(p)]=i;
    s.key+=keys.square[i][p];
}

void remove(State& s,int i,int p) {
    s.sq[i]=0;
    s.side[owner(p)]^=bit(i);
    s.type[kind(p)]^=bit(i);
    s.key-=keys.square[i][p];
}
}

/// SFENを読み取り、形式と駒数を確認してから局面を置き換える。
bool load(std::string_view sfen,State& out) {
    std::istringstream input{std::string(sfen)};
    std::string board,turn,hand,number,extra;
    if (!(input>>board>>turn>>hand>>number) || input>>extra) return false;
    unsigned ply;
    auto end=number.data()+number.size();
    auto parsed=std::from_chars(number.data(),end,ply);
    if (parsed.ec!=std::errc{} || parsed.ptr!=end) return false;
    if (turn!="b" && turn!="w") return false;
    State s;
    s.turn=turn=="b" ? Black : White;
    s.key=s.turn;

    int remaining[]={0,18,4,4,4,2,2,4,2};
    int x=0,y=0;
    bool up=false;
    for (char c:board) {
        if (!up && c=='/') {
            if (x!=9 || ++y>=9) return false;
            x=0;
        } else if (!up && c>='1' && c<='9') {
            x+=c-'0';
            if (x>9) return false;
        } else if (!up && c=='+') {
            up=true;
        } else {
            int p=decode(c),t=kind(p);
            if (x>=9 || !p || (up && t>=Gold) || --remaining[t]<0) return false;
            if (t==King && s.king[owner(p)]!=None) return false;
            place(s,9*y+x++,up ? p+8 : p);
            up=false;
        }
    }
    if (up || y!=8 || x!=9 || !s.type[King]) return false;

    if (hand!="-") {
        int count=0;
        for (char c:hand) {
            if (c>='0' && c<='9') {
                count=count*10+c-'0';
                if (!count || count>18) return false;
                continue;
            }
            int p=decode(c),t=kind(p),side=owner(p);
            if (!p || t==King || s.stock[side][t]) return false;
            if (!count) count=1;
            if ((remaining[t]-=count)<0) return false;
            s.stock[side][t]=count;
            s.key+=keys.hand[side][t]*count;
            count=0;
        }
        if (count) return false;
    }
    out=s;
    return true;
}

/// 合法手をUSI形式に変換する。無効手は投了として扱う。
std::string notation(Move m) {
    if (!m) return "resign";
    std::string result;
    auto append=[&](int i) {
        result+='9'-i%9;
        result+='a'+i/9;
    };
    if (isDrop(m)) {
        result+=symbols[dropped(m)];
        result+='*';
    } else append(src(m));
    append(dst(m));
    if (promotes(m)) result+='+';
    return result;
}

/// 合法手を適用し、盤面と持駒、手番、局面キーを差分更新する。
void apply(State& s,Move m) {
    int side=s.turn,a=src(m),b=dst(m);
    if (isDrop(m)) {
        int t=dropped(m);
        --s.stock[side][t];
        s.key-=keys.hand[side][t];
        place(s,b,piece(side,t));
    } else {
        int moving=s.sq[a],captured=s.sq[b];
        remove(s,a,moving);
        if (captured) {
            int t=original(kind(captured));
            remove(s,b,captured);
            ++s.stock[side][t];
            s.key+=keys.hand[side][t];
        }
        place(s,b,promotes(m) ? moving+8 : moving);
    }
    s.turn^=1;
    s.key^=1;
}
}
