#include "mate.h"
#include <algorithm>
#include <array>

namespace hayate {
namespace {
constexpr int Huge=1<<24,Depth=63;
/// 手番側の目的までの証明数・反証数。攻めは詰み、受けは逃れが目的。
struct ProofNode {
    int pn=1,dn=1;
    Move best=0;
    int length=0;
};
/// 世代と残り深さで区別される証明数の記録。
struct Saved {
    uint64_t key=0;
    unsigned epoch=0;
    ProofNode proof;
};
/// 指し手と同点時の優先度、子局面の探索結果。
struct Choice {Move m;int bias;ProofNode sub;};
/// その深さの候補と循環検査用の局面識別子。
struct Level {Choice choices[768];uint64_t id;};

constexpr ProofNode Lost{Huge,0},Won{0,Huge};

uint64_t code(uint64_t id,int ply){
    // 残り深さごとに別の局面として扱って証明の循環を防ぐ。
    return id+0x9e3779b97f4a7c15ULL*ply;
}
int priority(const Position& p,Move m,bool attackSide){
    int victim=type(p.cell[to(m)]);
    int t=p.mover(m);
    if(!attackSide)return 40*(victim!=0)+20*(t==K)-t;
    int k=p.king[1-p.turn];
    bool near=attack(K,k,0)&one(to(m));
    return 100*int(near)+40*(victim!=0)+20*up(m)+10*(t==G)+t;
}
}

/// 詰み探索用の作業領域。通常探索の置換表とは共有しない。
struct Mate::Data {
    std::vector<Saved> cache=std::vector<Saved>(1<<17);
    std::unique_ptr<Level[]> levels{new Level[Depth+1]};
    unsigned epoch=0;
    Time::time_point deadline;
    const std::atomic<bool>* stop;
    bool halt,cut;
    uint64_t limit,nodes;
    /// 指定キーの格納場所を返す。
    Saved& access(uint64_t key){
        return cache[(key^(key>>23)^(key>>41))&(cache.size()-1)];
    }
    /// 同じ世代と局面の証明数を返し、未探索なら初期値を返す。
    ProofNode get(uint64_t key){
        auto& item=access(key);
        return item.epoch==epoch&&item.key==key?item.proof:ProofNode{};
    }
    /// 探索を打ち切る条件が成立したか調べる。
    bool done(){
        return halt=stop->load(std::memory_order_relaxed)||(limit&&nodes>=limit)||
            (!(nodes&15)&&Time::now()>=deadline);
    }
    /// 証明数または反証数が親から渡された閾値に達するまで探索する。
    ProofNode visit(const Position& p,int ply,int phi,int delta){
        if(done())return {};
        nodes++;
        bool offense=!(ply&1);
        auto& level=levels[ply];
        level.id=p.id;
        auto key=code(p.id,ply);
        Moves all;
        generate(p,all,offense?Checks:All);
        auto save=[&](ProofNode result){
            access(key)={key,epoch,result};
            return result;
        };
        if(!all.n)return save(Lost);
        if(ply==Depth){
            cut=true;
            return save(offense?Lost:Won);
        }
        for(int i=0;i<all.n;i++){
            Move m=all.data[i];
            auto q=p;
            play(q,m);
            ProofNode h=get(code(q.id,ply+1));
            // 循環は攻めの失敗。王手の連続なので攻め側には勝ち筋がない。
            for(int j=ply-3;j>=0;j-=2)if(levels[j].id==q.id){
                h=offense?Won:Lost;
                cut=true;
                break;
            }
            if(offense&&h.dn==1&&h.pn==1){
                Moves replies;
                generate(q,replies);
                if(!replies.n)return save({0,Huge,m,1});
                if(replies.n>1)h.pn=replies.n;
            }
            level.choices[i]={m,priority(p,m,offense),h};
        }
        for(;;){
            int best=-1,first=Huge,second=Huge,total=0,bias=-999,longest=-1;
            Move delay=0;
            for(int i=0;i<all.n;i++){
                auto& c=level.choices[i];
                const auto& h=c.sub;
                total=std::min(Huge,total+h.pn);
                if(h.length>longest){longest=h.length;delay=c.m;}
                if(h.dn<first||(h.dn==first&&c.bias>bias)){
                    second=first;
                    best=i;
                    first=h.dn;
                    bias=c.bias;
                }else second=std::min(second,h.dn);
            }
            auto& c=level.choices[best];
            if(first==0)return save({0,Huge,c.m,c.sub.length+1});
            if(total==0)return save({Huge,0,delay,longest+1});
            if(first>=phi||total>=delta)return save({first,total,c.m,0});
            // 父の反証には全候補の証明が必要。次点より高くなるまで最小の候補を読む。
            int childPhi=delta-total+c.sub.pn;
            int childDelta=std::min(phi,second+1);
            auto q=p;
            play(q,c.m);
            c.sub=visit(q,ply+1,childPhi,childDelta);
            if(halt)return {};
        }
    }

    /// 証明表から代表手順を復元し、最終局面まで合法性を確認する。
    bool line(Position q,std::vector<Move>& pv){
        for(int n=0;n<=Depth;n++){
            Moves all;
            generate(q,all,(n&1)?All:Checks);
            if(!all.n)return (n&1)&&inCheck(q);
            auto node=get(code(q.id,n));
            if((n%2?node.dn:node.pn)||!all.contains(node.best))return false;
            pv.push_back(node.best);
            play(q,node.best);
        }
        return false;
    }
};

Mate::Mate():data(std::make_unique<Data>()){}
Mate::~Mate()=default;

Solution Mate::solve(const Position& p,Time::time_point deadline,const std::atomic<bool>& stop,
                     uint64_t limit){
    auto& d=*data;
    d.stop=&stop;
    d.deadline=deadline;
    d.halt=d.cut=false;
    d.nodes=0;
    d.limit=limit;
    if(!++d.epoch){std::fill(d.cache.begin(),d.cache.end(),Saved{});++d.epoch;}
    ProofNode root=d.visit(p,0,Huge,Huge);
    Solution result;
    result.nodes=d.nodes;
    if(!d.halt){
        if(!root.pn){
            if(d.line(p,result.pv))result.state=Proof::Mate;
            else result.pv.clear();
        }else if(!root.dn&&!d.cut)result.state=Proof::Escape;
    }
    return result;
}
}
