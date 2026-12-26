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

namespace {
// 逆向き同士を並べる。偶数方向はマス番号が減り、奇数方向は増える。
enum Direction { North,South,West,East,NW,SE,NE,SW };
constexpr Bits camp[]={bit(27)-1,Board^(bit(54)-1)};
constexpr Bits last[]={bit(9)-1,Board^(bit(72)-1)};
constexpr Bits lastTwo[]={bit(18)-1,Board^(bit(63)-1)};

constexpr auto masks=[] {
    struct Masks { Bits step[32][81],ray[8][81],file[9]; } m{};
    constexpr int dx[]={0,0,-1,1,-1,1,1,-1};
    constexpr int dy[]={-1,1,0,0,-1,1,-1,1};
    auto square=[](int x,int y) -> Bits {
        return x>=0 && x<9 && y>=0 && y<9 ? bit(y*9+x) : 0;
    };
    for (int i=0;i<81;i++) {
        int x=i%9,y=i/9;
        m.file[x]|=bit(i);
        for (int d=0;d<8;d++) {
            for (int n=1;n<=8;n++)
                m.ray[d][i]|=square(x+n*dx[d],y+n*dy[d]);
        }
        for (int c=0;c<2;c++) {
            int f=c==Black ? -1 : 1;
            Bits pawn=square(x,y+f);
            Bits knight=square(x-1,y+2*f)|square(x+1,y+2*f);
            Bits front=square(x-1,y+f)|square(x+1,y+f);
            Bits cross=pawn|square(x,y-f)|square(x-1,y)|square(x+1,y);
            Bits diag=front|square(x-1,y-f)|square(x+1,y-f);
            m.step[piece(c,Pawn)][i]=pawn;
            m.step[piece(c,Knight)][i]=knight;
            m.step[piece(c,Silver)][i]=pawn|diag;
            for (int t:{Gold,Tokin,ProLance,ProKnight,ProSilver})
                m.step[piece(c,t)][i]=cross|front;
            m.step[piece(c,King)][i]=cross|diag;
            m.step[piece(c,Horse)][i]=cross;
            m.step[piece(c,Dragon)][i]=diag;
        }
    }
    return m;
}();

int highest(Bits b) {
    uint64_t high=b>>64;
    return high ? 127-std::countl_zero(high) : 63-std::countl_zero(uint64_t(b));
}

// 最初の障害物までを含み、その先を同じ向きの光線で削る。
Bits reach(int d,int i,Bits occupied) {
    Bits ray=masks.ray[d][i],block=ray&occupied;
    if (!block) return ray;
    int stop=d%2 ? pop(block) : highest(block);
    return ray^masks.ray[d][stop];
}

Bits fourWays(int d,int i,Bits occupied) {
    return reach(d,i,occupied)|reach(d+1,i,occupied)
          |reach(d+2,i,occupied)|reach(d+3,i,occupied);
}

Bits between(int a,int b) {
    for (int d=0;d<8;d++)
        if (masks.ray[d][a]&bit(b)) return masks.ray[d][a]&masks.ray[d^1][b];
    return 0;
}

int population(Bits b) {
    return std::popcount(uint64_t(b))+std::popcount(uint64_t(b>>64));
}
}

/// 駒の利きには味方の占有マスも含め、遠方への利きは最初の駒で止める。
Bits attacks(int pc,int square,Bits occupied) {
    Bits step=masks.step[pc][square];
    switch (kind(pc)) {
    case Lance: return reach(owner(pc),square,occupied);
    case Bishop: case Horse: return step|fourWays(NW,square,occupied);
    case Rook: case Dragon: return step|fourWays(North,square,occupied);
    default: return step;
    }
}

/// 対象マスから逆向きの利きを調べ、指定した占有状態に残る攻撃駒を返す。
Bits attackers(const State& s,int target,int by,Bits occupied) {
    if (target==None) return 0;
    auto& t=s.type;
    int rev=by^1;
    Bits gold=t[Gold]|t[Tokin]|t[ProLance]|t[ProKnight]|t[ProSilver];
    Bits near=(t[Pawn]&masks.step[piece(rev,Pawn)][target])
             |(t[Knight]&masks.step[piece(rev,Knight)][target])
             |(t[Silver]&masks.step[piece(rev,Silver)][target])
             |(gold&masks.step[piece(rev,Gold)][target])
             |((t[King]|t[Horse]|t[Dragon])&masks.step[King][target]);
    Bits straight=t[Rook]|t[Dragon]|(t[Lance]&masks.ray[rev][target]);
    Bits diagonal=t[Bishop]|t[Horse];
    Bits result=near|(straight&fourWays(North,target,occupied))
                    |(diagonal&fourWays(NW,target,occupied));
    return result&s.side[by]&occupied;
}

/// 指定側に対象マスへの利きがあるか調べる。
bool attacked(const State& s,int target,int by) {
    return attackers(s,target,by,s.occupied())!=0;
}

/// 手番側の玉への王手を調べる。片玉で自玉がなければ王手なしとする。
bool checked(const State& s) {
    return attacked(s,s.king[s.turn],s.turn^1);
}

namespace {
// 自玉と長い利きの間に一枚だけある駒を探す。
Bits shields(const State& s,int king,int by) {
    if (king==None) return 0;
    Bits straight=(s.type[Rook]|s.type[Dragon]
                  |(s.type[Lance]&masks.ray[by^1][king]))&s.side[by];
    Bits diagonal=(s.type[Bishop]|s.type[Horse])&s.side[by];
    Bits result=0;
    for (int d=0;d<8;d++) {
        Bits candidates=masks.ray[d][king]&(d<NW ? straight : diagonal);
        if (candidates) {
            int attacker=d%2 ? pop(candidates) : highest(candidates);
            Bits block=masks.ray[d][king]&masks.ray[d^1][attacker]&s.occupied();
            if (!(block&(block-1))) result|=block;
        }
    }
    return result;
}

// 遮っている駒が同じ直線上に残る手は、長い利きを引き続き遮る。
Bits along(int king,int blocker) {
    for (int d=0;d<8;d++)
        if (masks.ray[d][king]&bit(blocker)) return masks.ray[d][king];
    return 0;
}

bool pawnMate(const State& s,Move m) {
    State next=s;
    apply(next,m);
    List replies;
    // 歩の王手には合駒ができないため、ここから打ち歩詰めの再判定は起きない。
    legal(next,replies);
    return replies.count==0;
}

template<Gen mode>
void generate(const State& s,List& out,Bits permit) {
    int us=s.turn,them=us^1,king=s.king[us],enemy=s.king[them];
    Bits own=s.side[us],other=s.side[them],occupied=own|other;
    Bits pinned=shields(s,king,them)&own;
    Bits discover=mode==Gen::Checks ? shields(s,enemy,us)&own : 0;
    Bits targets=Board&~(own|s.type[King]);
    Bits from=own;
    while (from) {
        int a=pop(from),pc=s.sq[a],t=kind(pc);
        Bits to=attacks(pc,a,occupied)&targets;
        if (t!=King) to&=permit;
        if (!to) continue;
        if (pinned&bit(a)) to&=along(king,a);

        Bits up=t<Gold ? (bit(a)&camp[us] ? to : to&camp[us]) : 0;
        Bits plain=to;
        if (t<=Knight) plain&=~(t==Knight ? lastTwo[us] : last[us]);
        if constexpr (mode==Gen::Tactical) plain&=other;
        if constexpr (mode==Gen::Checks) {
            // 直接王手の着地点を敵玉から逆算し、開き王手になる着地点を加える。
            Bits open=(discover&bit(a)) ? ~along(enemy,a) : 0;
            Bits vacant=occupied^bit(a);
            plain&=open|attacks(piece(them,t),enemy,vacant);
            if (up) up&=open|attacks(piece(them,t+8),enemy,vacant);
        }
        to=plain|up;
        while (to) {
            int b=pop(to);
            if (t==King && attackers(s,b,them,occupied^bit(a))) continue;
            if (up&bit(b)) out.items[out.count++]=encode(a,b,true);
            if (plain&bit(b)) out.items[out.count++]=encode(a,b);
        }
    }
    if constexpr (mode==Gen::Tactical) return;
    Bits empty=permit&~occupied;
    for (int t=Pawn;t<=Gold;t++) {
        if (!s.stock[us][t]) continue;
        Bits to=empty;
        if (t<=Knight) to&=~(t==Knight ? lastTwo[us] : last[us]);
        if (t==Pawn) {
            Bits pawns=own&s.type[Pawn];
            while (pawns) to&=~masks.file[pop(pawns)%9];
        }
        if (mode==Gen::Checks) to&=attacks(piece(them,t),enemy,occupied);
        while (to) {
            int b=pop(to);
            Move m=encode(80+t,b);
            if (t==Pawn && b+dir(us)==enemy && enemy!=None && pawnMate(s,m)) continue;
            out.items[out.count++]=m;
        }
    }
}
}

/// 王手中は回避手に絞り、二歩、打ち歩詰め、行き所のない駒、自玉の露出を除く。
void legal(const State& s,List& out,Gen mode) {
    out.count=0;
    int king=s.king[s.turn],them=s.turn^1;
    if (mode==Gen::Checks && s.king[them]==None) return;
    Bits checkers=attackers(s,king,them,s.occupied());
    Bits permit=Board;
    if (checkers) {
        int attacker=pop(checkers);
        permit=checkers ? 0 : between(king,attacker)|bit(attacker);
        if (mode==Gen::Tactical) mode=Gen::All;
    }
    switch (mode) {
    case Gen::All: generate<Gen::All>(s,out,permit); break;
    case Gen::Tactical: generate<Gen::Tactical>(s,out,permit); break;
    case Gen::Checks: generate<Gen::Checks>(s,out,permit); break;
    }
}

/// 敵陣の玉以外の駒が10枚以上あり、王手を受けず、先手28点・後手27点に達したか調べる。
bool canDeclare(const State& s) {
    int us=s.turn;
    if (!(camp[us]&bit(s.king[us])) || checked(s)) return false;
    Bits pieces=s.side[us]&camp[us]&~s.type[King];
    int score=population(pieces);
    if (score<10) return false;
    score+=4*population(pieces&(s.type[Rook]|s.type[Dragon]|s.type[Bishop]|s.type[Horse]));
    for (int t=Pawn;t<=Gold;t++) score+=s.stock[us][t]*(t==Rook || t==Bishop ? 5 : 1);
    return score>=28-us;
}
}
