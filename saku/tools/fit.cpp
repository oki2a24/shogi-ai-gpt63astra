#include "value.hpp"
#include <cmath>
#include <random>
#include <numeric>
#include <fstream>
#include <iomanip>
using namespace sa;
/// 局面ごとの符号付き特徴を一続きに格納し、範囲だけを保存する。
struct Observation {
    int start,finish,anchor;
    float actual,guess,target;
    int player,ply;
};
std::vector<Observation> train,valid;
std::vector<int16_t> features;
using Weights=std::array<float,width>;
constexpr float unit=1110;
float sigmoid(float x){return 1/(1+std::exp(-x/unit));}

void read(float winPart,float smooth,float early){
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream row(line);
        int id,winner;
        if(!(row>>id>>winner)||abs(winner)>1)throw std::invalid_argument("教師の形式");
        auto& set=id%10?train:valid;
        size_t head=set.size();
        Board b=load(flat);
        int turn=0;
        for(std::string word;row>>word;turn++){
            auto cut=word.find('/');
            auto m=lookup(b,word.substr(0,cut));
            if(!m||cut==std::string::npos)throw std::invalid_argument(word);
            int cp=std::stoi(word.substr(cut+1));
            if(cp!=32000){
                Row trace;
                trace.index.reserve(256);
                evaluate(b,&trace);
                int left=int(features.size());
                features.insert(features.end(),trace.index.begin(),trace.index.end());
                float outcome=.5f+.5f*(b.turn?-winner:winner);
                set.push_back({left,int(features.size()),trace.offset,outcome,sigmoid(cp),0,b.turn,turn});
            }
            b=moved(b,m);
        }
        float ahead=(winner+1)/2.f;
        for(size_t i=set.size();i>head;){
            auto& x=set[--i];
            float later=x.player?1-ahead:ahead;
            float probability=x.guess+smooth*(later-x.guess);
            // 序盤では最終結果と距離があるため、探索評価を重くできるようにする。
            float fraction=std::clamp((x.ply-24)/54.f,0.f,1.f);
            float portion=early+(winPart-early)*fraction;
            x.target=probability+portion*(x.actual-probability);
            ahead+=0.195f*((x.player?1-x.guess:x.guess)-ahead);
        }
    }
}
float raw(const Observation& ex,const Weights& w){
    float x=ex.anchor;
    for(int j=ex.start;j<ex.finish;j++){
        int key=features[j];
        x+=key<0?-w[-key]:w[key];
    }
    return x;
}
void report(int tag,const Weights& w){
    double loss[6]{};
    int counts[6]{};
    for(auto& ex:valid){
        double z=raw(ex,w)/unit;
        double cross=std::log1p(std::exp(z))-ex.actual*z;
        for(int group:{0,1+ex.player,ex.ply<40?3:ex.ply<90?4:5}){
            loss[group]+=cross;counts[group]++;
        }
    }
    std::cerr<<std::fixed<<std::setprecision(7)<<tag;
    for(int i=0;i<6;i++)std::cerr<<" "<<loss[i]/std::max(1,counts[i]);
    std::cerr<<"\n";
}
int main(int argc,char** argv){
    if(argc<4)return 1;
    initBoard();initValue();
    int loops=std::stoi(argv[1]);
    float result=std::stof(argv[2]);
    read(result,std::stof(argv[3]),loops&&argc>4?std::stof(argv[4]):result);
    if(valid.empty()||(loops&&train.empty()))return 1;
    std::cerr<<"訓練 "<<train.size()<<" 検証 "<<valid.size()<<" / 全体 先手 後手 40手未満 40〜89手 90手以降\n";
    Weights w{},sum{},grad{},avg{};
    report(0,w);
    if(loops==0){
        for(int i=4;i<argc;i++){
            std::ifstream stream(argv[i]);
            char sep;
            for(float& v:w)if(!(stream>>v>>sep)||sep!=','||std::abs(v)>32000)return 2;
            report(3-i,w);
        }
        return 0;
    }
    sum.fill(640);
    std::mt19937 rng(910055);
    std::vector<size_t> order((train.size()+5)/6);
    std::iota(order.begin(),order.end(),size_t(0));
    int samples=0;
    for(int epoch=1;epoch<=loops;epoch++){
        std::shuffle(order.begin(),order.end(),rng);
        for(size_t block=0;block<order.size();block+=160){
            for(size_t i=block;i<std::min(block+160,order.size());i++){
                size_t start=6*order[i];
                for(size_t n=start;n<std::min(start+6,train.size());n++){
                    auto& ex=train[n];
                    float residual=ex.target-sigmoid(raw(ex,w));
                    for(int j=ex.start;j<ex.finish;j++){
                        int k=features[j];
                        grad[abs(k)]+=k>0?residual:-residual;
                    }
                }
            }
            for(int k=1;k<width;k++){
                float slope=grad[k]-.00067f*w[k];
                sum[k]+=slope*slope;
                w[k]+=6.5f*slope/std::sqrt(sum[k]);
                grad[k]=0;
            }
        }
        report(epoch,w);
        if(loops-epoch<4){
            for(int k=0;k<width;k++)avg[k]+=w[k];
            ++samples;
        }
    }
    for(int k=0;k<width;k++){
        w[k]=std::round(avg[k]/samples);
        std::cout<<int(w[k])<<",";
        if(k%20==19)std::cout<<"\n";
    }
    report(-1,w);
}
