#include "read.h"
#include <thread>
#include <random>
#include <atomic>
using namespace hibiki;

/// 平手から始める。訓練対象外の序盤だけ手をランダムな部分集合に絞る。
std::string generate(Workspace& space,int id,int nodes){
    clear(space,1);
    std::mt19937 random(621298+id);
    State state=decode(start);
    int shuffleEnd=10+random()%16;
    int verdict=0;
    Trail played;
    std::ostringstream row;
    for(int ply=0;ply<232;ply++){
        int side=state.side?-1:1;
        if(win(state)){verdict=side;break;}
        bool danger=checkers(state);
        std::vector<Action> subset;
        if(ply<shuffleEnd&&!danger&&random()%100<73){
            List all;list(state,all);
            std::shuffle(all.items,all.items+all.size,random);
            int n=std::min(all.size,int(4+random()%13));
            subset.assign(all.items,all.items+n);
        }
        Decision result=run(space,state,played,18,ply<shuffleEnd?475:nodes,subset);
        if(!result.line[0]){verdict=-side;break;}
        if(ply>=shuffleEnd&&abs(result.points)>5100){
            verdict=result.points<0?-side:side;
            break;
        }
        int teacher=ply>=shuffleEnd&&!danger&&result.depth?result.points:32000;
        row<<" "<<notation(result.line[0])<<":"<<teacher;
        played.push_back({state.hash,danger});
        state=play(state,result.line[0]);
        played.push_back({state.hash,bool(checkers(state))});
        int resultCode=outcome(played,0);
        played.pop_back();
        if(resultCode!=ongoing){verdict=-side*resultCode;break;}
    }
    return std::to_string(id)+" "+std::to_string(verdict)+row.str();
}
int main(int argc,char** argv){
    if(argc!=5)return 2;
    int startId=std::stoi(argv[1]),total=std::stoi(argv[2]);
    int nodes=std::stoi(argv[3]),jobs=std::stoi(argv[4]);
    if(jobs<=0||jobs>32||nodes<1||total<1||startId<0)return 2;
    setup();prepare();tune();
    for(int base=0;base<total;base+=250){
        int batch=std::min(250,total-base);
        std::vector<std::string> output(batch);
        std::atomic<int> index{0};
        std::vector<std::thread> pool;
        for(int j=0;j<jobs;j++){
            pool.emplace_back([&]{
                auto w=std::make_unique<Workspace>();
                while(true){
                    int i=index++;
                    if(i>=batch)break;
                    output[i]=generate(*w,startId+base+i,nodes);
                }
            });
        }
        for(auto& worker:pool)worker.join();
        for(auto& row:output)std::cout<<row<<"\n";
        std::cout.flush();
    }
}
