#include "rating.hpp"
#include <random>
#include <cmath>
#include <numeric>
#include <iomanip>
#include <fstream>
using namespace mio;

/// 学習用の入力は先手視点の結果を各着手の手番に直して保持する。
struct Row{
    int offset,len,base;
    float outcome,now,target;
};
std::vector<int16_t> columns;
std::vector<Row> train,valid;
float logistic(float v){return 1.f/(1.f+std::exp(-v/1050.f));}
void load(float ratio){
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream in(line);
        int id,result,ply=0;
        if(!(in>>id>>result))throw std::invalid_argument("局番号");
        auto& rows=id%10==9?valid:train;
        size_t first=rows.size();
        Pos p=parse(initial);
        for(std::string token;in>>token;){
            size_t sep=token.find(':');
            int score=std::stoi(token.substr(sep+1));
            Move m=readMove(p,token.substr(0,sep));
            if(!m)throw std::invalid_argument(token);
            if(score!=32000){
                Trace t;t.list.reserve(250);rate(p,&t);
                float label=(1.f+(p.turn?-result:result))/2;
                rows.push_back({int(columns.size()),int(t.list.size()),t.base,label,logistic(score),float(ply%2)});
                columns.insert(columns.end(),t.list.begin(),t.list.end());
            }
            p=next(p,m);ply++;
        }
        float future=(1.f+result)/2;
        for(size_t i=rows.size();i-->first;){
            auto& r=rows[i];
            bool white=r.target;
            float y=white?1-future:future;
            r.target=ratio*r.outcome+(1-ratio)*(0.57f*r.now+0.43f*y);
            future=0.84f*future+0.16f*(white?1-r.now:r.now);
        }
    }
}
using Weights=std::array<float,fields>;
inline float dot(const Row& r,const Weights& w){
    float a=r.base;
    for(int j=r.offset;j<r.offset+r.len;j++){
        int k=columns[j];a+=k<0?-w[-k]:w[k];
    }
    return a;
}
void test(int epoch,const Weights& w){
    double loss=0;
    for(auto& r:valid){
        double x=dot(r,w)/1050;
        loss+=std::log1p(std::exp(x))-x*r.outcome;
    }
    std::cerr<<epoch<<" "<<std::fixed<<std::setprecision(7)<<loss/valid.size()<<"\n";
}
int main(int argc,char** argv){
    if(argc<3)return 1;
    init();prepare();
    int rounds=std::stoi(argv[1]);
    load(std::stof(argv[2]));
    std::cerr<<"学習 "<<train.size()<<" 検証 "<<valid.size()<<"\n";
    if(valid.empty()||(rounds&&train.empty()))return 1;
    Weights w{},sum{},grad{},acc{};
    test(0,w);
    if(!rounds){
        for(int k=1;k<fields;k++)w[k]=weight[k];
        if(argc==3)test(-1,w);
        for(int i=3;i<argc;i++){
            std::ifstream file(argv[i]);
            char comma;
            for(auto& x:w)if(!(file>>x>>comma)||comma!=','||std::abs(x)>32767)return 1;
            test(2-i,w);
        }
        return 0;
    }
    std::mt19937 rng(71531);
    std::vector<size_t> chunks((train.size()+11)/12);
    std::iota(chunks.begin(),chunks.end(),0);
    int kept=0;
    acc.fill(1024.f);
    for(int it=1;it<=rounds;it++){
        std::shuffle(chunks.begin(),chunks.end(),rng);
        for(size_t n=0;n<chunks.size();n+=64){
            for(size_t j=n;j<std::min(n+64,chunks.size());j++){
                size_t a=chunks[j]*12;
                for(size_t i=a;i<std::min(a+12,train.size());i++){
                    auto& r=train[i];
                    float g=r.target-logistic(dot(r,w));
                    for(int t=r.offset;t<r.offset+r.len;t++){
                        int k=columns[t];grad[abs(k)]+=k>0?g:-g;
                    }
                }
            }
            for(int k=1;k<fields;k++){
                float g=grad[k]-0.00055f*w[k];grad[k]=0;
                acc[k]+=g*g;
                w[k]+=6.2f*g/std::sqrt(acc[k]);
            }
        }
        test(it,w);
        if(it>rounds-4){
            for(int k=1;k<fields;k++)sum[k]+=w[k];
            kept++;
        }
    }
    for(int i=0;i<fields;i++){
        w[i]=std::round(sum[i]/kept);
        std::cout<<int(w[i])<<","<<(i%25==24?"\n":"");
    }
    test(-1,w);
}
