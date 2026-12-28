#include "eval.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <random>
#include <iomanip>
#include <array>
#include <charconv>
#include <vector>
#include <stdexcept>
#include <unordered_set>
using namespace nagi;
namespace {
using Row=std::array<float,dimensions>;
/// 係数は疎な添字配列の区間として共有し対局別に学習・検証を分ける。
struct Sample {
    size_t pos;
    int len,base,sign;
    float result,teacher;
};
std::vector<int16_t> labels;
std::vector<Sample> fit,valid;
float prob(float v){return 1.f/(1.f+std::exp(-v/1050.f));}
Move decode(const Board& b,std::string_view word){
    auto square=[](auto w){return ('9'-w[0])+9*(w[1]-'a');};
    if(word.size()<4||word.size()>5) throw std::runtime_error("着手長");
    int x=word[1]=='*'?81+int(std::string_view(glyph).find(word[0])):square(word);
    Move m=move(x,square(word.substr(2)))|(word.size()>4?Plus:0);
    Moves a;
    generate(b,a);
    if(std::find(a.m,a.m+a.n,m)==a.m+a.n||usi(m)!=word) throw std::runtime_error("着手");
    return m;
}
void read(float resultWeight){
    std::unordered_set<int> ids;
    for(std::string line;getline(std::cin,line);){
        std::istringstream stream(line);
        int id,result;
        if(!(stream>>id>>result)||!ids.insert(id).second||result<-1||result>1)
            throw std::runtime_error("局番号または勝敗");
        Board b=parse(initial);
        std::vector<Sample> temp;
        for(std::string w;stream>>w;){
            auto split=w.find(':');
            if(split==std::string::npos) throw std::runtime_error("得点欠落");
            int score=std::stoi(w.substr(split+1));
            Move m=decode(b,std::string_view(w).substr(0,split));
            if(score!=32000){
                Features f;
                int raw=extract(b,f);
                int sign=b.turn?-1:1;
                temp.push_back({labels.size(),f.n,raw,sign,(result*sign+1)*.5f,sign*(prob(score)-.5f)});
                labels.insert(labels.end(),f.ids,f.ids+f.n);
            }
            play(b,m);
        }
        if(temp.empty()) continue;
        float future=temp.back().teacher;
        for(auto i=temp.rbegin();i!=temp.rend();++i){
            future=.18f*i->teacher+.82f*future;
            float blended= .5f+i->sign*(.6f*i->teacher+.4f*future);
            i->teacher=resultWeight*i->result+(1-resultWeight)*blended;
        }
        auto& rows=id%10==9?valid:fit;
        rows.insert(rows.end(),temp.begin(),temp.end());
    }
    std::cerr<<"局数 "<<ids.size()<<" 学習 "<<fit.size()<<" 検証 "<<valid.size()<<'\n';
    if(valid.empty()) throw std::runtime_error("検証局面なし");
}
float predict(const Sample& row,const Row& w){
    float score=row.base;
    auto p=labels.data()+row.pos;
    for(int j=0;j<row.len;j++){
        int k=p[j];
        score+=k>0?w[k]:-w[-k];
    }
    return score;
}
void stats(int epoch,const Row& w){
    double loss=0,ok=0;
    for(auto& r:valid){
        double v=predict(r,w)/1050.;
        loss+=std::log1p(std::exp(v))-r.result*v;
        ok+=(v>0)==(r.result>.5f);
    }
    std::cerr<<epoch<<' '<<std::fixed<<std::setprecision(7)<<loss/valid.size()<<' '<<ok/valid.size()<<'\n';
}
}
int main(int argc,char** argv){
    if(argc<3) return 1;
    int epochs=std::stoi(argv[1]);
    float ratio=std::stof(argv[2]);
    if(epochs<0||epochs>100||ratio<0||ratio>1) return 2;
    read(ratio);
    Row w{},sum{},g{},h{};
    stats(0,w);
    if(!epochs){
        for(int i=3;i<argc;i++){
            std::ifstream file(argv[i]);
            for(float& v:w){char c;if(!(file>>v>>c)||c!=',') return 2;}
            std::cerr<<argv[i]<<" ";
            stats(-1,w);
        }
        return 0;
    }
    if(fit.empty()) return 3;
    std::mt19937 rng(773);
    std::vector<size_t> order;
    for(size_t i=0;i<fit.size();i+=12) order.push_back(i);
    int avg=std::min(4,epochs);
    for(int epoch=1;epoch<=epochs;epoch++){
        std::shuffle(order.begin(),order.end(),rng);
        for(size_t i=0;i<order.size();i+=80){
            g.fill(0);
            for(size_t j=i;j<std::min(i+80,order.size());j++){
                auto start=order[j];
                for(size_t p=start;p<std::min(start+12,fit.size());p++){
                    auto& r=fit[p];
                    float err=r.teacher-prob(predict(r,w));
                    auto a=labels.data()+r.pos;
                    for(int t=0;t<r.len;t++){
                        int id=a[t];
                        g[std::abs(id)]+=id<0?-err:err;
                    }
                }
            }
            for(int k=1;k<dimensions;k++) if(g[k]){
                float delta=g[k]-.00042f*w[k];
                h[k]+=delta*delta;
                w[k]+=5.5f*delta/std::sqrt(h[k]+2);
            }
        }
        if(epoch>epochs-avg) for(int k=0;k<dimensions;k++) sum[k]+=w[k];
        stats(epoch,w);
    }
    for(int k=0;k<dimensions;k++){
        w[k]=std::clamp(std::round(sum[k]/avg),-512.f,512.f);
        std::cout<<int(w[k])<<',';
        if(k%24==23) std::cout<<'\n';
    }
    stats(-1,w);
}
