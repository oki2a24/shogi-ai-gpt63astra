#include "features.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>

using namespace dawn;
namespace {
using Model=std::array<double,FeatureCount>;
constexpr double Scale=1050;

/// 特徴番号は連続領域への参照だけを保存してシャッフルの転送量を減らす。
struct Example {
    uint32_t offset;
    int count;
    int score;
    float target,outcome;
};

double sigmoid(double x) {return 1/(1+std::exp(-x/Scale));}
std::vector<int16_t> indices;
std::vector<Example> train,validation;

void append(const Board &b,int id,int outcome,int score) {
    if (score==30000||b.check) return;
    int sign=b.turn?-1:1;
    double win=(sign*outcome+1)*0.5;
    double target=0.55*sigmoid(sign*score)+0.45*win;
    std::vector<int16_t> keys;
    keys.reserve(200);
    int base=extract(b,keys);
    auto &samples=id%10==9?validation:train;
    if (indices.size()>UINT32_MAX-keys.size()) throw std::length_error("特徴数");
    samples.push_back({uint32_t(indices.size()),int(keys.size()),base,float(target),float(win)});
    indices.insert(indices.end(),keys.begin(),keys.end());
}

bool load() {
    std::string line;
    int last=-1;
    while (std::getline(std::cin,line)) {
        std::istringstream row(line);
        int id,outcome;
        if (!(row>>id>>outcome)||id<=last||outcome< -1||outcome>1) return false;
        last=id;
        Board b=read(Start);
        std::string item;
        while (row>>item) {
            auto sep=item.find(',');
            if (sep==std::string::npos) return false;
            Move m=findMove(b,item.substr(0,sep));
            if (!m) return false;
            int score=0;
            std::istringstream label(item.substr(sep+1));
            if (!(label>>score)||!label.eof()||score< -30000||score>30000) return false;
            append(b,id,outcome,score);
            b=play(b,m);
        }
    }
    return !train.empty()&&!validation.empty();
}

double predict(const Example &e,const Model &w) {
    double score=e.score;
    const int16_t *x=&indices[e.offset];
    for (int j=0;j<e.count;j++) score+=x[j]>0?w[x[j]]:-w[-x[j]];
    return sigmoid(score);
}

void validate(int pass,const Model &w) {
    double loss=0,teacher=0,correct=0;
    for (auto &e:validation) {
        double p=std::clamp(predict(e,w),1.e-10,1-1.e-10);
        auto cross=[&](double t){return -t*std::log(p)-(1-t)*std::log(1-p);};
        loss+=cross(e.outcome);
        teacher+=cross(e.target);
        correct+=e.outcome==0.5||p==0.5?0.5:double((p>0.5)==(e.outcome>0.5));
    }
    double n=validation.size();
    std::cerr<<pass<<" "<<loss/n<<" "<<teacher/n<<" "<<correct/n<<"\n";
}

Model fit(int epochs) {
    Model w{},acc{},average{};
    std::mt19937 rng(36192);
    constexpr size_t batch=1024,block=16;
    std::vector<size_t> order((train.size()+block-1)/block);
    std::iota(order.begin(),order.end(),0);
    int keep=std::min(epochs,4);
    validate(0,w);
    for (int pass=1;pass<=epochs;pass++) {
        std::shuffle(order.begin(),order.end(),rng);
        for (size_t i=0;i<order.size();i+=batch/block) {
            Model g{};
            for (size_t j=i;j<std::min(order.size(),i+batch/block);j++) {
                size_t start=order[j]*block;
                for (size_t t=start;t<std::min(start+block,train.size());t++) {
                    auto &e=train[t];
                    double error=e.target-predict(e,w);
                    auto *keys=&indices[e.offset];
                    for (int k=0;k<e.count;k++) {
                        int f=keys[k];
                        g[std::abs(f)]+=f>0?error:-error;
                    }
                }
            }
            for (int k=1;k<FeatureCount;k++) {
                double grad=g[k]-0.00025*w[k];
                acc[k]+=grad*grad;
                w[k]=std::clamp(w[k]+4.0*grad/std::sqrt(16+acc[k]),-300.,300.);
            }
        }
        if (pass>epochs-keep) for (int k=1;k<FeatureCount;++k) average[k]+=w[k]/keep;
        validate(pass,w);
    }
    for (auto &weight:average) weight=std::round(weight);
    validate(-1,average);
    return average;
}
}

/// 初期版の自己対局を再生し、検証用対局には適合させずに整数係数を出力する。
int main(int argc,char **argv) {
    int epochs=argc==2?std::stoi(argv[1]):12;
    if (epochs<1||epochs>200||!load()) return 1;
    std::cerr<<"学習 "<<train.size()<<" 検証 "<<validation.size()<<"\n";
    std::cerr<<"周 勝敗対数損失 教師対数損失 一致率\n";
    auto w=fit(epochs);
    for (int i=0;i<FeatureCount;++i) std::cout<<int(w[i])<<","<<((i%16==15)?"\n":"");
    return !std::cout;
}
