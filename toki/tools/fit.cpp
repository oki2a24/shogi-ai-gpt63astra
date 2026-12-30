#include "value.h"
#include <cmath>
#include <fstream>
#include <numeric>
using namespace tk;
/// 局面に対する勝敗・探索値の混合教師と特徴配列の区間。
struct Sample{unsigned begin,end;int base,ply;float target,game;};
vector<int16_t> feature;
vector<Sample> train,test;
double w[dims],accum[dims],grad[dims],avg[dims];
bool adjacent;
double mixRatio;
double logistic(double x){return 1/(1+exp(-x/1060));}
double predict(const Sample& s){
    double v=s.base;
    for(unsigned i=s.begin;i<s.end;i++){
        int k=feature[i];v+=k>0?w[k-1]:-w[-k-1];
    }
    return logistic(v);
}
void report(int epoch){
    double total=0,opening=0,hits=0;int n=0;
    for(auto& s:test){
        double p=clamp(predict(s),1e-9,1-1e-9);
        double loss=-s.game*log(p)-(1-s.game)*log(1-p);
        total+=loss;hits+=(p>.5)==(s.game>.5);
        if(s.ply<42){n++;opening+=loss;}
    }
    cerr<<epoch<<" "<<total/max<size_t>(1,test.size())<<" "<<opening/max(n,1)
        <<" "<<hits/max<size_t>(1,test.size())<<endl;
}
void loadGames(){
    int games=0;
    vector<int> terms;
    for(string line;getline(cin,line);){
        istringstream in(line);
        int id,result;
        if(!(in>>id>>result))throw invalid_argument("棋譜");
        Board b=read(initial);int ply=0;
        auto& data=id%10?train:test;
        size_t begin=data.size();
        for(string pair;in>>pair;ply++){
            size_t colon=pair.find(':');
            if(colon==string::npos)throw invalid_argument("教師");
            Move m=parse(b,pair.substr(0,colon));
            if(!m)throw invalid_argument(pair);
            int v=stoi(pair.substr(colon+1));
            if(v!=32000){
                terms.clear();
                int basic=evaluate<true>(b,&terms);
                unsigned offset=feature.size();
                for(int term:terms)if(adjacent||abs(term)<=6300||abs(term)>9372)feature.push_back(term);
                float game=.5f+(b.us?-result:result)*.5f;
                data.push_back({offset,unsigned(feature.size()),basic,ply,float(logistic(v)),game});
            }
            b=play(b,m);
        }
        double future=.5+.5*result;
        for(size_t j=data.size();j>begin;j--){
            Sample& s=data[j-1];
            double local=s.target,next=s.ply%2?1-future:future;
            s.target=mixRatio*s.game+(1-mixRatio)*(.46*local+.54*next);
            future=.76*future+.24*(s.ply%2?1-local:local);
        }
        games++;
    }
    cerr<<"対局 "<<games<<" 学習 "<<train.size()<<" 検証 "<<test.size()<<" 特徴総数 "<<feature.size()<<endl;
}
int main(int argc,char** argv){
    if(argc<4)return 2;
    init();initEval();
    int epochs=stoi(argv[1]);mixRatio=stod(argv[2]);adjacent=stoi(argv[3]);
    cerr.precision(9);
    loadGames();report(0);
    if(!epochs){
        for(int f=4;f<argc;f++){
            ifstream file(argv[f]);
            for(double& u:w){
                char ch;
                if(!(file>>u>>ch)||ch!=',')return 2;
            }
            report(3-f);
        }
        return 0;
    }
    mt19937 gen(981761);
    fill_n(accum,dims,640.);
    constexpr int chunk=6;
    vector<int> order((train.size()+chunk-1)/chunk);
    iota(order.begin(),order.end(),0);
    int tail=min(4,epochs);
    for(int it=1;it<=epochs;it++){
        shuffle(order.begin(),order.end(),gen);
        for(size_t j=0;j<order.size();j+=160){
            for(size_t k=j;k<min(j+160,order.size());k++){
                size_t base=order[k]*chunk;
                for(size_t i=base;i<min(base+chunk,train.size());i++){
                    auto& s=train[i];
                    double err=s.target-predict(s);
                    for(unsigned z=s.begin;z<s.end;z++){
                        int v=feature[z];grad[abs(v)-1]+=v>0?err:-err;
                    }
                }
            }
            for(int z=0;z<dims;z++){
                double g=grad[z]-w[z]*(z>=6300&&z<9372?.00125:.00065);
                accum[z]+=g*g;
                w[z]+=6.25*g/sqrt(accum[z]);grad[z]=0;
            }
        }
        if(it>epochs-tail)for(int i=0;i<dims;i++)avg[i]+=w[i]/tail;
        report(it);
    }
    for(int i=0;i<dims;i++){
        w[i]=round(avg[i]);cout<<int(w[i])<<',';
        if(i%20==19)cout<<'\n';
    }
    report(-1);
}
