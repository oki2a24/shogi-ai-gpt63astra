#include "search.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace dawn {
Repeat repetition(const Path &h,int start) {
    int end=int(h.size())-1,count=1;
    for (int i=end-2;i>=start;i-=2) if (h[i].key==h[end].key && ++count==4) {
        bool ours=true,theirs=true;
        for (int j=i+1;j<=end;j+=2) {
            ours&=h[j].checked;
            theirs&=h[j+1].checked;
        }
        if (ours) return Repeat::Loss;
        if (theirs) return Repeat::Win;
        return Repeat::Draw;
    }
    return Repeat::None;
}

namespace {
enum {Upper=1,Lower=2,Exact=3,Inf=31000};
constexpr int Win=Mate-MaxPly-1, Width=16*81;

/// 置換表の1項目。得点はその局面からの詰み手数で格納する。
struct Entry {
    Key key;
    Move move;
    int16_t score,eval;
    uint8_t depth,tag;
};
/// 同じ索引に対応する置換表4件を1組にする。
struct alignas(64) Bucket {Entry slot[4];};
static_assert(sizeof(Bucket)==64);

int relative(int v,int distance) {
    return v>=Win?v+distance:v<=-Win?v-distance:v;
}

int context(const Board &p,Move m) {return 81*p.after(m)+to(m);}
int gain(const Board &p,Move m) {
    return exchange(kind(p.sq[to(m)]))+(promote(m)?bonus(kind(p.sq[from(m)])):0);
}

// 着地点での取り合いを、低価値の駒を先に使う近似で末端から畳み込む。
bool sound(const Board &b,Move m,int margin) {
    int scores[42],t=to(m),piece=b.after(m);
    scores[0]=gain(b,m)-margin;
    if (scores[0]<0) return false;
    if (scores[0]>=exchange(piece)+500) return true;
    Mask occ=b.occupied()&~bit(t);
    if (!drop(m)) occ&=~bit(from(m));
    int c=b.turn^1,i=0;
    while (piece!=King) {
        Mask options=attackers(b,t,c,occ);
        if (!options) break;
        int src=-1,price=100000,k=0;
        while (options) {
            int s=pop(options),x=kind(b.sq[s]);
            if (exchange(x)<price) {price=exchange(x); src=s; k=x;}
        }
        occ^=bit(src);
        if (k==King&&attackers(b,t,1-c,occ)) break;
        bool pro=k<=Rook&&(geo.zone[c]&(bit(src)|bit(t)));
        scores[i+1]=exchange(piece)+(pro?bonus(k):0)-scores[i];
        ++i;
        if (scores[i]<0&&scores[i-1]<0) break;
        piece=k+8*pro;
        c^=1;
    }
    while (i>0) {
        scores[i-1]=std::min(scores[i-1],-scores[i]);
        --i;
    }
    return scores[0]>=0;
}

void adjust(int16_t &stat,int amount) {
    stat+=amount-std::abs(amount)*stat/16000;
}

/// 各深さの一時領域。通信スレッドのスタックに大きい配列を置かない。
struct Frame {
    List list;
    int order[1024];
    Move pv[MaxPly]{},killers[2]{};
    int length=0,context=-1,eval=0;
    bool sensitive=false;

    /// 残った候補中で最優先の手だけを先頭へ送る。
    Move pick(int i) {
        int high=order[i];
        for (int j=i+1;j<list.size;j++) high=std::max(high,order[j]);
        int top=i;
        while (order[top]!=high) ++top;
        std::swap(order[top],order[i]);
        std::swap(list.moves[top],list.moves[i]);
        return list.moves[i];
    }
};

/// 着手単独と1手前・2手前の文脈に対する成功履歴。
struct Memory {
    int16_t history[2][89][81]{};
    int16_t reply[Width][Width]{};
    int16_t captures[Width][16]{};
};

constexpr int indexOf(Key key) {return (key>>42)&0x3fff;}
}

/// 探索スレッドだけが更新できる局面履歴と探索表の所有者。
struct Search::State {
    /// 置換表に残らなかった静的評価を保存する。
    struct Static {Key key=0; int score=0; bool valid=false;};
    Static cached[65536]{};
    /// 完全な局面キーが一致したときだけ静的評価を再利用する。
    int staticValue(const Board &b) {
        Static &v=cached[(b.key>>27)&65535];
        if (!v.valid||v.key!=b.key) v={b.key,value(b),true};
        return v.score;
    }
    std::vector<Bucket> tt;
    std::unique_ptr<Memory> stats=std::make_unique<Memory>();
    Frame stack[MaxPly+2];
    int reduction[MaxPly][256]{};
    int visits[16384]{};
    int generation=0;
    Path path;
    Limits limit;
    uint64_t nodes=0;
    bool stopped=false;
    Move rootBest=0;

    /// 置換表と深さ・着手順位別の短縮量を準備する。
    explicit State(int mb):tt(std::bit_floor(size_t(std::clamp(mb,1,1024))*16384)) {
        for (int d=1;d<MaxPly;d++) for (int n=1;n<256;n++)
            reduction[d][n]=int(0.65+std::log(d)*std::log(n)/2.05);
    }

    /// 着手後の位置と王手状態を探索経路へ加える。
    void push(const Board &b) {
        ++visits[indexOf(b.key)];
        path.push_back({b.key,bool(b.check)});
    }
    /// 最後の着手を履歴索引と経路の両方から外す。
    void back() {
        --visits[indexOf(path.back().key)];
        path.pop_back();
    }

    /// 該当項目がなければ未使用か、古く浅い項目を返す。
    Entry &lookup(Key key) {
        auto &set=tt[(key>>1)&(tt.size()-1)];
        Entry *victim=set.slot;
        int cost=1000;
        for (auto &e:set.slot) {
            if (!e.tag||e.key==key) return e;
            int age=(generation-(e.tag&252))&252;
            int merit=int(e.depth)-age+((e.tag&3)==Exact?3:0);
            if (merit<cost) {cost=merit; victim=&e;}
        }
        return *victim;
    }

    /// 着手自体の履歴と直前2手に対する応手の成績を合成する。
    int history(const Board &b,Move m,int ply) const {
        int idx=context(b,m),score=stats->history[b.turn][from(m)][to(m)];
        if (ply>=1 && stack[ply-1].context>=0) score+=stats->reply[stack[ply-1].context][idx];
        if (ply>=2 && stack[ply-2].context>=0) score+=stats->reply[stack[ply-2].context][idx]/2;
        return score;
    }

    /// 打ち切りを起こした手と、それまでの候補の成績を飽和付きで調整する。
    void reward(const Board &b,Move m,int ply,int amount) {
        int idx=context(b,m),v=kind(b.sq[to(m)]);
        if (v||promote(m)) {adjust(stats->captures[idx][v],amount); return;}
        adjust(stats->history[b.turn][from(m)][to(m)],amount);
        for (int i=1;i<=2;i++) if (ply>=i && stack[ply-i].context>=0)
            adjust(stats->reply[stack[ply-i].context][idx],amount/i);
    }

    /// 根の制限を反映した合法手に優先度を付ける。静止探索の王手中も全回避を残す。
    void order(const Board &b,int ply,Move hint,bool quiet) {
        Frame &f=stack[ply];
        generate(b,f.list,quiet);
        if (!ply&&limit.restricted) {
            int accepted=0;
            for (Move m:f.list) if (std::find(limit.candidates.begin(),limit.candidates.end(),m)!=limit.candidates.end())
                f.list.moves[accepted++]=m;
            f.list.size=accepted;
        }
        for (int i=0;i<f.list.size;i++) {
            Move m=f.list.moves[i];
            int v=kind(b.sq[to(m)]);
            if (m==hint) f.order[i]=1000000;
            else if (v||promote(m)) {
                int price=material[b.after(m)];
                bool good=quiet||gain(b,m)>=exchange(b.after(m))||sound(b,m,-65);
                f.order[i]=(good?130000:-55000)+gain(b,m)*12-std::min(price,1600)
                    +stats->captures[context(b,m)][v];
            } else if (f.killers[0]==m) f.order[i]=90000;
            else if (f.killers[1]==m) f.order[i]=80000;
            else f.order[i]=history(b,m,ply);
        }
    }

    /// 手番視点で探索し、深さを使い切ったら静止探索に移る。中断時の値は呼び出し側で破棄する。
    int visit(const Board &b,int ply,int depth,int alpha,int beta,int since,int extended) {
        Frame &f=stack[ply];
        f.length=0;
        f.sensitive=false;
        if (nodes>=limit.nodes||(!(nodes&63)&&limit.abort&&limit.abort())) {
            stopped=true; return 0;
        }
        ++nodes;
        if (visits[indexOf(b.key)]>=4) {
            auto result=repetition(path,since);
            if (result!=Repeat::None) {
                f.sensitive=true;
                return result==Repeat::Draw?0:result==Repeat::Win?Mate-ply:ply-Mate;
            }
        }
        if (ply && declaration(b)) return Mate-ply;
        if (ply>=MaxPly-1) return value(b);
        bool main=beta-alpha>1,check=b.check!=0,qs=depth<=0,root=ply==0;
        if (!root) {
            alpha=std::max(alpha,ply-Mate);
            beta=std::min(beta,Mate-ply-1);
            if (alpha>=beta) return alpha;
        }
        int initial=alpha;
        auto &e=lookup(b.key);
        bool hit=e.key==b.key&&e.tag;
        Move hint=root&&rootBest?rootBest:hit?e.move:0;
        int ttScore=hit?relative(e.score,-ply):0;
        if (hit&&!main&&!root&&e.depth>=std::max(depth,0)&&
            ((ttScore>=beta&&(e.tag&Lower))||(ttScore<=alpha&&(e.tag&Upper))||(e.tag&3)==Exact))
            return ttScore;
        int eval=check?0:hit?e.eval:staticValue(b);
        f.eval=eval;
        bool improving=ply>=2&&eval>stack[ply-2].eval;
        int best=ply-Mate;
        bool danger=false;
        if (qs&&!check) {
            best=eval;
            if (best>=beta) return best;
            alpha=std::max(alpha,best);
        }
        if (!main&&!check&&!qs&&!root&&std::abs(beta)<Win) {
            int estimate=eval;
            if (hit && ((e.tag&(ttScore>eval?Lower:Upper)))) estimate=ttScore;
            if (depth<=7&&estimate-115*depth+(improving?70:0)>=beta)
                return (estimate+beta)/2;
            if (depth>=3 && estimate>=beta && eval>=beta-55 &&
                stack[ply-1].context>=0 && amount(b.team[b.turn])>2) {
                Board pass=b;
                pass.turn^=1; pass.key^=1;
                f.context=-1;
                int cut=3+depth/3+std::clamp((estimate-beta)/200,0,3);
                push(pass);
                int v=-visit(pass,ply+1,depth-cut,-beta,1-beta,int(path.size())-1,extended);
                back();
                if (stopped) return 0;
                if (v>=beta) return v>=Win?beta:v;
                danger=v<=-Win;
            }
        }
        if (!hint&&!check&&depth>=6&&!root) --depth;
        order(b,ply,hint,qs);
        if (!f.list.size) return best;
        int tried=0;
        Move chosen=0;
        for (int i=0;i<f.list.size;++i) {
            Move m=f.pick(i);
            bool noisy=b.sq[to(m)]||promote(m);
            // 通常探索では歩・飛角の不成を絞る。根と王手回避は全て残す。
            if (!root&&!check&&!drop(m)&&!promote(m)) {
                int k=kind(b.sq[from(m)]);
                if ((k==Pawn||k==Rook||k==Bishop)&&
                    ((bit(from(m))|bit(to(m)))&geo.zone[b.turn])) continue;
            }
            if (qs&&!check) {
                if (eval+gain(b,m)+180<alpha) continue;
                if (!sound(b,m,-65)) continue;
            }
            int hist=noisy?0:history(b,m,ply);
            bool prune=tried&&!root&&!check&&!danger&&best>-Win&&!qs;
            if (prune&&!noisy&&!main&&depth<=5&&tried>=3+depth*depth*(improving?2:1)
                &&!mayCheck(b,m)) continue;
            Board child=play(b,m);
            bool gives=child.check;
            prune=prune&&!gives;
            if (prune) {
                if (!noisy) {
                    int late=3+depth*depth*(improving?2:1);
                    if (!main&&depth<=5&&tried>=late) continue;
                    if (!main&&depth<=4&&eval+120+150*depth+hist/40<=alpha) continue;
                    if (depth<=3&&hist<-6000) continue;
                    if (depth<=4&&i>=3&&!sound(b,m,-95*depth)) continue;
                } else if (depth<=5&&f.order[i]<-20000&&!sound(b,m,-90*depth)) continue;
            }
            int ext=0;
            if (!qs&&extended<10) {
                if (check&&f.list.size==1) ext=1;
                else if (gives&&(noisy?f.order[i]>0:sound(b,m,-60))) ext=1;
                else if (main&&noisy&&ply&&stack[ply-1].context>=0&&
                         stack[ply-1].context%81==to(m)&&depth<=3&&extended<4) ext=1;
            }
            int next=qs?0:depth-1+ext;
            int reduce=0;
            if (tried>=2&&depth>=3&&!gives&&!check&&!danger&&(!noisy||f.order[i]<0)) {
                reduce=reduction[std::min(depth,MaxPly-1)][std::min(tried+1,255)];
                reduce+=!main+!improving-(f.order[i]>=80000)-noisy;
                reduce-=std::clamp(hist/3600,-2,3);
                if (root) --reduce;
                reduce=std::clamp(reduce,0,next-1);
            }
            f.context=context(b,m);
            push(child);
            auto descend=[&](int d,int lo,int hi) {
                int v=-visit(child,ply+1,d,-hi,-lo,since,extended+ext);
                f.sensitive|=stack[ply+1].sensitive;
                return v;
            };
            int v;
            if (!tried||qs) v=descend(next,alpha,beta);
            else {
                v=descend(next-reduce,alpha,alpha+1);
                if (!stopped&&reduce&&v>alpha) v=descend(next,alpha,alpha+1);
                if (!stopped&&main&&v>alpha&&v<beta) v=descend(next,alpha,beta);
            }
            back();
            if (stopped) return 0;
            ++tried;
            if (v>best) {
                chosen=m; best=v;
                if (v>alpha) {
                    alpha=v;
                    f.pv[0]=m;
                    f.length=1+stack[ply+1].length;
                    std::copy_n(stack[ply+1].pv,f.length-1,f.pv+1);
                    if (alpha>=beta) {
                        if (!qs) {
                            int amount=std::min(2000,42*depth*depth+80);
                            if (!noisy&&m!=f.killers[0]) {
                                f.killers[1]=f.killers[0];
                                f.killers[0]=m;
                            }
                            reward(b,m,ply,amount);
                            for (int j=0;j<i&&j<24;j++) {
                                Move prev=f.list.moves[j];
                                if (!noisy||b.sq[to(prev)]||promote(prev))
                                    reward(b,prev,ply,-amount/2);
                            }
                        }
                        break;
                    }
                }
            }
        }
        if (!f.sensitive&&!(root&&limit.restricted)) {
            auto &slot=lookup(b.key);
            int bound=best>=beta?Lower:best<=initial?Upper:Exact;
            if (slot.key!=b.key||slot.depth<=depth+2||bound==Exact) {
                slot={b.key,chosen,int16_t(relative(best,ply)),int16_t(eval),
                      uint8_t(std::max(depth,0)),uint8_t(generation|bound)};
            }
        }
        return best;
    }
};

Search::Search(int mb):state(std::make_unique<State>(mb)) {}
Search::~Search()=default;
void Search::reset() {
    std::fill_n(state->cached,65536,State::Static{});
    std::fill(state->tt.begin(),state->tt.end(),Bucket{});
    state->stats=std::make_unique<Memory>();
    for (auto &f:state->stack) f.killers[0]=f.killers[1]=0;
}

Result Search::run(const Board &b,const Path &past,const Limits &limit,Report report) {
    auto &s=*state;
    s.limit=limit;
    s.generation=(s.generation+4)&252;
    s.nodes=0; s.stopped=false; s.rootBest=0;
    s.path=past;
    std::fill_n(s.visits,16384,0);
    for (auto h:past) ++s.visits[indexOf(h.key)];
    if (past.empty()||past.back().key!=b.key) s.push(b);
    Result result;
    s.order(b,0,0,false);
    auto &root=s.stack[0];
    if (!root.list.size) {result.score=-Mate; return result;}
    result.pv={root.list.moves[0]};
    for (int d=1;d<=std::min(limit.depth,MaxPly-2);d++) {
        int radius=d>=5?54:Inf,center=result.score;
        for (;;) {
            int lo=std::max(-int(Inf),center-radius),hi=std::min(int(Inf),center+radius);
            int score=s.visit(b,0,d,lo,hi,0,0);
            if (s.stopped) break;
            if (score<=lo||score>=hi) {radius=std::min(int(Inf),radius*3); continue;}
            if (root.length) {
                result.pv.assign(root.pv,root.pv+root.length);
                s.rootBest=result.pv[0];
            }
            result.depth=d;
            result.score=score;
            result.nodes=s.nodes;
            if (report) report(result);
            break;
        }
        if (s.stopped||std::abs(result.score)>=Win||s.nodes>=limit.nodes||
            (limit.finish&&limit.finish())) break;
    }
    result.nodes=s.nodes;
    return result;
}
}
