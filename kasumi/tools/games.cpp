#include "../src/search.hpp"
#include <random>
#include <fstream>
// 乱数は対局番号ごとに初期化し、並列数から結果を独立させる。
int main(int argc,char** argv){
    if(argc<4)return 1;
    if(argc>4){
        ifstream file(argv[4]);
        for(int& w:weights)if(!(file>>w))return 2;
    }
    for(int id=atoi(argv[1]);id<atoi(argv[2]);id++){
        mt19937 rng(43019+id);
        reset(1);
        Board p=parse(start);
        vector<Record> h;
        int result=0;
        ostringstream line;
        for(int i=0;i<210;i++){
            if(declare(p)){result=p.s;break;}
            int rep=repeatScore(h,p.key,check(p));
            if(rep!=none){result=p.s*rep/mate;break;}
            allowed.clear();
            if(i<22&&rng()%3==0&&!check(p)){
                auto v=legal(p);
                shuffle(v.begin(),v.end(),rng);
                if(v.size()>5)v.resize(5);
                allowed=v;
            }
            int m=solve(p,h,8,atoi(argv[3]));
            if(!m){result=-p.s;break;}
            if(!completed)m=rootMove;
            line<<' '<<m<<' '<<lastScore;
            h.push_back({p.key,check(p)});
            if(abs(lastScore)>2500&&i>36){result=p.s*(lastScore>0?1:-1);break;}
            p=play(p,m);
        }
        cout<<id<<' '<<result<<line.str()<<endl;
    }
}
