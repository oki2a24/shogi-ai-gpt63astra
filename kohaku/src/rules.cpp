#include "shogi.hpp"

#include <cassert>
#include <charconv>
#include <cstdlib>
#include <sstream>
#include <string_view>

namespace shogi {
namespace {
constexpr std::string_view names=" PLNSGBRK";
constexpr int stock[]={0,18,4,4,4,4,2,2,2};

// 北から時計回りに8方向。後手の利きは4方向ずらして作る。
constexpr int dx[]={0,1,1,1,0,-1,-1,-1};
constexpr int dy[]={-1,-1,0,1,1,1,0,-1};
constexpr int orthogonal=0x55, diagonal=0xaa;
constexpr int gold=0xd7, silver=0xab;
constexpr int steps[]={0,1,0,0,silver,gold,0,0,255,gold,gold,gold,gold,orthogonal,diagonal};
constexpr int slides[]={0,0,1,0,0,0,diagonal,orthogonal,0,0,0,0,0,diagonal,orthogonal};

/// 一段の利きの行き先、または一直線の射線。
struct Squares {
    uint8_t count=0, sq[8]{};
};

/// 不変の幾何情報と局面キーの乱数表。
struct Tables {
    Squares rays[81][8], jump[2][15][81];
    uint8_t slide[2][15]{}, adjacent[2][15]{};
    uint16_t nearTypes[2][8]{}, farTypes[2][8]{};
    uint8_t direction[81][81]{};
    uint64_t board[29][81], hand[2][8][18];

    /// 盤端を含む利きの幾何と、再現可能な局面キーを用意する。
    Tables() {
        for (int a=0;a<81;++a) {
            for (int d=0;d<8;++d) {
                Squares& r=rays[a][d];
                int x=a%9+dx[d], y=a/9+dy[d];
                while (unsigned(x)<9 && unsigned(y)<9) {
                    int b=y*9+x;
                    r.sq[r.count++]=b;
                    direction[a][b]=d+1;
                    x+=dx[d];
                    y+=dy[d];
                }
            }
            for (int s=0;s<2;++s) {
                for (int t=P;t<=D;++t) {
                    auto rotate=[s](int mask) {
                        return s ? ((mask<<4)|(mask>>4))&255 : mask;
                    };
                    slide[s][t]=rotate(slides[t]);
                    adjacent[s][t]=rotate(steps[t]|slides[t]);
                    auto& list=jump[s][t][a];
                    for (int d=0;d<8;++d) {
                        auto& ray=rays[a][d];
                        if (ray.count && (rotate(steps[t]) & (1<<d)))
                            list.sq[list.count++]=ray.sq[0];
                    }
                }
                auto& knights=jump[s][N][a];
                int y=a/9-2*sign(s);
                for (int x:{a%9-1,a%9+1})
                    if (unsigned(y)<9 && unsigned(x)<9)
                        knights.sq[knights.count++]=y*9+x;
            }
        }
        for (int s=0;s<2;++s)
            for (int d=0;d<8;++d)
                for (int t=P;t<=D;++t) {
                    int back=1<<(d^4);
                    if (adjacent[s][t]&back) nearTypes[s][d]|=1<<t;
                    if (slide[s][t]&back) farTypes[s][d]|=1<<t;
                }
        uint64_t state=0x83d54b1438124addULL;
        auto random=[&]() {
            state^=state>>12;
            state^=state<<25;
            state^=state>>27;
            return state*2685821657736338717ULL;
        };
        for (auto& piece:board) for (auto& k:piece) k=random();
        for (auto& player:hand) for (auto& t:player) for (auto& k:t) k=random();
    }
};

const Tables& tables() {
    static const Tables instance;
    return instance;
}

int piece(char c) {
    bool white=c>='a' && c<='z';
    auto pos=names.find(white ? c-'a'+'A' : c);
    return pos==names.npos ? 0 : sign(white)*int(pos);
}

bool zone(int side,int square) {
    return side ? square>=54 : square<27;
}

bool dead(int side,int t,int square) {
    int rank=(side ? 80-square : square)/9;
    return (rank==0 && (t==P || t==L)) || (t==N && rank<2);
}

bool ray_attack(const Tables& tab,int s,int t,int d,bool adjacent) {
    int mask=adjacent ? tab.adjacent[s][t] : tab.slide[s][t];
    return (mask & (1<<(d^4)))!=0;
}

// 王手があれば、玉以外の合法手は王手駒の捕獲か射線への合駒に限られる。
/// 玉に対する王手と、動ける方向に制限のある味方の駒。
struct Safety {
    int checks=0;
    uint8_t pinned[81]{}, reply[81]{};

    /// 玉から見た各射線につき遮る駒を最大2枚まで調べる。
    Safety(const Position& p,const Tables& tab) {
        int s=p.side, k=p.king[s];
        if (k<0) return;
        const auto& knight=tab.jump[s][N][k];
        for (int i=0;i<knight.count;++i) {
            int a=knight.sq[i];
            if (p.board[a]==-sign(s)*N) {
                ++checks;
                reply[a]=1;
            }
        }
        for (int d=0;d<8;++d) {
            const Squares& ray=tab.rays[k][d];
            int blocker=-1;
            for (int i=0;i<ray.count;++i) {
                int a=ray.sq[i], t=-sign(s)*p.board[a];
                if (!t) continue;
                if (t<0 && blocker<0) {
                    blocker=a;
                    continue;
                }
                if (t>0 && ray_attack(tab,s^1,t,d,i==0)) {
                    if (blocker>=0) pinned[blocker]=d+1;
                    else {
                        ++checks;
                        for (int j=0;j<=i;++j) reply[ray.sq[j]]=1;
                    }
                }
                break;
            }
        }
    }
};
} // namespace

/// SFENの形式と駒数を検査し、成功時だけ局面を置換する。詰将棋は片玉も許す。
bool parse_sfen(const std::string& sfen,Position& out) {
    std::istringstream stream(sfen);
    std::string board, turn, hand, number, extra;
    if (!(stream>>board>>turn>>hand>>number) || (stream>>extra)) return false;
    if (turn!="b" && turn!="w") return false;
    unsigned ply;
    const char* end=number.data()+number.size();
    auto read=std::from_chars(number.data(),end,ply);
    if (read.ec!=std::errc{} || read.ptr!=end) return false;
    Position p;
    p.side=turn=="w";
    p.key=p.side;
    const auto& tab=tables();
    int count[9]{}, y=0, x=0;
    bool up=false, blank=false;
    for (char c:board) {
        if (c=='/') {
            if (up || x!=9 || ++y>=9) return false;
            x=0;
        } else if (c>='1' && c<='9') {
            if (up || blank || (x+=c-'0')>9) return false;
            blank=true;
            continue;
        } else if (c=='+') {
            if (up) return false;
            up=true;
        } else {
            int v=piece(c), t=std::abs(v), side=v<0;
            if (!v || x>=9 || ++count[t]>stock[t]) return false;
            int sq=y*9+x++;
            if (up) {
                if (t==G || t==K) return false;
                v=sign(side)*promote(t);
                up=false;
            }
            if (t==K) {
                if (p.king[side]!=-1) return false;
                p.king[side]=sq;
            }
            p.board[sq]=v;
            p.key^=tab.board[v+D][sq];
        }
        blank=false;
    }
    if (x!=9 || y!=8 || up || !count[K]) return false;
    if (hand!="-") {
        int n=0;
        for (char c:hand) {
            if (c>='0' && c<='9') {
                n=10*n+c-'0';
                if (!n || n>18) return false;
                continue;
            }
            int v=piece(c), t=std::abs(v), side=v<0;
            if (!v || t==K || p.hand[side][t]) return false;
            if (!n) n=1;
            if ((count[t]+=n)>stock[t]) return false;
            p.hand[side][t]=n;
            for (int i=0;i<n;++i) p.key^=tab.hand[side][t][i];
            n=0;
        }
        if (n) return false;
    }
    out=p;
    return true;
}

/// 指し手をUSIの移動または駒打ち表記に変換する。
std::string usi(Move m) {
    std::string result;
    auto square=[&](int sq) {
        result+='9'-sq%9;
        result+='a'+sq/9;
    };
    if (drop(m)) {
        result+=names[from(m)-81];
        result+='*';
    } else square(from(m));
    square(to(m));
    if (promotion(m)) result+='+';
    return result;
}

/// 指定した側の利きを対象マスから逆引きする。
bool attacked(const Position& p,int square,int side) {
    if (unsigned(square)>=81) return false;
    auto& tab=tables();
    const Squares& knights=tab.jump[side^1][N][square];
    for (int i=0;i<knights.count;++i)
        if (p.board[knights.sq[i]]==sign(side)*N) return true;
    for (int d=0;d<8;++d) {
        const Squares& ray=tab.rays[square][d];
        for (int i=0;i<ray.count;++i) {
            int t=sign(side)*p.board[ray.sq[i]];
            if (!t) continue;
            if (t>0 && ray_attack(tab,side,t,d,i==0)) return true;
            break;
        }
    }
    return false;
}

/// 手番側の玉に王手がかかっているかを返す。
bool in_check(const Position& p) {
    return attacked(p,p.king[p.side],p.side^1);
}

/// 生成済みの合法手を反映する。キーの最下位ビットを反転して手番変更を表す。
void play(Position& p,Move m) {
    const auto& tab=tables();
    int s=p.side, a=from(m), b=to(m), v;
    if (drop(m)) {
        int t=a-81;
        v=sign(s)*t;
        p.key^=tab.hand[s][t][--p.hand[s][t]];
    } else {
        v=p.board[a];
        p.key^=tab.board[v+D][a];
        p.board[a]=0;
        if (int victim=p.board[b]) {
            int t=base(std::abs(victim));
            p.key^=tab.board[victim+D][b]^tab.hand[s][t][p.hand[s][t]++];
        }
        if (promotion(m)) v=sign(s)*promote(std::abs(v));
        if (std::abs(v)==K) p.king[s]=b;
    }
    p.board[b]=v;
    p.key^=tab.board[v+D][b]^1ULL;
    p.side^=1;
}

namespace {
/// 相手玉に直接利く駒種の集合と、味方の射線を遮っている駒の方向。
struct CheckMap {
    uint16_t direct[81]{};
    uint8_t blocker[81]{};
    int king;

    /// 相手玉から第一の駒まで直接王手、第二の駒まで開き王手を調べる。
    CheckMap(const Position& p,const Tables& tab) : king(p.king[p.side^1]) {
        int s=p.side;
        auto& knights=tab.jump[s^1][N][king];
        for (int i=0;i<knights.count;++i) direct[knights.sq[i]]=1<<N;
        for (int d=0;d<8;++d) {
            const auto& ray=tab.rays[king][d];
            int first=-1;
            for (int i=0;i<ray.count;++i) {
                int a=ray.sq[i], t=p.board[a]*sign(s);
                if (first<0) {
                    direct[a]=i ? tab.farTypes[s][d] : tab.nearTypes[s][d];
                    if (t<0) break;
                    if (t>0) first=a;
                } else if (t) {
                    if (t>0 && (tab.farTypes[s][d]&(1<<t))) blocker[first]=d+1;
                    break;
                }
            }
        }
    }

    /// 盤上の駒が射線から外れる手と、移動後の駒種が直接利く手を通す。
    bool gives_check(const Position& p,const Tables& tab,Move m) const {
        int a=from(m), b=to(m);
        if (blocker[a] && blocker[a]!=tab.direction[king][b]) return true;
        int t=std::abs(p.board[a]);
        return direct[b] & (1<<(promotion(m) ? promote(t) : t));
    }
};

// 王手のみに絞る場合も、成り・ピン・王手回避・打ち歩詰めの判定は共有する。
template<bool checks>
void generate_impl(const Position& p,Moves& out,bool tactical,const CheckMap* map) {
    out.size=0;
    const auto& tab=tables();
    Safety safe(p,tab);
    int s=p.side, k=p.king[s];
    tactical=tactical && !safe.checks;
    int pawns=0;
    auto add=[&](Move m) {
        if constexpr (checks) {
            // 駒打ちは行き先を走査する段階で絞っている。
            if (!drop(m) && !map->gives_check(p,tab,m)) return;
        }
        assert(out.size<int(sizeof(out.data)/sizeof(Move)));
        out.data[out.size++]=m;
    };
    for (int a=0;a<81;++a) {
        int t=sign(s)*p.board[a];
        if (t<=0) continue;
        if (t==P) pawns|=1<<(a%9);
        const auto& stepsTo=tab.jump[s][t][a];
        if (t==K) {
            if constexpr (checks) {
                if (!map->blocker[a]) continue;
            }
            // 移動元の玉を除かないと、その背後のマスに届く飛び駒を見落とす。
            Position q=p;
            q.board[a]=0;
            for (int i=0;i<stepsTo.count;++i) {
                int b=stepsTo.sq[i], target=sign(s)*p.board[b];
                if (target>0 || target==-K || (tactical && !target)) continue;
                if (!attacked(q,b,s^1)) add(move(a,b));
            }
            continue;
        }
        if (safe.checks>1) continue;
        bool canPromote=t<=R && t!=G;
        auto try_move=[&](int b) {
            int target=sign(s)*p.board[b];
            if (target>0 || target==-K || (safe.checks && !safe.reply[b])) return;
            if (safe.pinned[a] && safe.pinned[a]!=tab.direction[k][b]) return;
            if (canPromote && (zone(s,a) || zone(s,b))) add(move(a,b,true));
            if ((!tactical || target) && !dead(s,t,b)) add(move(a,b));
        };
        for (int i=0;i<stepsTo.count;++i) try_move(stepsTo.sq[i]);
        for (unsigned dirs=tab.slide[s][t];dirs;dirs&=dirs-1) {
            const Squares& ray=tab.rays[a][__builtin_ctz(dirs)];
            for (int i=0;i<ray.count;++i) {
                int b=ray.sq[i];
                try_move(b);
                if (p.board[b]) break;
            }
        }
    }
    if (tactical || safe.checks>1) return;
    for (int t=P;t<=R;++t) {
        if (!p.hand[s][t]) continue;
        for (int b=0;b<81;++b) {
            if constexpr (checks) {
                if (!(map->direct[b]&(1<<t))) continue;
            }
            if (p.board[b] || (safe.checks && !safe.reply[b]) || dead(s,t,b)) continue;
            Move m=move(81+t,b);
            if (t==P) {
                if (pawns & (1<<(b%9))) continue;
                if (p.king[s^1]>=0 && b-9*sign(s)==p.king[s^1]) {
                    // 歩による直接王手への応手には駒打ちがなく、再帰は一段で止まる。
                    Position q=p;
                    play(q,m);
                    Moves replies;
                    generate(q,replies);
                    if (!replies.size) continue;
                }
            }
            add(m);
        }
    }
}
} // namespace

/// 全合法手を生成する。静止探索用は王手中を除いて駒取りと成りに絞る。
void generate(const Position& p,Moves& out,bool tactical) {
    generate_impl<false>(p,out,tactical,nullptr);
}

/// 合法な王手だけを生成し、候補ごとの局面更新と利き調査を省く。
void generate_checks(const Position& p,Moves& out) {
    int k=p.king[p.side^1];
    out.size=0;
    if (k<0) return;
    if (attacked(p,k,p.side)) {
        // 既に相手玉に利く特殊な入力局面では、利きを残す手も判定する。
        generate(p,out);
        int n=0;
        for (Move m:out) {
            Position q=p;
            play(q,m);
            if (in_check(q)) out.data[n++]=m;
        }
        out.size=n;
        return;
    }
    CheckMap map(p,tables());
    generate_impl<true>(p,out,false,&map);
}

/// 敵陣内の自駒と持ち駒を数えて入玉宣言の条件を判定する。
bool declare_win(const Position& p) {
    int s=p.side, k=p.king[s];
    if (k<0 || !zone(s,k)) return false;
    int pieces=0, points=0;
    auto weight=[](int t) { return t==B || t==R ? 5 : 1; };
    int start=s ? 54 : 0;
    for (int a=start;a<start+27;++a) {
        int t=p.board[a]*sign(s);
        if (t<=0 || t==K) continue;
        ++pieces;
        points+=weight(base(t));
    }
    if (pieces<10) return false;
    for (int t=P;t<=R;++t) points+=p.hand[s][t]*weight(t);
    return points>=28-s && !in_check(p);
}
} // namespace shogi
