#include "core.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace minamo {
namespace {
constexpr int MaxPly=128, Infinity=Mate+1;
constexpr int Lower=1, Upper=2, Exact=Lower|Upper;

/// 局面キー全体を照合する。詰みの距離は現在の局面を起点にして保存する。
struct Entry {
    uint64_t key=0;
    Move move=0;
    int16_t score=0, eval=0;
    uint8_t depth=0, flags=0;
};

using Bucket=std::array<Entry,4>;
std::vector<Bucket> table;
uint8_t generation;

int distanceScore(int score,int ply) {
    if (score>=MateBound) return score+ply;
    if (score<=-MateBound) return score-ply;
    return score;
}

Bucket& bucket(uint64_t key) {
    return table[(Bits(key)*table.size())>>64];
}

void save(uint64_t key,int ply,int depth,int score,int eval,int bound,Move best) {
    Entry* target=nullptr;
    int lowest=1000;
    for (auto& e:bucket(key)) {
        if (!e.flags || e.key==key) {
            if (e.flags) {
                if (bound!=Exact && e.depth>depth+3) return;
                if (!best) best=e.move;
            }
            target=&e;
            break;
        }
        int value=e.depth+((e.flags&3)==Exact)*3-((generation-(e.flags&252))&252);
        if (value<lowest) {
            target=&e;
            lowest=value;
        }
    }
    *target={key,best,int16_t(distanceScore(score,ply)),int16_t(eval),
             uint8_t(depth),uint8_t(generation|bound)};
}

int moving(const State& s,Move m) {
    return isDrop(m) ? dropped(m) : kind(s.sq[src(m)]);
}

int capturedValue(int t) {
    return price[t]+price[original(t)];
}

int gain(const State& s,Move m) {
    int v=capturedValue(kind(s.sq[dst(m)]));
    if (promotes(m)) {
        int t=moving(s,m);
        v+=price[t+8]-price[t];
    }
    return v;
}

// 取り合いを安い駒から調べる。成駒を取った側に戻るのは生駒。
// 途中のピンは無視するので、詰みの証明や合法性の判断には使わない。
bool exchange(const State& s,Move m,int minimum) {
    int values[41];
    int i=0,to=dst(m);
    values[0]=gain(s,m);
    if (values[0]<minimum) return false;
    int target=moving(s,m)+(promotes(m) ? 8 : 0);
    if (values[0]-capturedValue(target)>=minimum) return true;
    Bits occ=s.occupied()&~bit(src(m));
    for (int side=s.turn^1;;side^=1) {
        Bits pieces=attackers(s,to,side,occ);
        if (!pieces) break;
        int from=None, least=Infinity*2;
        while (pieces) {
            int a=pop(pieces), cost=capturedValue(kind(s.sq[a]));
            if (cost<least) {
                from=a;
                least=cost;
            }
        }
        int t=kind(s.sq[from]);
        bool up=t<Gold && (orient(from,side)<27 || orient(to,side)<27);
        values[i+1]=capturedValue(target)+(up ? price[t+8]-price[t] : 0)-values[i];
        ++i;
        occ^=bit(from);
        target=t+(up ? 8 : 0);
    }
    while (i>0) {
        values[i-1]=std::min(values[i-1],-values[i]);
        --i;
    }
    return values[0]>=minimum;
}

// 玉の筋にない歩は、前が空いていれば動かしても自玉への利きが通らない。
constexpr auto lines=[] {
    std::array<Bits,82> result{};
    for (int k=0;k<81;++k) for (int i=0;i<81;++i) {
        int dx=i%9-k%9,dy=i/9-k/9;
        if (!dx || !dy || dx==dy || dx==-dy) result[k]|=bit(i);
    }
    return result;
}();

bool mayBeImmobile(const State& s) {
    int us=s.turn;
    Bits pawns=s.side[us]&s.type[Pawn]&~lines[s.king[us]];
    Bits targets=us ? (pawns<<9)&Board : pawns>>9;
    if (targets&~(s.side[us]|s.type[King])) return false;
    // 歩以外の持駒なら、40枚すべて盤上にあっても打つ空間が残る。
    for (int t=Lance;t<=Gold;++t) if (s.stock[us][t]) return false;
    return true;
}

/// 深さ別に再利用する領域。合法手や読み筋を再帰呼び出しのスタックに積まない。
struct Frame {
    State s;
    List moves;
    int rank[768];
    Move pv[MaxPly], last=0, killer[2]{};
    int length=0, eval=0;
    bool check=false, pathDependent=false;
};

constexpr int IndexBits=10, IndexMask=(1<<IndexBits)-1;
static_assert(std::size(List{}.items)<=IndexMask+1);

// 下位10ビットを添字の逆順にし、同点なら手前の候補が残るようにする。
// 最大値だけの走査にするとコンパイラが複数の順位をまとめて比較できる。
Move pick(Frame& f,int i) {
    int highest=f.rank[i];
    for (int k=i+1;k<f.moves.count;++k) highest=std::max(highest,f.rank[k]);
    int j=IndexMask-(highest&IndexMask);
    f.rank[j]=f.rank[i]+i-j;
    f.rank[i]=highest>>IndexBits;
    std::swap(f.moves.items[i],f.moves.items[j]);
    return f.moves.items[i];
}

void update(int16_t& value,int bonus) {
    value+=bonus-value*std::abs(bonus)/8192;
}

// 深さと手順に応じた短縮量。対局ごとの初期化から切り離す。
const auto reduction=[] {
    std::array<std::array<uint8_t,768>,MaxPly> r{};
    for (int d=1;d<MaxPly;++d)
        for (int n=1;n<768;++n)
            r[d][n]=int(0.35+std::log(d)*std::log(n)/2.1);
    return r;
}();

/// １回の探索に閉じた局面履歴と打ち切り条件。
class Search {
    const Limits& limits;
    const std::atomic<bool>& stop;
    std::vector<Visit> path;
    int root;
    Frame stack[MaxPly+1];
    int16_t history[2][88][81]{};
    Move counter[32][81]{};
    int rootDepth=0;
    uint64_t nodes=0;
    bool aborted=false;

    bool enter() {
        if (stop.load(std::memory_order_relaxed) || (limits.nodes && nodes>=limits.nodes)
            || ((nodes&63)==0 && Clock::now()>=limits.hard)) {
            aborted=true;
            return false;
        }
        ++nodes;
        return true;
    }

    // 初回と現在を含む４回を数える。パスによる仮想局面を実戦の履歴に混ぜない。
    int repetition(int ply,int start) {
        auto& f=stack[ply];
        int end=root+ply;
        path[end]={f.s.key,f.check};
        int seen=1;
        for (int i=end-2;i>=start;i-=2) {
            if (path[i].key!=f.s.key || ++seen<4) continue;
            bool ours=true, theirs=true;
            for (int j=i+2;j<=end;j+=2) {
                ours&=path[j-1].check;
                theirs&=path[j].check;
            }
            f.pathDependent=true;
            if (ours) return -Mate+ply;
            if (theirs) return Mate-ply;
            return 0;
        }
        return Infinity;
    }

    Move& reply(const Frame& f) {
        int d=dst(f.last);
        return counter[f.s.sq[d]][d];
    }

    void reward(Frame& f,int i,int depth) {
        Move m=f.moves.items[i];
        if (m!=f.killer[0]) {
            f.killer[1]=f.killer[0];
            f.killer[0]=m;
        }
        if (f.last) reply(f)=m;
        int bonus=std::min(1800,32*depth*depth+24);
        for (int j=0;j<=i;++j) {
            Move a=f.moves.items[j];
            if (promotes(a) || f.s.sq[dst(a)]) continue;
            update(history[f.s.turn][src(a)][dst(a)],j==i ? bonus : -bonus);
        }
    }

    void order(Frame& f,Move hash) {
        const State& s=f.s;
        Move answer=f.last ? reply(f) : 0;
        for (int i=0;i<f.moves.count;++i) {
            Move m=f.moves.items[i];
            int v;
            if (m==hash) v=100000;
            else if (promotes(m) || s.sq[dst(m)]) {
                v=gain(s,m)*8-price[moving(s,m)];
                if (moving(s,m)==King) v+=19000;
                v+=exchange(s,m,0) ? 30000 : -18000;
            } else if (m==f.killer[0]) v=15000;
            else if (m==f.killer[1]) v=13000;
            else if (m==answer) v=11000;
            else v=history[s.turn][src(m)][dst(m)];
            f.rank[i]=v*(IndexMask+1)+IndexMask-i;
        }
    }

    // 静止探索の入口で、持駒を使う王手や駒を取らない王手による詰みも拾う。
    bool mateOne(Frame& f,Frame& child) {
        legal(f.s,f.moves,Gen::Checks);
        for (Move m:f.moves) {
            if (!enter()) return false;
            child.s=f.s;
            apply(child.s,m);
            legal(child.s,child.moves,Gen::Tactical);
            if (!child.moves.count) {
                f.pv[0]=m;
                f.length=1;
                return true;
            }
        }
        return false;
    }

    int pvs(int ply,int depth,int alpha,int beta,int start) {
        auto& f=stack[ply];
        f.length=0;
        f.pathDependent=false;
        if (!enter()) return 0;
        const State& s=f.s;
        int repeated=repetition(ply,start);
        if (repeated!=Infinity) return repeated;
        if (ply>=MaxPly-1) return evaluate(s);
        if (ply && canDeclare(s)) return Mate-ply;
        alpha=std::max(alpha,-Mate+ply);
        beta=std::min(beta,Mate-ply-1);
        if (alpha>=beta) return alpha;
        int originalAlpha=alpha;
        bool pv=beta-alpha>1, quiet=depth<=0;
        Move hash=0;
        int estimate=Infinity;
        for (const auto& e:bucket(s.key)) {
            if (e.key!=s.key || !e.flags) continue;
            hash=e.move;
            estimate=e.eval;
            int score=distanceScore(e.score,-ply);
            if (!pv && ply && e.depth>=depth &&
                ((e.flags&Exact)==Exact || (e.flags&(score>=beta ? Lower : Upper))))
                return score;
            break;
        }
        auto& child=stack[ply+1];
        if (ply && !f.check && mayBeImmobile(s)) {
            legal(s,f.moves);
            if (!f.moves.count) return -Mate+ply;
        }
        f.eval=f.check ? 0 : estimate!=Infinity ? estimate : evaluate(s);
        bool improving=ply>=2 && f.eval>stack[ply-2].eval;
        int best=-Infinity;
        bool threat=false;
        if (quiet && !f.check) {
            best=f.eval;
            if (best>=beta || depth<=-14) return best;
            // 狭い窓でも、パス直後と王手回避の限られた局面では詰めろを確かめる。
            bool forced=stack[ply-1].check && stack[ply-1].moves.count<=2;
            if (depth>=-2 && (pv || !f.last || forced) && mateOne(f,child)) return Mate-ply-1;
            if (aborted) return 0;
            alpha=std::max(alpha,best);
        } else if (!quiet && !pv && !f.check && ply && std::abs(beta)<MateBound) {
            // 浅い局面で十分な優勢がある場合、または手を渡しても優勢なら打ち切る。
            if (depth<=6 && f.eval-95*depth+35*improving>=beta) return f.eval;
            if (depth>=3 && f.last && f.eval>=beta && (s.side[s.turn]&~s.type[King])) {
                child.s=s;
                child.s.turn^=1;
                child.s.key^=1;
                child.check=false;
                child.last=0;
                int r=3+depth/3+std::min(3,(f.eval-beta)/180);
                int score=-pvs(ply+1,depth-r,-beta,1-beta,root+ply+1);
                if (aborted) return 0;
                if (score>=beta) return score>=MateBound ? beta : score;
                threat=score<=-MateBound;
            }
        }

        if (ply) legal(s,f.moves,quiet ? Gen::Tactical : Gen::All);
        if (!f.moves.count) return quiet && !f.check ? best : -Mate+ply;
        if (ply && depth>=5 && !hash && !f.check) --depth;
        order(f,hash);
        Move bestMove=0;
        int played=0;
        Bits dropCheck[8];
        unsigned prepared=0;
        for (int i=0;i<f.moves.count;++i) {
            Move m=pick(f,i);
            bool capture=s.sq[dst(m)] || promotes(m);
            bool bad=f.rank[i]<-8192;
            if (quiet && !f.check && bad) continue;
            if (quiet && !f.check && best+gain(s,m)+180<alpha) continue;
            // 駒打ちで開き王手はない。静かな手を省略する局面では盤面の作成を省く。
            bool canPrune=!quiet && ply && played && !f.check && !threat && best>-MateBound;
            bool late=canPrune && !pv && ((depth<=5 && played>=(3+depth*depth)*(1+improving))
                                      || (depth<=4 && f.eval+115*depth+60<alpha));
            if (late && isDrop(m)) {
                int t=dropped(m),enemy=s.king[s.turn^1];
                if (!(prepared&(1<<t))) {
                    prepared|=1<<t;
                    dropCheck[t]=enemy==None ? 0 : attacks(piece(s.turn^1,t),enemy,s.occupied());
                }
                if (!(dropCheck[t]&bit(dst(m)))) continue;
            }
            child.s=s;
            apply(child.s,m);
            child.check=checked(child.s);
            child.last=m;
            if (canPrune && !child.check) {
                if (!capture) {
                    if (late) continue;
                    if (depth<=4 && f.rank[i]<1000 && !exchange(s,m,-75*depth)) continue;
                } else if (depth<=3 && bad && !exchange(s,m,-100*depth)) continue;
            }
            int extension=depth>=2 && child.check && !bad && ply<2*rootDepth;
            int next=depth-1+extension;
            int score;
            if (!played || quiet) {
                score=-pvs(ply+1,next,-beta,-alpha,start);
            } else {
                int r=0;
                if (depth>=3 && played>=2 && !child.check && !threat && (!capture || bad)) {
                    r=reduction[depth][played]+!pv+!improving-f.check;
                    if (!bad) r-=std::clamp(f.rank[i]/2500,-2,2);
                    r=std::clamp(r,0,next-1);
                }
                score=-pvs(ply+1,next-r,-alpha-1,-alpha,start);
                if (score>alpha && r && !aborted)
                    score=-pvs(ply+1,next,-alpha-1,-alpha,start);
                if (score>alpha && score<beta && pv && !aborted)
                    score=-pvs(ply+1,next,-beta,-alpha,start);
            }
            if (aborted) return 0;
            f.pathDependent|=child.pathDependent;
            ++played;
            if (score<=best) continue;
            best=score;
            bestMove=m;
            if (score<=alpha) continue;
            alpha=score;
            f.pv[0]=m;
            std::copy_n(child.pv,child.length,f.pv+1);
            f.length=child.length+1;
            if (alpha>=beta) {
                if (!quiet && !capture) reward(f,i,depth);
                break;
            }
        }
        if (!f.pathDependent && (ply || limits.allowed.empty()) && depth>=0) {
            int bound=best>=beta ? Lower : best<=originalAlpha ? Upper : Exact;
            save(s.key,ply,depth,best,f.eval,bound,bestMove);
        }
        return best;
    }

public:
    /// 対局の履歴の末尾を探索の根に合わせる。
    Search(const Limits& l,const std::atomic<bool>& flag,std::span<const Visit> past)
        : limits(l),stop(flag),path(past.begin(),past.end()),root(past.empty()?0:past.size()-1) {
        path.resize(root+MaxPly);
    }

    /// 最後に完了した深さの結果を保ち、反復が終わるごとに読み筋を報告する。
    Analysis run(const State& s,const Report& report) {
        auto& f=stack[0];
        f.s=s;
        f.check=checked(s);
        legal(s,f.moves);
        Analysis result;
        if (!f.moves.count) {
            result.score=-Mate;
            return result;
        }
        if (!limits.allowed.empty()) {
            int count=0;
            for (Move m:f.moves)
                if (std::find(limits.allowed.begin(),limits.allowed.end(),m)!=limits.allowed.end())
                    f.moves.items[count++]=m;
            f.moves.count=count;
            if (!count) return result;
        }
        result.best=f.moves.items[0];
        result.pv={result.best};
        if (table.empty()) hashSize(16);
        generation+=4;
        for (int depth=1;depth<=std::min(limits.depth,MaxPly-2);++depth) {
            if (Clock::now()>=limits.hard || stop.load(std::memory_order_relaxed)) break;
            rootDepth=depth;
            int window=depth>=5 ? 45 : Infinity;
            int alpha=std::max(-Infinity,result.score-window);
            int beta=std::min(Infinity,result.score+window);
            int score;
            for (;;) {
                score=pvs(0,depth,alpha,beta,0);
                if (aborted || (score>alpha && score<beta)) break;
                window*=2;
                if (score<=alpha) alpha=std::max(-Infinity,score-window);
                else beta=std::min(Infinity,score+window);
            }
            if (aborted) break;
            result.depth=depth;
            result.score=score;
            result.nodes=nodes;
            if (f.length) {
                result.best=f.pv[0];
                result.pv.assign(f.pv,f.pv+f.length);
            }
            if (report) report(result);
            if (std::abs(score)>=MateBound || Clock::now()>=limits.soft) break;
        }
        result.nodes=nodes;
        return result;
    }
};
}

/// 指定容量の置換表に入れ替える。０以下の指定でも１MiBを確保する。
void hashSize(int mib) {
    std::vector<Bucket>(size_t(std::max(mib,1))*1024*1024/sizeof(Bucket)).swap(table);
    generation=0;
}

/// 前の対局で蓄えた探索結果を破棄する。
void newGame() {
    std::fill(table.begin(),table.end(),Bucket{});
    generation=0;
}

/// 指定の時間・節点数・候補手の範囲で反復深化探索を行う。
Analysis search(const State& s,std::span<const Visit> history,const Limits& limits,
                const std::atomic<bool>& stop,Report report) {
    return std::make_unique<Search>(limits,stop,history)->run(s,report);
}
}
