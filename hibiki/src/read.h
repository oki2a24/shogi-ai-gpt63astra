#pragma once
#include "score.h"
#include <cmath>
#include <functional>
#include <memory>
#include <cstring>
namespace hibiki {
constexpr int victory=31000,wide=32000,ongoing=2,limitPly=114;
/// 直前に王手されたかを手番を含む局面鍵と一緒に保持する。
struct Mark{Key hash;bool inCheck;};
using Trail=std::vector<Mark>;
inline int outcome(const Trail& h,int lower){
    int end=int(h.size())-1,prior=0;
    for(int i=end-4;i>=lower;i-=2){
        if(h[i].hash!=h[end].hash||++prior<3)continue;
        bool checking=true,checked=true;
        for(int j=i+1;j<=end;j+=2){
            checking&=h[j].inCheck;
            checked&=h[j+1].inCheck;
        }
        return checking?-1:checked?1:0;
    }
    return ongoing;
}
/// 記録の下位2ビットは上界1、下界2、確定値3。空きは0。
struct Cell{
    Key signature;
    int16_t points,estimate;
    Action best;
    uint8_t horizon,flags;
};
static_assert(sizeof(Cell)==16);
using Line=std::array<Action,limitPly+2>;
/// 完了した反復の読み筋だけを呼び出し側へ渡す。
struct Decision{int depth=0,points=0;Line line{};};
/// 再帰ごとに使用する着手と並べ替えの作業領域。
struct Layer{
    List legal;
    int priority[640];
    Action quiets[640],killer[2];
    int previous,staticScore;
    Line line;
};
/// 探索スレッドが所有する置換表、手順履歴と中断条件。
struct Workspace{
    std::vector<Cell> cache;
    unsigned mask;
    int stamp;
    int16_t mainHistory[2][88][81],answers[1216][1216],takes[15][81][15];
    int16_t bias[2][3][8192];
    Layer layers[limitPly+6];
    std::vector<Action> permittedRoots;
    Trail trail;
    int64_t visited,budget;
    bool interrupted;
    std::function<bool()> expired;
    std::function<bool(const Decision&)> notify;
};
inline void clear(Workspace& w,unsigned mb){
    unsigned buckets=std::bit_floor(mb)*16384;
    w.mask=buckets-1;w.stamp=0;
    w.cache.assign(buckets*4,Cell{});
    std::memset(w.mainHistory,0,sizeof w.mainHistory);
    std::memset(w.answers,0,sizeof w.answers);
    std::memset(w.takes,0,sizeof w.takes);
    std::memset(w.bias,0,sizeof w.bias);
    for(auto& frame:w.layers){
        frame.previous=frame.staticScore=0;
        frame.killer[0]=frame.killer[1]=0;
    }
}
inline uint8_t cut[100][640];
inline void tune(){
    for(int d=1;d<100;d++)for(int n=1;n<640;n++)
        cut[d][n]=uint8_t(0.76+std::log(d)*std::log(n)/2.19);
}
inline int context(const State& s,Action m){return 81*pieceAfter(s,m)+goal(m)+1;}
inline void reward(int16_t& x,int v){x+=v-(int(x)*abs(v))/16000;}
inline void record(Workspace& w,const State& s,Layer* a,Action m,int v){
    reward(w.mainHistory[s.side][origin(m)][goal(m)],v);
    int id=context(s,m);
    if(a[-1].previous)reward(w.answers[a[-1].previous][id],v);
    if(a[-2].previous)reward(w.answers[a[-2].previous][id],v*3/5);
    if(a[-4].previous)reward(w.answers[a[-4].previous][id],v/3);
}
inline int gain(const State& s,Action m){
    int result=stake(s.at[goal(m)]&15);
    if(raised(m)){
        int k=s.at[origin(m)]&15;
        result+=value[k+8]-value[k];
    }
    return result;
}
/// 交換値を指定下限と比較する。利きの消失を追い、王による取りは危険な場合に止める。
inline bool adequate(const State& s,Action m,int threshold){
    int balance=gain(s,m)-threshold;
    if(balance<0)return false;
    int victim=pieceAfter(s,m),squareId=goal(m);
    Map live=occupied(s);
    if(!placed(m))live^=square(origin(m));
    int loss[42];loss[0]=balance;
    int color=s.side^1,n=0;
    while(victim!=King){
        Map hits=sources(s,color,squareId,live);
        if(!hits)break;
        int least=40000,i=0;
        while(hits){
            int attacker=take(hits);
            int cost=stake(s.at[attacker]&15);
            if(cost<least){least=cost;i=attacker;}
        }
        int k=s.at[i]&15;
        live^=square(i);
        if(k==King&&sources(s,1-color,squareId,live))break;
        bool rise=k<=Rook&&((square(i)|square(squareId))&camp[color]);
        loss[n+1]=stake(victim)-loss[n]+(rise?value[k+8]-value[k]:0);
        n++;
        if(std::max(-loss[n-1],loss[n])<0)break;
        color^=1;victim=k+8*rise;
    }
    while(n>0){
        loss[n-1]=std::min(loss[n-1],-loss[n]);
        n--;
    }
    return loss[0]>=0;
}
inline bool terminalCheck(const State& s,Action m){
    auto child=play(s,m);
    if(sources(child,child.side,child.king[s.side],occupied(child)))return false;
    Map check=checkers(child);
    if(!check)return false;
    List reply;
    list(child,reply,false,false,check);
    return reply.size==0;
}
/// 非王手局面でのみ呼ぶ。近接の支えと、合駒の乏しい離れた大駒打ちを調べる。
inline Action mateInOne(const State& s,const Cover& cover){
    int c=s.side,e=c^1,j=s.king[e];
    Map occ=occupied(s),near=jumps[King][j],empty=board&~occ;
    if(count(near&empty&~cover.once[c])>3)return 0;
    Map close=near&cover.once[c]&~cover.once[e];
    for(int k:{Gold,Silver,Knight,Rook,Bishop,Lance})if(s.pocket[c][k]){
        Map candidates=reach(k+16*e,j,occ)&empty&permitted[c][k];
        if(k!=Knight){
            Map far=0;
            if(major(k)&&!s.pocket[e][Pawn]&&!s.pocket[e][Gold]&&!s.pocket[e][Silver])
                far=~near&~cover.once[e];
            candidates&=close|far;
        }
        while(candidates){
            Action m=action(80+k,take(candidates));
            if(terminalCheck(s,m))return m;
        }
    }
    Map contacts=close&cover.twice[c]&~s.army[c];
    while(contacts){
        int to=take(contacts);
        Map attackers=sources(s,c,to,occ);
        while(attackers){
            int i=take(attackers),k=s.at[i]&15;
            if(k==King)continue;
            bool rise=k<=Rook&&((square(i)|square(to))&camp[c]);
            if(!(reach(k+16*c+8*rise,to,occ^square(i))&square(j)))continue;
            Action m=action(i,to,rise);
            if(terminalCheck(s,m))return m;
        }
    }
    return 0;
}
inline int shiftMate(int score,int ply){
    if(score>30000)return score+ply;
    if(score< -30000)return score-ply;
    return score;
}
inline int keyIndex(const State& s,int part){
    Key kings=Key(81*s.king[1]+s.king[0])*0x86f0c65827acdae5ULL;
    Key mixed=part==0?s.pawnHash:part==1?kings:s.pawnHash^kings;
    return int(mixed>>51);
}
/// 空盤でも届かず、射線を開きもしない手だけは王手でないと確定できる。
inline bool possibleCheck(const State& s,Action m,int k,int target,Map& discovers){
    int king=s.king[1-s.side];
    if(square(target)&reach(16*(1-s.side)+k,king,0))return true;
    if(placed(m))return false;
    if(discovers==~Map(0))discovers=screens(s,1-s.side);
    return bool(discovers&square(origin(m)));
}
inline int readNode(Workspace& w,const State& s,int depth,int ply,int lo,int hi,
                    int extra,int lower,bool canPass,Map check){
    Layer* a=w.layers+4+ply;
    a->line[0]=0;
    if(w.visited>=w.budget||(!(w.visited%64)&&w.expired&&w.expired())){
        w.interrupted=true;
        return 0;
    }
    ++w.visited;
    bool principal=hi-lo>1,quietSearch=depth<=0;
    int side=s.side;
    if(ply){
        int repetition=outcome(w.trail,lower);
        if(repetition!=ongoing)return repetition*(victory-ply);
        if(win(s))return victory-ply;
        lo=std::max(lo,-victory+ply);
        hi=std::min(hi,victory-ply-1);
        if(lo>=hi)return lo;
    }
    if(ply>=limitPly)return score(s);
    Cell* bucket=w.cache.data()+4*(s.hash&w.mask);
    Cell* entry=bucket;
    int priority=999;
    bool found=false;
    for(int j=0;j<4;j++){
        auto slot=bucket+j;
        if(slot->flags&&slot->signature==s.hash){
            entry=slot;found=true;break;
        }
        int age=(w.stamp-(slot->flags>>2))&63;
        int worth=slot->flags?slot->horizon-5*age:-400;
        if(worth<priority){priority=worth;entry=slot;}
    }
    Action preferred=found?entry->best:0;
    int tt=found?shiftMate(entry->points,-ply):0;
    int bound=found?entry->flags&3:0;
    if(!principal&&found&&entry->horizon>=depth&&(bound&(tt>=hi?2:1)))return tt;
    int startLo=lo,best=-wide,estimate=0,base=0;
    bool uptrend=false,underThreat=false;
    Action response=0;
    if(!check){
        if(found)base=entry->estimate;
        else{
            Cover control;
#ifdef FIRST_WAVE
            base=appraise<false,false>(s,control,nullptr);
#else
            base=appraise<false,true>(s,control,nullptr);
#endif
            if(depth==0){
                Action kill=mateInOne(s,control);
                if(kill){a->line[0]=kill;a->line[1]=0;return victory-ply-1;}
            }
            base=std::clamp(base,-27000,27000);
        }
        int adjust=0;
        for(int i=0;i<3;i++)adjust+=w.bias[side][i][keyIndex(s,i)];
        a->staticScore=estimate=base+std::clamp(adjust/32,-180,180);
        uptrend=ply>=2&&estimate>a[-2].staticScore;
        if(found&&abs(tt)<29000&&(bound&(tt>estimate?2:1)))estimate=tt;
        if(quietSearch){
            best=estimate;
            if(best>=hi||depth<=-15)return best;
            lo=std::max(lo,best);
        }else if(!principal&&abs(hi)<29000){
            if(depth<=7&&estimate-106*depth+53*uptrend>=hi)return (hi+2*estimate)/3;
            if(canPass&&depth>=3&&estimate>=hi&&count(s.army[side])>2){
                State opposite=s;opposite.side^=1;
                opposite.hash^=0x5a52297a8302f9d1ULL;
                int reduced=depth-3-depth/3-std::min(3,(estimate-hi)/190);
                a->previous=0;
                int boundary=int(w.trail.size());
                w.trail.push_back({opposite.hash,false});
                int pass=-readNode(w,opposite,reduced,ply+1,-hi,1-hi,extra,boundary,false,0);
                w.trail.pop_back();
                if(w.interrupted)return 0;
                if(pass>=hi)return pass>30000?hi:pass;
                underThreat=pass< -30000;
                response=a[1].line[0];
            }
        }
    }else a->staticScore=-wide;
    if(!preferred&&depth>=6&&ply>0)depth--;
    auto& moves=a->legal;
    moves.size=0;
    list(s,moves,quietSearch,ply!=0,check);
    if(moves.size==0)return quietSearch&&!check?best:-victory+ply;
    if(!ply&&!w.permittedRoots.empty()){
        moves.size=0;
        for(auto m:w.permittedRoots)moves.items[moves.size++]=m;
    }
    auto prior=w.answers[a[-1].previous],earlier=w.answers[a[-2].previous],far=w.answers[a[-4].previous];
    auto history=[&](Action m){
        int id=context(s,m);
        return w.mainHistory[side][origin(m)][goal(m)]+prior[id]+earlier[id]*2/3+far[id]/3;
    };
    for(int n=0;n<moves.size;n++){
        Action m=moves.items[n];
        int target=goal(m),captured=s.at[target]&15,arriving=pieceAfter(s,m);
        int& weight=a->priority[n];
        if(m==preferred)weight=2000000;
        else if(raised(m)||captured){
            weight=900000+14*gain(s,m)-value[arriving]+w.takes[arriving][target][captured];
            if(!quietSearch&&stake(arriving)>gain(s,m)&&!adequate(s,m,-45))weight-=1100000;
        }else if(m==a->killer[0]||m==a->killer[1])weight=600000+(m==a->killer[0]);
        else{
            weight=history(m);
            if(response&&goal(response)==target)weight+=underThreat?12500:1350;
            if(response&&goal(response)==origin(m))weight+=2100;
            if(placed(m)&&distance[target][s.king[1-side]]<=2)weight+=900;
        }
    }
    Action bestMove=0;
    int quietCount=0,tried=0;
    a[1].killer[0]=a[1].killer[1]=0;
    int quietLimit=(depth*depth+4)*(1+principal+uptrend)/2;
    Map discovers=~Map(0);
    for(int n=0;n<moves.size;n++){
        int ix=int(std::max_element(a->priority+n,a->priority+moves.size)-a->priority);
        int order=a->priority[ix];
        Action m=moves.items[ix];
        a->priority[ix]=a->priority[n];
        moves.items[ix]=moves.items[n];
        int target=goal(m),victim=s.at[target]&15,k=pieceAfter(s,m);
        bool quiet=!victim&&!raised(m);
        if(quietSearch&&!check&&m!=preferred){
            int surplus=gain(s,m);
            if(best+surplus+200<lo)continue;
            if(stake(k)>surplus&&!adequate(s,m,-48))continue;
        }
        int hist=quiet?history(m):0;
        bool consider=!check&&ply&&tried&&!quietSearch&&!underThreat&&best> -30000;
        bool defer=false;
        bool cutQuiet=false,see=false;
        if(consider){
            cutQuiet=quiet&&((depth<=7&&quietCount>=quietLimit)
                         ||(!principal&&depth<=4&&estimate+110*depth+95+hist/43<lo)
                         ||(depth<=4&&hist<-3900*depth));
            see=quiet?(depth<=5&&order<600000):(order<0&&depth<=4);
            if(cutQuiet||see){
                defer=possibleCheck(s,m,k,target,discovers);
                if(!defer&&(cutQuiet||!adequate(s,m,-(quiet?94:116)*depth)))continue;
            }
        }
        State child=play(s,m);
        __builtin_prefetch(w.cache.data()+4*(child.hash&w.mask));
        Map nextCheck=checkers(child);
        if(defer&&!nextCheck&&(cutQuiet||!adequate(s,m,-(quiet?94:116)*depth)))continue;
        int extension=0;
        if(depth>0&&extra<7){
            if(check&&moves.size==1)extension=1;
            else if(nextCheck&&(tried<3||depth>=4)&&adequate(s,m,-80))extension=1;
        }
        int nextDepth=depth-1+extension,reduction=0;
        if(depth>=3&&tried>=2+principal&&!underThreat){
            reduction=cut[std::min(depth,99)][tried]+1-principal-uptrend;
            if(check)reduction--;
            if(nextCheck)reduction-=2;
            if(quiet)reduction-=std::clamp(hist/5600,-2,3)+(order>=600000);
            else reduction-=order>=0?3:1;
            reduction=std::clamp(reduction,0,nextDepth-1);
        }
        a->previous=context(s,m);
        w.trail.push_back({child.hash,bool(nextCheck)});
        auto visit=[&](int d,int beta){
            return -readNode(w,child,d,ply+1,-beta,-lo,extra+extension,lower,true,nextCheck);
        };
        int v;
        if(!tried)v=visit(nextDepth,hi);
        else{
            v=visit(nextDepth-reduction,lo+1);
            if(!w.interrupted&&reduction&&v>lo)v=visit(nextDepth,lo+1);
            if(!w.interrupted&&principal&&v>lo&&v<hi)v=visit(nextDepth,hi);
        }
        w.trail.pop_back();
        if(w.interrupted)return 0;
        tried++;
        if(v>best){
            best=v;bestMove=m;
            if(v>lo){
                lo=v;a->line[0]=m;
                for(int i=0;i<limitPly-ply;i++){
                    a->line[i+1]=a[1].line[i];
                    if(!a->line[i+1])break;
                }
            }
        }
        if(lo>=hi){
            if(!quietSearch){
                int bonus=std::min(1850,39*depth*depth+42*depth);
                if(quiet){
                    if(a->killer[0]!=m){
                        a->killer[1]=a->killer[0];
                        a->killer[0]=m;
                    }
                    record(w,s,a,m,bonus);
                    for(int j=0;j<quietCount;j++)record(w,s,a,a->quiets[j],-bonus*3/4);
                }else reward(w.takes[k][target][victim],bonus);
            }
            break;
        }
        if(quiet)a->quiets[quietCount++]=m;
    }
    int type=best>=hi?2:best<=startLo?1:3;
    if(!quietSearch&&!check&&abs(best)<28000&&bestMove&&!raised(bestMove)&&!s.at[goal(bestMove)]){
        int error=best-a->staticScore;
        if(type==3||(type==2?error>0:error<0)){
            for(int i=0;i<3;i++){
                int16_t& x=w.bias[side][i][keyIndex(s,i)];
                x=std::clamp(x-x/30+error*std::min(12,depth)/8,-3400,3400);
            }
        }
    }
    if(best&&(ply||w.permittedRoots.empty())&&(entry->signature!=s.hash||type==3||depth+3>=entry->horizon)){
        *entry={s.hash,int16_t(shiftMate(best,ply)),int16_t(base),bestMove?bestMove:preferred,
                uint8_t(std::max(0,depth)),uint8_t(w.stamp*4+type)};
    }
    return best;
}
/// 入力の許可手列は検査済みの合法手に限る。停止時には直前の完了深さの結果を返す。
inline Decision run(Workspace& w,const State& s,const Trail& past,int maxDepth,int64_t nodes,
                    const std::vector<Action>& subset={}){
    w.stamp=(w.stamp+1)%64;
    w.budget=nodes;w.visited=0;w.interrupted=false;
    w.permittedRoots=subset;
    w.trail=past;
    w.trail.reserve(past.size()+limitPly+2);
    Map checks=checkers(s);
    w.trail.push_back({s.hash,bool(checks)});
    Decision choice;
    List root;list(s,root,false,false,checks);
    if(!root.size){choice.points=-victory;return choice;}
    choice.line[0]=subset.empty()?root.items[0]:subset.front();
    for(int d=1;d<=maxDepth;d++){
        int window=d<5?wide*2:49;
        for(;;){
            int a=std::max(-wide,choice.points-window);
            int b=std::min(wide,choice.points+window);
            int result=readNode(w,s,d,0,a,b,0,0,true,checks);
            if(w.interrupted)return choice;
            if(result>a&&result<b){
                choice={d,result,w.layers[4].line};
                break;
            }
            window*=3;
        }
        if(w.notify&&w.notify(choice))break;
        if(abs(choice.points)>30000||w.visited>=nodes)break;
    }
    return choice;
}
}
