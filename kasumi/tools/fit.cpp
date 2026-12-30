#include "../src/eval.hpp"
#include <random>
#include <numeric>
#include <cmath>
/// 一局面の固定点と教師信号、および符号付き特徴の多重集合。
struct Example{
    double fixed,target;
    vector<int> items;
};
double sigmoid(double v){return 1/(1+exp(-v/540));}
double w[features],g[features],acc[features];
double predict(const Example& e){
    double v=e.fixed;
    for(int i:e.items)v+=i>0?w[i-1]:-w[-i-1];
    return sigmoid(v);
}
double loss(const vector<Example>& examples){
    double n=0;
    for(auto& e:examples){
        double y=predict(e);
        n-=e.target*log(y+1e-12)+(1-e.target)*log(1-y+1e-12);
    }
    return n/examples.size();
}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    vector<Example> train,valid;
    string line;
    int games=0;
    while(getline(cin,line)){
        istringstream in(line);
        int id,result,m,v;
        if(!(in>>id>>result))return 1;
        Board p=parse(start);
        vector<Board> states;
        vector<int> scores;
        while(in>>m>>v){
            states.push_back(p);
            scores.push_back(p.s*v);
            p=play(p,m);
        }
        double y=(result+1)*.5;
        for(int i=int(states.size())-1;i>=8;i--){
            if(scores[i])y=.65*y+.35*sigmoid(scores[i]);
            if(i%2!=id%2&&id%10!=0)continue;
            auto& q=states[i];
            Example e{};
            e.fixed=evaluate<true>(q,&e.items)*q.s;
            e.target=.68*(result+1)*.5+.32*y;
            (id%10?train:valid).push_back(std::move(e));
        }
        games++;
    }
    if(train.empty()||valid.empty())return 2;
    mt19937 rng(471);
    cerr<<games<<" "<<train.size()<<" "<<valid.size()<<endl;
    double low=loss(valid);
    cerr<<"0 "<<low<<endl;
    int saved[features]{};
    for(int epoch=1;epoch<=atoi(argv[1]);epoch++){
        shuffle(train.begin(),train.end(),rng);
        int n=0;
        for(auto& e:train){
            double diff=e.target-predict(e);
            for(int i:e.items)g[abs(i)-1]+=i>0?diff:-diff;
            if(++n%1024==0){
                for(int i=0;i<features;i++){
                    double d=g[i]-.002*w[i];
                    acc[i]+=d*d;
                    w[i]+=4*d/sqrt(4+acc[i]);
                    g[i]=0;
                }
            }
        }
        double l=loss(valid);
        cerr<<epoch<<" "<<l<<endl;
        if(l<low){
            low=l;
            for(int i=0;i<features;i++)saved[i]=lround(w[i]);
        }
    }
    for(int i=0;i<features;i++)cout<<saved[i]<<(i%32==31?'\n':' ');
}
