#include "search.hpp"
#include <cmath>
#include <cstring>
namespace nagi {
namespace {
constexpr int Win=29000,Inf=30500,Missing=32000,Exact=3,Lower=2,Upper=1;
constexpr int stride=16*81;
int16_t packed(int score,int ply){return score>Win?score+ply:score<-Win?score-ply:score;}
void adjust(int16_t& v,int bonus){
    bonus=std::clamp(bonus,-1600,1600);
    v+=bonus-v*std::abs(bonus)/8192;
}
int indexOf(const Board& b,Move m){return after(b,m)*81+to(m);}
int reduction[100][641];
bool prepare(){
    for(int d=1;d<100;d++) for(int i=1;i<=640;i++)
        reduction[d][i]=int(0.55+std::log(d)*std::log(i)/2.24);
    return true;
}
const bool ready=prepare();
}
int repeat(const Trail& path,int start){
    int n=int(path.size())-1;
    if(n-start<6) return 0;
    Key k=path[n].hash;
    int times=1;
    for(int i=n-2;i>=start;i-=2) if(path[i].hash==k&&++times==4){
        bool opp=true,us=true;
        for(int j=n;j>i;j-=2){
            opp&=path[j].checked;
            us&=path[j-1].checked;
        }
        return us?-mateValue:opp?mateValue:drawCode;
    }
    return 0;
}
int exchange(const Board& b,Move m){
    int x=to(m),v=after(b,m),s=b.turn^1;
    int gains[42],d=0;
    gains[0]=profit(b,m);
    Mask o=occ(b)&~bit(x);
    if(!drop(m)) o^=bit(from(m));
    constexpr int cheap[]={P,L,N,S,G,PN,PL,PS,Tok,B,R,H,D,K};
    for(;;){
        Mask available=threats(b,s,x,o);
        if(!available) break;
        int p=K;
        for(int h:cheap) if(available&b.type[h]){p=h;break;}
        int a=low(available&b.type[p]);
        o^=bit(a);
        if(p==K&&threats(b,s^1,x,o)) break;
        int promoted=p;
        if(p<K&&p!=G&&((bit(a)|bit(x))&zone[s])&&value[p+8]>value[p]) promoted+=8;
        gains[d+1]=gain(v)+value[promoted]-value[p]-gains[d];
        ++d;
        if(p==K) break;
        v=promoted;
        s^=1;
    }
    while(d){gains[d-1]=std::min(gains[d-1],-gains[d]);--d;}
    return gains[0];
}
Search::Search(int mb):table(std::bit_floor(unsigned(std::clamp(mb,1,1024)))*16384),
    stack(maxPly+3),responses(stride*stride),history(2*16384),captures(stride*16),corr(2*32768){
    path.reserve(600);
}
void Search::reset(){
    std::fill(table.begin(),table.end(),Group{});
    for(auto* v:{&responses,&history,&captures,&corr}) std::fill(v->begin(),v->end(),0);
    generation=0;
}
int16_t* Search::response(int prev){return responses.data()+stride*prev;}
int Search::correction(const Board& b,int error,int rate){
    auto* p=corr.data()+b.turn*32768;
    int16_t& pawns=p[(b.pawns>>19)&16383];
    int16_t& kings=p[16384+b.king[0]*81+b.king[1]];
    int16_t& shape=p[24576+(((b.pawns>>38)+b.king[b.turn]*147)&8191)];
    if(rate){
        int change=std::clamp(error,-300,300)*32;
        for(auto i:{&pawns,&kings,&shape}) *i+=((change-*i)*rate)/256;
    }
    return std::clamp((pawns+kings+shape)/128,-170,170);
}
int Search::visit(const Board& b,Mask checks,int d,int lo,int hi,int ply,int start,bool cut,int ext){
    Layer& a=stack[ply];
    a.len=0;
    if(nodes>=limit.nodes||(!(nodes&63)&&limit.stop&&limit.stop())){
        aborted=true;
        return 0;
    }
    ++nodes;
    bool root=!ply,pv=hi-lo>1,inCheck=bool(checks),q=d<=0;
    if(!root){
        int r=repeat(path,start);
        if(r) return r==drawCode?0:packed(r,-ply);
        lo=std::max(lo,ply-mateValue);
        hi=std::min(hi,mateValue-ply-1);
        if(lo>=hi) return lo;
        if(ply>=maxPly||d< -22) return evaluate(b);
        if(rank(b.turn,b.king[b.turn])<3&&declareWin(b)) return mateValue-ply-1;
    }
    Key key=b.hash;
    auto& bucket=table[(key>>1)&(table.size()-1)];
    Slot* entry=&bucket.data[0];
    int weakest=10000;
    bool hit=false;
    for(auto& cell:bucket.data){
        if(cell.key==key&&cell.tag){entry=&cell;hit=true;break;}
        int worth=cell.depth+((cell.tag&252)==generation?6:0);
        if(worth<weakest){weakest=worth;entry=&cell;}
    }
    int old=hit?packed(entry->score,-ply):0;
    Move tt=hit?entry->move:0;
    int bound=hit?entry->tag&3:0;
    if(!pv&&hit&&entry->depth>=d&&((bound&Lower&&old>=hi)||(bound&Upper&&old<=lo)))
        return old;
    int initialLo=lo;
    Move finish=0;
    int raw=inCheck?Missing:hit&&entry->eval!=Missing?entry->eval:evaluate(b,d==0?&finish:nullptr);
    if(finish){
        a.len=1;
        a.pv[0]=finish;
        return mateValue-ply-1;
    }
    int stat=a.stat=inCheck?Missing:raw+correction(b,0,0);
    bool improves=ply>1&&!inCheck&&stat>stack[ply-2].stat;
    int best=-Inf;
    Move bestMove=0,threat=0;
    bool danger=false;
    auto store=[&](int result,int flag){
        if((root&&!filter.empty())||aborted||!result) return;
        if(entry->key==key&&entry->depth>std::max(0,d)+3&&flag!=Exact) return;
        auto m=bestMove?bestMove:tt;
        *entry={key,m,packed(result,ply),int16_t(raw),Byte(std::max(d,0)),Byte(generation|flag)};
    };
    if(!inCheck){
        if(q){
            best=stat;
            if(best>=hi){if(!hit) store(best,Lower);return best;}
            lo=std::max(lo,best);
        }else if(!pv&&std::abs(hi)<Win){
            int guess=stat;
            if(((bound&Lower)&&old>guess)||((bound&Upper)&&old<guess)) guess=old;
            if(d<=7&&guess-(93*d+22-50*improves)>=hi) return (guess+hi)/2;
            if(d>=3&&guess>=hi&&stat>=hi-130&&a.last&&count(b.side[b.turn])>=4){
                Board c=b;
                pass(c);
                int reduction=3+d/4+std::min(3,std::max(0,stat-hi)/250);
                Layer& child=stack[ply+1];
                child.context=0;
                child.last=0;
                path.push_back({c.hash,false});
                int val=-visit(c,0,d-reduction,-hi,1-hi,ply+1,int(path.size())-1,!cut,ext);
                path.pop_back();
                if(aborted) return 0;
                if(val>=hi) return val>Win?hi:val;
                danger=val<-Win;
                if(child.len) threat=child.pv[0];
            }
        }
    }
    if(!root&&!tt&&!inCheck&&d>=4&&(pv||cut)) --d;
    generate(b,a.list,checks,q,!root&&!inCheck);
    if(!a.list.n){
        if(!q||inCheck) return ply-mateValue;
        store(best,best>initialLo?Exact:Upper);
        return best;
    }
    int s=b.turn;
    int16_t* h=history.data()+16384*s;
    auto* c1=response(a.context);
    auto* c2=response(ply?stack[ply-1].context:0);
    Move* moves=a.list.m;
    for(int i=0;i<a.list.n;i++){
        Move m=moves[i];
        int x=to(m),id=indexOf(b,m),take=kind(b.sq[x]);
        int priority;
        if(m==tt) priority=900000;
        else if(take||(m&Plus)){
            int delta=profit(b,m),risk=gain(after(b,m));
            bool ok=delta>=risk||exchange(b,m)>=-45;
            priority=(ok?200000:-30000)+delta*7-risk/3+captures[id*16+take];
            if(a.last&&x==to(a.last)) priority+=1000;
        }else{
            priority=int(h[m])+c1[id]+c2[id]/2;
            if(m==a.killer[0]) priority+=15000;
            if(m==a.killer[1]) priority+=10000;
            if(drop(m)&&a.last&&to(a.last)==x) priority+=150;
            if(threat&&x==to(threat)) priority+=danger?80000:3600;
            if(threat&&!drop(m)&&from(m)==to(threat)) priority+=2800;
            if(inCheck&&piece(b,m)==K) priority+=1800;
            if(ring[b.king[s^1]]&bit(x)) priority+=1100;
        }
        a.order[i]=priority;
    }
    int searched=0,quiets=0;
    int quietLimit=2+(d*d*(improves?2:1))/2;
    bool mayPrune=!root&&!inCheck&&!danger&&!pv;
    Mask checksFrom[16],discover=0;
    bool fast=a.list.n>22&&!q;
    if(fast){
        int enemy=b.king[s^1];
        discover=blockers(b,s^1)&b.side[s];
        for(int k=1;k<=15;k++) checksFrom[k]=attacks(s^1,k,enemy,occ(b));
    }
    for(int i=0;i<a.list.n;i++){
        int top=i;
        for(int j=i+1;j<a.list.n;j++) if(a.order[j]>a.order[top]) top=j;
        std::swap(a.order[i],a.order[top]);
        std::swap(moves[i],moves[top]);
        Move m=moves[i];
        if(root&&!filter.empty()&&std::find(filter.begin(),filter.end(),m)==filter.end()) continue;
        int x=to(m),id=indexOf(b,m),victim=kind(b.sq[x]);
        bool quiet=!victim&&!(m&Plus);
        int hist=quiet?int(h[m])+c1[id]+c2[id]/2:captures[id*16+victim];
        Mask gives=0;
        bool need=!fast||bool(discover&bit(from(m)));
        if(!need) gives=checksFrom[after(b,m)]&bit(x);
        if(!need&&!gives&&quiet&&searched&&best>-Win&&mayPrune){
            if(d<=7&&quiets>=quietLimit&&hist<3800) continue;
            if(d<=3&&stat+68+114*d<lo&&hist<2500) continue;
            if(d<=5&&hist< -1000*d) continue;
        }
        Board child=b;
        play(child,m);
        if(need) gives=checkers(child);
        __builtin_prefetch(&table[(child.hash>>1)&(table.size()-1)],0,1);
        if(q&&!inCheck&&!gives){
            if(stat+profit(b,m)+125<lo){best=std::max(best,stat+profit(b,m));continue;}
            if(a.order[i]<0||(d< -3&&x!=to(a.last)&&victim!=R&&victim!=B)) continue;
            if(searched>=3&&x!=to(a.last)&&victim<P+4) continue;
        }
        if(!q&&searched&&best>-Win&&gives&&mayPrune&&d<=3&&i>4
            &&exchange(b,m)<-220*d) continue;
        if(!q&&searched&&best>-Win&&!gives&&mayPrune){
            if(quiet){
                if(d<=7&&quiets>=quietLimit&&hist<3800) continue;
                if(d<=3&&stat+68+114*d<lo&&hist<2500) continue;
                if(d<=5&&hist< -1000*d) continue;
                if(d<=5&&hist<1700&&exchange(b,m)<-90*d) continue;
            }else if(d<=4&&a.order[i]<0&&exchange(b,m)<-110*d*d) continue;
        }
        int plus=0;
        if(!q&&!root&&ext<7){
            if(inCheck&&a.list.n==1) plus=1;
            else if(gives&&(pv||d>=3)&&exchange(b,m)>=0) plus=1;
            else if(pv&&!quiet&&x==to(a.last)&&d<=3&&ext<3) plus=1;
        }
        int next=d-1+plus;
        auto& frame=stack[ply+1];
        frame.last=m;frame.context=id;
        path.push_back({child.hash,bool(gives)});
        int score;
        if(!searched)
            score=-visit(child,gives,next,-hi,-lo,ply+1,start,!pv&&!cut,ext+plus);
        else{
            int r=0;
            if(d>=3&&searched>=1+int(pv)&&!plus&&!danger){
                r=reduction[std::min(d,99)][searched+1]-int(pv)+int(cut)-int(inCheck)
                    +int(!improves&&!pv)-hist/3000;
                if(gives) r=std::min(2,r-2);
                if(!quiet) r=(a.order[i]<0)?r/2:0;
                else if(m==a.killer[0]||m==a.killer[1]) --r;
                r=std::clamp(r,0,next-1);
            }
            score=-visit(child,gives,next-r,-lo-1,-lo,ply+1,start,true,ext+plus);
            if(!aborted&&score>lo&&r)
                score=-visit(child,gives,next,-lo-1,-lo,ply+1,start,!cut,ext+plus);
            if(!aborted&&pv&&score>lo&&score<hi)
                score=-visit(child,gives,next,-hi,-lo,ply+1,start,false,ext+plus);
        }
        path.pop_back();
        if(aborted) return 0;
        ++searched;
        if(quiet) ++quiets;
        if(score>best){
            best=score;
            bestMove=m;
            a.pv[0]=m;
            a.len=frame.len+1;
            std::copy_n(frame.pv,frame.len,a.pv+1);
        }
        if(score>lo) lo=score;
        if(lo>=hi){
            if(!q){
                int reward=std::min(1450,d*d*23+36*d);
                if(quiet&&m!=a.killer[0]){
                    a.killer[1]=a.killer[0];a.killer[0]=m;
                }
                for(int j=0;j<=i;j++){
                    Move trial=moves[j];
                    int u=indexOf(b,trial),take=kind(b.sq[to(trial)]);
                    int change=j==i?reward:-reward*3/5;
                    if(!take&&!(trial&Plus)){
                        if(quiet){
                            adjust(h[trial],change);
                            if(a.context) adjust(c1[u],change);
                            if(ply&&stack[ply-1].context) adjust(c2[u],change/2);
                        }
                    }else adjust(captures[16*u+take],change);
                }
            }
            break;
        }
    }
    int flag=best>=hi?Lower:best<=initialLo?Upper:Exact;
    if(!q&&!inCheck&&bestMove&&std::abs(best)<Win&&!b.sq[to(bestMove)]&&!(bestMove&Plus)
       &&(flag==Exact||(flag==Lower?best>stat:best<stat)))
        correction(b,best-raw,std::min(64,4*d+2));
    store(best,flag);
    return best;
}
Result Search::run(const Board& b,const Trail& historyPath,const Limit& l,
                   std::vector<Move> allowed,std::function<void(const Result&)> report){
    Result result;
    nodes=0;aborted=false;limit=l;filter=std::move(allowed);
    generation=(generation+4)&252;
    path=historyPath;
    Mask checks=checkers(b);
    if(path.empty()||path.back().hash!=b.hash) path.push_back({b.hash,bool(checks)});
    auto& root=stack[0];
    root.context=root.last=0;
    for(auto& a:stack) a.killer[0]=a.killer[1]=0;
    Moves moves;
    generate(b,moves,checks);
    for(int i=0;i<moves.n;i++)
        if(filter.empty()||std::find(filter.begin(),filter.end(),moves.m[i])!=filter.end()){
            result.pv={moves.m[i]};break;
        }
    if(result.pv.empty()){result.score=-mateValue;return result;}
    int stability=0;
    for(int d=1;d<=std::min(88,l.depth);d++){
        int width=d<5?Inf:47;
        int center=result.score;
        int score;
        for(;;){
            int lo=width>=Inf?-Inf:std::max(-Inf,center-width);
            int hi=width>=Inf?Inf:std::min(Inf,center+width);
            score=visit(b,checks,d,lo,hi,0,0,false,0);
            if(aborted||(score>lo&&score<hi)) break;
            width=std::min(Inf,width*2+20);
        }
        if(aborted) break;
        if(!root.len) break;
        stability=result.pv[0]==root.pv[0]?stability+1:0;
        result.pv.assign(root.pv,root.pv+root.len);
        result.depth=d;result.used=nodes;result.score=score;
        if(report) report(result);
        if(std::abs(score)>Win||(l.done&&l.done(stability,score-center))) break;
    }
    result.used=nodes;
    return result;
}
}
