#include "learn.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace ibuki;
namespace {
/// 実際に組み込む整数表で対局結果を予測する。
struct Checkpoint{
    std::string name;
    std::array<int,Features> coeff{};
    double total=0,correct=0;
    /// 欠落や余分な要素があるファイルは受け付けない。
    bool read(const std::string& file){
        name=file;
        std::ifstream f(file);
        char comma;
        for(int& x:coeff)
            if(!(f>>x>>comma)||comma!=','||x< -10000||x>10000) return false;
        return !(f>>comma);
    }
    /// 一局面の勝敗対数損失と正解数を加算する。
    void add(const Sample& data,double win){
        int v=data.base;
        for(int index:data.terms) v+=index>0?coeff[index]:-coeff[-index];
        double p=1/(1+std::exp(-std::clamp(v,-24000,24000)/1050.0));
        total-=win*std::log(p)+(1-win)*std::log1p(-p);
        correct+=v==0?0.5:v>0?win:1-win;
    }
};
}
int main(int argc,char** argv){
    if(argc<2) return 1;
    std::vector<Checkpoint> models(argc-1);
    for(int i=1;i<argc;i++) if(!models[i-1].read(argv[i])) return 2;
    std::string line;
    int countRows=0;
    while(std::getline(std::cin,line)){
        std::istringstream in(line);
        int game,result;
        if(!(in>>game>>result)) return 3;
        if(game%10!=9) continue;
        Board b=parse(start);
        for(std::string token;in>>token;){
            auto colon=token.find(':');
            if(colon==std::string::npos) return 3;
            auto m=find(b,token.substr(0,colon));
            if(!m) return 3;
            if(std::abs(std::stoi(token.substr(colon+1)))<4300){
                auto data=features(b);
                for(auto& model:models) model.add(data,0.5+0.5*result*(1-2*b.turn));
                ++countRows;
            }
            b=play(b,m);
        }
    }
    if(!countRows) return 4;
    for(auto& m:models) std::cout<<m.name<<" "<<countRows<<"局面 損失 "<<m.total/countRows
                                 <<" 一致率 "<<m.correct/countRows<<'\n';
}
