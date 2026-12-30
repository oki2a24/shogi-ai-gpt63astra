#include "tree.hpp"
#include <atomic>
#include <thread>
using namespace tk;
string one(Search& e,int id,int nodes){
    mt19937 gen(967313+id);
    reset(e,1);
    Board b=read(initial);Trail past;
    int result=0,scatter=10+gen()%17;
    ostringstream log;
    for(int i=0;i<232;i++){
        int sign=b.us?-1:1;
        int rep=repetition(past,b);
        if(rep!=2){result=sign*rep;break;}
        if(win(b)){result=sign;break;}
        bool early=i<scatter;
        Result r=decide(e,b,past,18,early?360:nodes);
        if(!r.line[0]){result=-sign;break;}
        if(!early&&abs(r.score)>5450){result=sign*(r.score>0?1:-1);break;}
        Move m=r.line[0];
        if(early&&!checks(b)&&gen()%100<(id%4==0?40:75)){
            Moves list;generate(b,list);
            vector<pair<int,Move>> ranked;
            for(int j=0;j<list.n;j++){
                Move a=list.m[j];
                if(!exchange(b,a,-110))continue;
                ranked.emplace_back(evaluate(play(b,a)),a);
            }
            sort(ranked.begin(),ranked.end());
            if(!ranked.empty())m=ranked[gen()%min<int>(ranked.size(),8+gen()%11)].second;
        }
        log<<' '<<notation(m)<<':'<<(early||checks(b)||!r.depth?32000:r.score);
        past.push_back(stamp(b));b=play(b,m);
    }
    return to_string(id)+" "+to_string(result)+log.str();
}
int main(int argc,char** argv){
    if(argc!=5)return 2;
    init();initEval();initSearch();
    int start=stoi(argv[1]),n=stoi(argv[2]),limit=stoi(argv[3]),workers=stoi(argv[4]);
    if(start<0||n<1||limit<1||workers<1||workers>64)return 2;
    for(int i=0;i<n;i+=200){
        vector<string> result(min(n-i,200));
        atomic<int> next{0};
        vector<thread> jobs;
        for(int w=0;w<workers;w++)jobs.emplace_back([&]{
            auto e=make_unique<Search>();
            for(;;){
                int k=next++;if(k>=int(result.size()))break;
                result[k]=one(*e,start+i+k,limit);
            }
        });
        for(auto& j:jobs)j.join();
        for(auto& s:result)cout<<s<<'\n';
        cout.flush();
    }
}
