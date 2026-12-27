#include "rules.hpp"
#include <cctype>
#include <charconv>
#include <sstream>

namespace dawn {
const Geometry geo;
static constexpr char symbols[]=" PLNSBRGK";

Geometry::Geometry() {
    Key seed=0xa1ce379aa8790341ULL;
    auto next=[&] {
        seed^=seed>>12; seed^=seed<<25; seed^=seed>>27;
        return seed*2685821657736338717ULL & ~Key(1);
    };
    for (auto &a:boardKey) for (auto &v:a) v=next();
    for (auto &a:stockKey) for (auto &v:a) v=next();
    constexpr int dx[]={0,0,-1,1,-1,1,-1,1};
    constexpr int dy[]={-1,1,0,0,-1,1,1,-1};
    for (int s=0;s<81;++s) {
        file[s/9]|=bit(s);
        for (int d=0;d<8;++d) {
            int x=s/9,y=s%9;
            while (true) {
                x+=dx[d]; y+=dy[d];
                if (x<0||x>=9||y<0||y>=9) break;
                int t=x*9+y;
                between[s][t]=ray[d][s];
                ray[d][s]|=bit(t);
            }
        }
        for (int c:{0,1}) {
            if (rankOf(c,s)<3) zone[c]|=bit(s);
            for (int k=1;k<=Gold;k++)
                if (rankOf(c,s)>=(k<=Lance?1:k==Knight?2:0)) live[c][k]|=bit(s);
            for (int t=0;t<81;t++) if (s!=t) {
                int x=std::abs(s/9-t/9), f=(c?1:-1)*(t%9-s%9);
                auto mark=[&](int k){step[k+16*c][s]|=bit(t);};
                if (x==1&&f==2) mark(Knight);
                if (x>1||std::abs(f)>1) continue;
                mark(King);
                if (x==0&&f==1) mark(Pawn);
                if (x+std::abs(f)==1) mark(Horse); else mark(Dragon);
                if (f==1||(x==1&&f==-1)) mark(Silver);
                if (!(x==1&&f==-1))
                    for (int k:{Gold,Tokin,ProLance,ProKnight,ProSilver}) mark(k);
            }
        }
    }
}

static void toggle(Board &b,int s,int code) {
    b.team[side(code)]^=bit(s);
    b.pieces[kind(code)]^=bit(s);
    b.key+=(b.team[side(code)]&bit(s))?geo.boardKey[code][s]:-geo.boardKey[code][s];
}
static void updateCheck(Board &b) {
    b.check=attackers(b,b.king[b.turn],1-b.turn,b.occupied());
}

Board read(std::string sfen) {
    auto require=[](bool ok){if (!ok) throw std::invalid_argument("SFENが不正です");};
    Board p;
    std::istringstream input(sfen);
    std::string board,turn,stock,n,extra;
    require(bool(input>>board>>turn>>stock>>n)&&!(input>>extra));
    const char *end=n.data()+n.size();
    auto parsed=std::from_chars(n.data(),end,p.ply);
    require(parsed.ec==std::errc{}&&parsed.ptr==end&&p.ply>=1&&p.ply<=10000000);
    require(turn=="b"||turn=="w");
    p.turn=p.key=turn=="w";
    int left[]={0,18,4,4,4,2,2,4,2};
    auto decode=[&](unsigned char ch,int count) {
        int k=0;
        for (int i=1;i<=King;++i) if (symbols[i]==std::toupper(ch)) k=i;
        require(k && (left[k]-=count)>=0);
        return k;
    };
    int file=8,row=0;
    bool pro=false;
    for (unsigned char ch:board) {
        if (ch=='/') {require(!pro&&file==-1&&row<8); ++row; file=8;}
        else if (ch=='+') {require(!pro); pro=true;}
        else if (ch>='1'&&ch<='9') {file-=ch-'0'; require(!pro&&file>=-1);}
        else {
            int c=!!std::islower(ch),k=decode(ch,1),s=file*9+row;
            require(file>=0&&(!pro||k<=Rook));
            if (k==King) {require(p.king[c]==None); p.king[c]=s;}
            p.sq[s]=16*c+k+8*pro;
            toggle(p,s,p.sq[s]);
            --file;
            pro=false;
        }
    }
    require(file==-1&&row==8&&!pro);
    if (stock!="-") {
        int count=0;
        for (unsigned char ch:stock) {
            if (std::isdigit(ch)) {
                count=count*10+ch-'0';
                require(count>0&&count<=18);
            } else {
                if (!count) count=1;
                int c=!!std::islower(ch),k=decode(ch,count);
                require(k<=Gold&&!p.hand[c][k]);
                p.hand[c][k]=count;
                p.key+=count*geo.stockKey[c][k];
                count=0;
            }
        }
        require(!count);
    }
    updateCheck(p);
    return p;
}

Board play(const Board &before,Move m) {
    Board p=before;
    int c=p.turn,t=to(m),k=p.after(m);
    if (drop(m)) {
        --p.hand[c][k];
        p.key-=geo.stockKey[c][k];
    } else {
        int f=from(m),v=p.sq[t];
        toggle(p,f,p.sq[f]); p.sq[f]=0;
        if (v) {
            toggle(p,t,v);
            ++p.hand[c][v&7];
            p.key+=geo.stockKey[c][v&7];
        }
        if (k==King) p.king[c]=t;
    }
    p.sq[t]=k+c*16;
    toggle(p,t,p.sq[t]);
    p.turn^=1; p.key^=1; ++p.ply;
    updateCheck(p);
    return p;
}

void generate(const Board &p,List &out,bool tactical) {
    out.size=0;
    int c=p.turn,opp=1-c,s=p.king[c];
    Mask us=p.team[c],them=p.team[opp],occ=us|them;
    Mask targets=All&~us&~p.pieces[King];
    tactical=tactical&&!p.check;
    if (s!=None) {
        Mask escape=geo.step[King][s]&targets;
        if (tactical) escape&=them;
        while (escape) {
            int t=pop(escape);
            if (!attackers(p,t,opp,occ^bit(s))) out.add(pack(s,t));
        }
    }
    if (p.check) {
        if (p.check&(p.check-1)) return;
        targets&=p.check|geo.between[s][low(p.check)];
    }
    // 射線上の味方の遮蔽駒をいったん除き、露出する走り駒だけを調べる。
    Mask pinned=0;
    Mask sliders=((cross(s,them)&p.rooks())|(diagonal(s,them)&p.bishops())|
                  ((c?line<1>(s,them):line<0>(s,them))&p.pieces[Lance]))&them;
    while (sliders) {
        Mask gap=geo.between[s][pop(sliders)]&us;
        if (!(gap&(gap-1))) pinned|=gap;
    }
    Mask pieces=us&~p.pieces[King];
    while (pieces) {
        int f=pop(pieces),code=p.sq[f],k=kind(code);
        Mask dest=reach(code,f,occ)&targets;
        if (pinned&bit(f)) {
            // 玉と同じ射線上への移動だけを残す。
            for (int d=0;d<8;d++) if (geo.ray[d][s]&bit(f)) {dest&=geo.ray[d][s]; break;}
        }
        if (k<=Rook) {
            Mask pro=dest&((geo.zone[c]&bit(f))?All:geo.zone[c]);
            while (pro) out.add(pack(f,pop(pro))|Plus);
            dest&=geo.live[c][k];
        }
        if (tactical) dest&=them;
        while (dest) out.add(pack(f,pop(dest)));
    }
    if (tactical) return;
    for (int k=1;k<=Gold;++k) if (p.hand[c][k]) {
        Mask open=targets&~occ&geo.live[c][k];
        if (k==Pawn) {
            Mask pawns=p.pieces[Pawn]&us;
            while (pawns) open&=~geo.file[pop(pawns)/9];
            Mask head=open&geo.step[16*opp+Pawn][p.king[opp]];
            if (head) {
                List replies;
                generate(play(p,pack(80+k,low(head))),replies);
                if (!replies.size) open^=head;
            }
        }
        while (open) out.add(pack(80+k,pop(open)));
    }
}

static std::string square(int s) {return {char('1'+s/9),char('a'+s%9)};}
std::string notation(Move m) {
    if (!m) return "resign";
    std::string str=drop(m)?std::string{symbols[drop(m)],'*'}:square(from(m));
    str+=square(to(m));
    if (promote(m)) str+='+';
    return str;
}

Move findMove(const Board &p,const std::string &text) {
    List l;
    generate(p,l);
    for (Move m:l) if (notation(m)==text) return m;
    return 0;
}

bool declaration(const Board &p) {
    int c=p.turn;
    if (p.check||p.king[c]==None||rankOf(c,p.king[c])>=3) return false;
    Mask camp=geo.zone[c]&p.team[c]&~p.pieces[King];
    int n=amount(camp);
    if (n<10) return false;
    n+=4*amount(camp&(p.rooks()|p.bishops()));
    for (int k=1;k<=Gold;++k) n+=p.hand[c][k]*(k==Bishop||k==Rook?5:1);
    return n>=28-c;
}
}
