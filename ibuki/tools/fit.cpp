#include "learn.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>

using namespace ibuki;
namespace {
using Model=std::array<double,Features>;
/// 全特徴を連続領域に置き、学習時の局面ごとのメモリ確保を避ける。
struct Row{
    unsigned begin,end;
    int base;
    float target,result;
};
std::vector<Row> train,test;
std::vector<int16_t> terms;
double sigmoid(double cp){return 1/(1+std::exp(-cp/1050));}
double predict(const Row& row,const Model& coeff){
    double v=row.base;
    for(unsigned i=row.begin;i<row.end;i++){
        int t=terms[i];
        v+=t>0?coeff[t]:-coeff[-t];
    }
    return sigmoid(v);
}
void report(int epoch,const Model& coeff){
    double loss=0,correct=0;
    for(auto& row:test){
        double p=std::clamp(predict(row,coeff),1e-9,1-1e-9);
        loss-=row.result*std::log(p)+(1-row.result)*std::log(1-p);
        correct+=p==0.5?0.5:p>0.5?row.result:1-row.result;
    }
    std::cerr<<epoch<<" 損失 "<<loss/test.size()<<" 一致率 "<<correct/test.size()<<'\n';
}
// 個数が1だけ異なる係数の間で差の一部を移す。区間の外とは混ぜない。
void smooth(Model& coeff){
    auto blend=[&](int start,int last){
        double previous=0;
        for(int i=start;i<start+last;i++){
            double next=0.13*(coeff[i+1]-coeff[i]);
            coeff[i]+=next-previous;
            previous=next;
        }
        coeff[start+last]-=previous;
    };
    for(int i=7300;i<=7800;i+=100) blend(i,i==7800?27:81);
    for(int i=7900;i<=8050;i+=50) blend(i,39);
    for(int stage=0;stage<4;stage++){
        int off=5400+240*stage;
        for(int i=0;i<50;i+=10) blend(off+i,8);
        for(int i=50;i<=200;i+=30) blend(off+i,24);
    }
    for(int i=8100;i<8676;i+=9) blend(i,8);
}
void load(double fraction){
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream in(line);
        int n,outcome;
        if(!(in>>n>>outcome)||std::abs(outcome)>1) throw std::invalid_argument("対局形式");
        Board b=parse(start);
        std::string field;
        while(in>>field){
            auto sep=field.find(':');
            auto m=find(b,field.substr(0,sep));
            if(!m||sep==std::string::npos) throw std::invalid_argument("着手");
            int cp=std::stoi(field.substr(sep+1));
            if(std::abs(cp)<4300){
                float win=0.5f+0.5f*outcome*(1-2*b.turn);
                float label=fraction*win+(1-fraction)*sigmoid(cp);
                Sample data=features(b);
                unsigned off=unsigned(terms.size());
                terms.insert(terms.end(),data.terms.begin(),data.terms.end());
                (n%10==9?test:train).push_back({off,unsigned(terms.size()),data.base,label,win});
            }
            b=play(b,m);
        }
    }
}
}
int main(int argc,char** argv){
    int epochs=argc>=2?std::stoi(argv[1]):12;
    double ratio=argc>=3?std::stod(argv[2]):0.56;
    bool smoothing=argc>3&&std::stoi(argv[3]);
    if(epochs<1||ratio<0||ratio>1) return 2;
    load(ratio);
    if(train.empty()||test.empty()) return 2;
    std::cerr<<"学習 "<<train.size()<<" 検証 "<<test.size()<<" 勝敗比率 "<<ratio<<'\n';
    Model coeff{},sum{},avg{},grad{};
    std::mt19937 rng(482131);
    std::vector<unsigned> groups((train.size()+15)/16);
    std::iota(groups.begin(),groups.end(),0);
    report(0,coeff);
    for(int epoch=1;epoch<=epochs;epoch++){
        std::shuffle(groups.begin(),groups.end(),rng);
        for(unsigned first=0;first<groups.size();first+=64){
            grad.fill(0);
            for(unsigned j=first;j<std::min(first+64,unsigned(groups.size()));j++){
                unsigned i=groups[j]*16;
                unsigned end=std::min(i+16,unsigned(train.size()));
                for(;i<end;i++){
                    auto& row=train[i];
                    double delta=row.target-predict(row,coeff);
                    for(unsigned x=row.begin;x<row.end;x++){
                        int t=terms[x];
                        grad[std::abs(t)]+=(t>0?delta:-delta);
                    }
                }
            }
            for(int i=1;i<Features;i++){
                double g=grad[i]-0.0009*coeff[i];
                sum[i]+=g*g;
                coeff[i]+=17*g/std::sqrt(64+sum[i]);
            }
            if(smoothing) smooth(coeff);
        }
        if(epoch>epochs-4)
            for(int i=1;i<Features;i++) avg[i]+=coeff[i]/std::min(epochs,4);
        report(epoch,coeff);
    }
    for(int i=0;i<Features;i++){
        avg[i]=std::round(avg[i]);
        std::cout<<int(avg[i])<<','<<((i%24==23)?"\n":"");
    }
    report(-1,avg);
}
