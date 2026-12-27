/// 平手と疾風の自己対局から採った局面群で通常探索の速度と読み筋を計測する。
#include "search.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <charconv>
#include <cstring>

using namespace hayate;
constexpr std::string_view positions[]={
    Start,
    "lr1g3nl/2skgs3/ppnppp1pp/6pb1/2p6/P3PBP2/1PPP1PN1P/2S1GKSR1/LN3G2L b p 1",
    "ln1g2bn1/1rskgs3/1pp1ppp2/p2p3p1/7Nl/P1PB3Pp/1PNPPPPR1/2SK1S3/L2G1G2L b P 1",
    "lns2g2l/3gk1s2/p1ppppnp1/6p1p/9/2r1B1P2/P1NPPPNPP/2S1KS1R1/LP1G1G2L b b2p 1",
    "ln3g2l/2sgk1s2/p2pppnp1/2pb4p/9/4B1+r2/P1NGPPNPP/2SK1SPR1/L2G4L b P4p 1",
    "3gkg2l/2s4s1/2ppppnpp/1r4p2/p8/3+R5/PP3PPPP/+p1S2G3/3G1KSNL b BN2Pbn2lp 1",
    "3gkg2l/+P1s4s1/1l+bpp1npp/2p1b1p2/3P2s2/1PP5+R/+ppN2PPPP/2G2GK2/6SNL b Rnl2p 1",
    "3g1g2l/+r1s2k1s1/3pp1npp/1Bp3p1L/1P1PG1s2/2P5l/5PPPP/2+n3K2/6SNL b BGPrn4p 1"
};

int main(int argc,char** argv){
    Search engine(64);
    Budget b;
    b.nodes=200000;
    if(argc==2){
        auto end=argv[1]+std::strlen(argv[1]);
        auto n=std::from_chars(argv[1],end,b.nodes);
        if(n.ptr!=end||n.ec!=std::errc()||!b.nodes)return 1;
    }
    double seconds=0;
    uint64_t total=0;
    int index=0;
    for(auto s:positions){
        Position p;
        if(!parse(p,s))return 2;
        engine.reset();
        auto begin=Time::now();
        auto result=engine.think(p,{},b,false);
        double time=std::chrono::duration<double>(Time::now()-begin).count();
        if(!result.best())return 3;
        for(auto m:result.pv){
            if(findMove(p,name(m))!=m)return 4;
            play(p,m);
        }
        total+=result.nodes;
        seconds+=time;
        std::cout<<++index<<" "<<result.nodes<<" "<<result.depth<<" "<<result.score<<" "
            <<name(result.best())<<" "<<int(result.nodes/std::max(1e-9,time))<<" nps\n";
    }
    std::cout<<"total "<<total<<" nodes "<<std::fixed<<std::setprecision(3)<<seconds<<" s "
             <<int(total/std::max(1e-9,seconds))<<" nps\n";
}
