#include "core.h"
#include <algorithm>
#include <iostream>

using namespace minamo;
namespace {
/// 固定した探索の深さと開始局面。Minamoの自己対局から序中終盤を4局面ずつ採った。
struct Sample { int depth; const char* sfen; };

constexpr Sample samples[]={
    {10,"ln3gs1l/1r1sgk3/1pppppnpp/p4Bp2/9/2P5P/PP1PPPPP1/2SKGS1R1/LN1G3NL w B 16"},
    {8,"lg2kg3/2s6/p2ppp+Rpp/9/1p7/9/PP1PPPPPP/1S4G2/LN1GK3+b w 2SN2L2Prb2np 42"},
    {7,"kn1gb4/6+R2/p3p1s2/l1Bp3g1/6ppp/9/PPSPNP2P/1G1KGS1L1/r6NL w L5Psn2p 108"},
    {10,"ln1g1g2l/3s1k1s1/p1ppppnpp/1r7/1p7/2P1B2P1/PPSPPPP1P/3K3R1/LN1G1GSNL b Pb 19"},
    {8,"+R1sgk2nl/6g2/p1pppps1p/9/9/9/PP1PPPNLP/2+l6/1+bS1K1G1L b RBNPgsn5p 45"},
    {7,"l+R5+Rl/9/p1p1ppg1p/3p1n1p1/3P1Bpk1/2P4N1/PP2P1P1P/1SG1+s4/L1K4+bL b NP2g2sn2p 117"},
    {10,"ln1g3nl/1r1sksg2/p1pp1p1pp/4pbp2/9/1PPPP4/P1NS1PPPP/1BGKGS1R1/L6NL w P 22"},
    {8,"l3r3l/3sgkg2/nppp1pn2/p5s1p/2P1p1p2/P2P1P2P/NPSBP1P2/3KGS1R1/L2G3NL w Pbp 48"},
    {7,"lr6l/k1n+S5/ppn2+P3/2pp2p1p/9/PL1P2P1P/2g1P3+s/+b2sG1S2/L4K3 b BGN3Prgn3p 127"},
    {10,"ln1g1g1nl/2sk1s3/pppp2bpp/4rpp2/7P1/2PB2PR1/PPNP+pPN1P/2SKGS3/L2G4L b p 25"},
    {8,"1R3g2l/3sg1ks1/2ppppnp1/4l1pb1/1p1S4p/2PP1NP2/+lPNGPPNPP/+r2B1KS2/5G2L b 2P 51"},
    {7,"ln4rnl/2Rsk2s1/p1bpp1gpp/5pp2/1p2P4/3P+B2P1/P4PS1P/1+p2G1K2/L4G1NL w GSN2Pp 84"},
};
}

int main() {
    // why: 同じ局面と深さで探索量と所要時間を測り、読み筋に非合法手が混じる変更を検出する。
    hashSize(64);
    uint64_t total=0;
    double time=0;
    for (auto sample:samples) {
        State s;
        if (!load(sample.sfen,s)) return 1;
        newGame();
        Limits limits;
        limits.depth=sample.depth;
        auto begin=Clock::now();
        Analysis a=search(s,{},limits,false);
        double seconds=std::chrono::duration<double>(Clock::now()-begin).count();
        if (a.pv.empty() || a.pv[0]!=a.best) return 1;
        for (Move m:a.pv) {
            List list;
            legal(s,list);
            if (std::find(list.begin(),list.end(),m)==list.end()) return 1;
            apply(s,m);
        }
        total+=a.nodes;
        time+=seconds;
        std::cout<<"depth "<<a.depth<<" nodes "<<a.nodes<<" ms "<<seconds*1000
                 <<" score "<<a.score<<" best "<<notation(a.best)<<'\n';
    }
    std::cout<<"total "<<total<<" nodes "<<time*1000<<" ms "<<uint64_t(total/time)<<" nps\n";
}
