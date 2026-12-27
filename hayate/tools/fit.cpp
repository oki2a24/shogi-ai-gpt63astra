#include "evaluate.h"
#include "features.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>
#include <random>
#include <sstream>
using namespace hayate;
using namespace hayate::learn;

constexpr double Scale=1200;
double prob(double v){return 1./(1.+std::exp(-v/Scale));}
double loss(double v,double target){
    double z=v/Scale;
    return std::log1p(std::exp(z))-target*z;
}

/// 一局面の特徴を連続領域にまとめ、評価用の局面と分離する。
struct Sample {
    unsigned index;
    int length,base;
    float target,result;
};
std::vector<Sample> training,validation;
std::vector<int16_t> ids;
using Params=std::array<double,Dim>;
double estimate(const Sample& s,const Params& w){
    double v=s.base;
    auto a=ids.data()+s.index;
    for(int i=0;i<s.length;i++){
        int j=a[i];
        v+=j<0?-w[-j]:w[j];
    }
    return v;
}
void read(std::istream& in){
    int game,ply,score,out;
    std::string sf;
    while(in>>game>>ply>>score>>out&&std::getline(in,sf)){
        if(std::abs(score)>=4000)continue;
        Position p;
        if(!parse(p,sf))std::abort();
        Sample s{};
        s.index=ids.size();
        s.base=evaluateBase(p)*(p.turn?-1:1);
        s.result=(1+out)/2.;
        // 深さの浅い探索の評価と最終勝敗を混合し、対局番号の末尾が9なら学習に使わない。
        s.target=.62*prob(score)+.38*s.result;
        features(p,[&](int j,int sign){ids.push_back(sign*j);});
        s.length=int(ids.size()-s.index);
        (game%10==9?validation:training).push_back(s);
    }
}
void measure(const Params& w,int epoch){
    double base=0,now=0,sq=0;
    for(const auto& s:validation){
        double v=estimate(s,w);
        base+=loss(s.base,s.result);
        now+=loss(v,s.result);
        sq+=loss(v,s.target);
    }
    std::cerr<<epoch<<" base "<<base/validation.size()<<" now "<<now/validation.size()<<" mixed "<<sq/validation.size()<<" tempo "<<w[Tempo]<<"\n";
}
int main(int argc,char** argv){
    ids.reserve(160000000);
    for(int i=1;i<argc;i++){
        std::ifstream file(argv[i]);
        if(!file){std::cerr<<argv[i]<<" を開けません\n";return 1;}
        read(file);
    }
    std::cerr<<training.size()<<" train "<<validation.size()<<" test "<<ids.size()<<" features\n";
    if(training.empty()||validation.empty())return 1;
    Params w{},memory{},grad{},avg{};
    std::mt19937 rng(27);
    int batch=1024;
    measure(w,0);
    // ミニバッチAdaGrad。最終4周の重みを平均して整数化する。
    for(int e=1;e<=12;e++){
        std::shuffle(training.begin(),training.end(),rng);
        int k=0;
        for(const auto& s:training){
            double diff=s.target-prob(estimate(s,w));
            for(int i=0;i<s.length;i++){
                int j=ids[s.index+i];
                grad[std::abs(j)]+=j<0?-diff:diff;
            }
            if(++k==batch){
                for(int j=0;j<Dim;j++){
                    double g=grad[j]-(j<Attack?.003:.0005)*w[j];
                    memory[j]+=(g*g);
                    w[j]+=10*g/std::sqrt(memory[j]+10);
                    grad[j]=0;
                }
                k=0;
            }
        }
        measure(w,e);
        if(e>8)for(int j=0;j<Dim;j++)avg[j]+=w[j]/4;
    }
    for(auto& v:avg)v=std::round(v);
    measure(avg,13);
    std::cout<<"#pragma once\n#include <cstdint>\n// tools/fit.cpp で出力。自己対局と学習条件は README.md を参照。\nnamespace hayate::learn {\nconstexpr int16_t weights[]={\n";
    for(int i=0;i<Dim;i++)std::cout<<int(avg[i])<<","<<((i%15==14)?"\n":"");
    std::cout<<"\n};\n}\n";
}
