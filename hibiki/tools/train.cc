#include "score.h"
#include <fstream>
#include <iomanip>
#include <cmath>
#include <numeric>
#include <random>
using namespace hibiki;

/// 1局面の教師。結果と予測を手番側にそろえ、更新は局単位で分離する。
struct Observation{
    int first,last,base;
    float result,estimate,teacher;
    bool white;
};
using Model=std::array<float,dimension>;
std::vector<Observation> training,validation;
std::vector<int16_t> terms;
constexpr float scale=1130;
float prob(float v){return 1.f/(1.f+std::exp(-v/scale));}
void readExamples(float resultShare,float futureShare){
    for(std::string record;std::getline(std::cin,record);){
        std::istringstream row(record);
        int id,verdict;
        if(!(row>>id>>verdict)||abs(verdict)>1)throw std::invalid_argument("勝敗");
        auto& set=id%10==0?validation:training;
        const size_t begin=set.size();
        State s=decode(start);
        for(std::string pair;row>>pair;){
            auto split=pair.find(':');
            auto m=legalMove(s,pair.substr(0,split));
            if(!m)throw std::invalid_argument(pair);
            int cp=std::stoi(pair.substr(split+1));
            if(cp!=32000){
                Sample x;x.terms.reserve(260);
                score(s,&x);
                int offset=int(terms.size());
                terms.insert(terms.end(),x.terms.begin(),x.terms.end());
                float y=(1+(s.side?-verdict:verdict))*0.5f;
                set.push_back({offset,int(terms.size()),x.fixed,y,prob(cp),0,bool(s.side)});
            }
            s=play(s,m);
        }
        // 有効局面の間に王手が入っても勝率の向きを保つ。
        float next=(verdict+1)*0.5f;
        for(size_t i=set.size();i>begin;){
            auto& x=set[--i];
            float continuation=x.white?1-next:next;
            float target=x.estimate+(continuation-x.estimate)*futureShare;
            x.teacher=target+(x.result-target)*resultShare;
            next+=0.17f*((x.white?1-x.estimate:x.estimate)-next);
        }
    }
}
float predict(const Observation& x,const Model& coeff){
    float value=x.base;
    for(int i=x.first;i<x.last;i++){
        int k=terms[i];
        value+=k>0?coeff[k]:-coeff[-k];
    }
    return value;
}
void measure(int version,const Model& w){
    double sum[2]{};
    int observations[2]{};
    for(const auto& x:validation){
        double z=predict(x,w)/scale;
        sum[x.white]+=std::log1p(std::exp(z))-x.result*z;
        observations[x.white]++;
    }
    std::cerr<<std::fixed<<std::setprecision(7)<<version<<" "<<(sum[0]+sum[1])/validation.size();
    for(int i=0;i<2;i++)std::cerr<<" "<<sum[i]/std::max(1,observations[i]);
    std::cerr<<"\n";
}
int main(int argc,char** argv){
    if(argc<4)return 2;
    setup();prepare();
    int epochs=std::stoi(argv[1]);
    readExamples(std::stof(argv[2]),std::stof(argv[3]));
    std::cerr<<"学習 "<<training.size()<<" 検証 "<<validation.size()<<" / 全体 先手番 後手番\n";
    if(validation.empty()||(epochs&&training.empty()))return 1;
    Model model{},moment{},batch{},tail{};
    measure(0,model);
    if(!epochs){
        for(int a=4;a<argc;a++){
            std::ifstream in(argv[a]);
            char sep;
            for(auto& v:model)if(!(in>>v>>sep)||sep!=','||std::abs(v)>32000)return 2;
            measure(3-a,model);
        }
        return 0;
    }
    std::mt19937 generator(40187);
    constexpr size_t span=8;
    std::vector<size_t> shuffled((training.size()+span-1)/span);
    std::iota(shuffled.begin(),shuffled.end(),0);
    int snapshots=0;
    moment.fill(840);
    for(int pass=1;pass<=epochs;pass++){
        std::shuffle(shuffled.begin(),shuffled.end(),generator);
        for(size_t first=0;first<shuffled.size();first+=120){
            for(size_t j=first;j<std::min(first+120,shuffled.size());j++){
                size_t offset=span*shuffled[j];
                for(size_t p=offset;p<std::min(offset+span,training.size());p++){
                    const auto& x=training[p];
                    float err=x.teacher-prob(predict(x,model));
                    for(int t=x.first;t<x.last;t++){
                        int k=terms[t];
                        batch[abs(k)]+=k>0?err:-err;
                    }
                }
            }
            for(int i=1;i<dimension;i++){
                float grad=batch[i]-model[i]*0.00072f;
                moment[i]+=grad*grad;
                model[i]+=6.8f*grad/std::sqrt(moment[i]);
                batch[i]=0;
            }
        }
        measure(pass,model);
        if(pass>epochs-4){
            for(int i=0;i<dimension;i++)tail[i]+=model[i];
            snapshots++;
        }
    }
    for(int i=0;i<dimension;i++){
        model[i]=std::round(tail[i]/snapshots);
        std::cout<<int(model[i])<<",";
        if(i%25==24)std::cout<<"\n";
    }
    measure(-1,model);
}
