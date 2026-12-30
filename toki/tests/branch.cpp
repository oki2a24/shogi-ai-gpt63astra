#include "tree.hpp"
using namespace tk;

int main(){
    // why: 直前の自分の2回の読みを再生し、置換表と履歴を分離して判断の揺れを比べる。
    init();initEval();initSearch();
    vector<Board> boards{read(initial)};
    Trail past;
    for(string word;cin>>word;){
        auto b=boards.back();Move m=parse(b,word);
        if(!m)return 1;
        past.push_back(stamp(b));boards.push_back(play(b,m));
    }
    if(past.size()<4)return 2;
    auto warm=make_unique<Search>();
    auto cold=make_unique<Search>();
    reset(*warm,64);reset(*cold,64);
    for(int d:{4,2}){
        int i=int(past.size())-d;
        decide(*warm,boards[i],Trail(past.begin(),past.begin()+i),60,90000);
    }
    auto& b=boards.back();
    for(int n:{90000,540000})for(int mode=0;mode<4;mode++){
        auto s=make_unique<Search>();
        for(string token:{"free","7g7f","2e2d"}){
            *s=mode&1?*warm:*cold;
            if(mode==1)s->table=cold->table;
            if(mode==2)s->table=warm->table;
            s->age=warm->age;
            vector<Move> allowed;
            if(token!="free"){
                auto m=parse(b,token);
                if(!m)return 3;
                allowed.push_back(m);
            }
            auto r=decide(*s,b,past,60,n,allowed);
            cout<<n<<" "<<mode<<" "<<token<<" "<<r.depth<<" "<<r.score;
            for(auto m:r.line){if(!m)break;cout<<" "<<notation(m);}
            cout<<endl;
        }
    }
}
