#include "mate.hpp"
namespace nagi {
namespace {
constexpr int Huge=100000000;
}
void Proof::expand(int i,const Board& b,int depth){
    bool attack=!(depth&1);
    for(int a=depth-2;a>=0;a-=2) if(path[a]==b.hash){
        uncertain=true;
        tree[i].pn=attack?Huge:0;
        tree[i].dn=attack?0:Huge;
        return;
    }
    Moves choices;
    generate(b,choices);
    auto begin=tree[i].begin=int(tree.size());
    if(!choices.n){
        tree[i].pn=Huge;tree[i].dn=0;
        return;
    }
    if(depth>=maxDepth){
        uncertain=true;
        tree[i].pn=attack?Huge:0;
        tree[i].dn=attack?0:Huge;
        return;
    }
    int k=b.king[b.turn^1];
    Mask direct[16]{},open=0;
    if(attack){
        open=blockers(b,b.turn^1)&b.side[b.turn];
        for(int h=1;h<=15;h++) direct[h]=attacks(b.turn^1,h,k,occ(b));
    }
    for(int a=0;a<choices.n;a++){
        Move m=choices.m[a];
        if(attack&&!(direct[after(b,m)]&bit(to(m)))){
            if(!(open&bit(from(m)))) continue;
            Board next=b;
            play(next,m);
            if(!checkers(next)) continue;
        }
        if(total>=cap){interrupted=true;return;}
        tree.push_back(Node{1,1,-1,m,0});
        ++total;
    }
    if(attack){
        auto priority=[&](Move m){
            int x=to(m);
            return (ring[k]&bit(x)?16:0)+8*bool(m&Plus)+4*bool(b.sq[x])+2*drop(m)+(after(b,m)==G);
        };
        std::sort(tree.begin()+begin,tree.end(),[&](auto& a,auto& c){
            return priority(a.edge)>priority(c.edge);
        });
    }
    tree[i].size=uint16_t(tree.size()-begin);
    if(!tree[i].size){tree[i].pn=Huge;tree[i].dn=0;}
}
void Proof::descend(int i,const Board& b,int depth,int limitP,int limitD){
    if(interrupted||stop()){interrupted=true;return;}
    path[depth]=b.hash;
    if(tree[i].begin<0) expand(i,b,depth);
    if(interrupted||!tree[i].size) return;
    int first=tree[i].begin,end=first+tree[i].size;
    for(;;){
        int one=Huge,two=Huge,sum=0,pick=first;
        for(int j=first;j<end;j++){
            auto& child=tree[j];
            sum=std::min(Huge,sum+child.pn);
            if(child.dn<one){two=one;one=child.dn;pick=j;}
            else two=std::min(two,child.dn);
        }
        tree[i].pn=one;tree[i].dn=sum;
        if(one>=limitP||sum>=limitD||one==0||sum==0) return;
        Board next=b;
        play(next,tree[pick].edge);
        descend(pick,next,depth+1,limitD-sum+tree[pick].pn,std::min(limitP,two+1));
        if(interrupted) return;
    }
}
std::vector<Move> Proof::line(int i,int depth) const{
    std::vector<Move> best;
    auto& node=tree[i];
    for(int j=node.begin;j<node.begin+node.size;j++){
        if(!(depth&1)&&tree[j].dn) continue;
        auto suffix=line(j,depth+1);
        if(best.empty()||suffix.size()+1>best.size()){
            best=std::move(suffix);
            best.insert(best.begin(),tree[j].edge);
        }
        if(!(depth&1)) break;
    }
    return best;
}
Answer Proof::solve(const Board& b,std::function<bool()> halted,unsigned capacity){
    stop=std::move(halted);
    total=0;cap=capacity;interrupted=false;
    Answer out;
    maxDepth=63;
    for(;;){
        tree.clear();
        tree.emplace_back();
        uncertain=false;
        descend(0,b,0,Huge,Huge);
        if(interrupted) break;
        if(tree[0].pn){
            if(!uncertain&&tree[0].dn==0&&out.moves.empty()) out.status=-1;
            break;
        }
        out.status=1;
        out.moves=line(0,0);
        if(out.moves.size()<=1) break;
        maxDepth=int(out.moves.size())-2;
    }
    out.nodes=total;
    return out;
}
}
