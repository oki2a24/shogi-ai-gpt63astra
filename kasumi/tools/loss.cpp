#include "../src/eval.hpp"
#include <cmath>
#include <fstream>
#include <cassert>
// 検証対局の実際の終局ラベルだけを使い、全世代を同じ条件で比較する。
int main(int argc,char** argv){
    vector<array<int,features>> versions(argc);
    for(int i=1;i<argc;i++){
        ifstream file(argv[i]);
        for(int& w:versions[i])if(!(file>>w))return 1;
    }
    vector<double> sum(argc);
    int games=0,n=0;
    string line;
    while(getline(cin,line)){
        istringstream in(line);
        int id,result,m,v;
        in>>id>>result;
        if(id%10)continue;
        games++;
        Board p=parse(start);
        for(int ply=0;in>>m>>v;ply++){
            if(ply>=8){
                vector<int> items;
                int fixed=evaluate<true>(p,&items)*p.s;
                for(int i=0;i<argc;i++){
                    int score=fixed;
                    for(int id:items)score+=(id>0?1:-1)*versions[i][abs(id)-1];
                    double z=score/540.0;
                    sum[i]+=log1p(exp(z))-(result+1)*.5*z;
                }
                n++;
            }
            p=play(p,m);
        }
    }
    assert(n>0);
    cout<<games<<" "<<n<<endl;
    for(int i=0;i<argc;i++)cout<<(i?argv[i]:"base")<<" "<<sum[i]/n<<endl;
}
