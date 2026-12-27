#include "time.hpp"
#include <cassert>
#include <iostream>
using namespace dawn;
int main() {
    // why: 加算時間の先取りや残高ゼロ時の長考を防ぐ。
    for (int left:{0,1,5,10,60,100,5000,600000})
        for (int extra:{0,100,1000,60000}) for (int byo:{0,150,3000}) {
            auto t=budget({left,extra,byo},100,20);
            assert(t.soft>=0 && t.soft<=t.hard);
            assert(t.hard<=left+byo);
            if (left+byo>=150) assert(t.hard>0 && t.hard<left+byo);
        }
    // why: 対局の終盤まで、各応答4ミリ秒の入出力遅延に耐えられるかを検査する。
    long long left=5000;
    for (int i=1;i<=256;i+=2) {
        left-=budget({left,0,0},100,i).hard+4;
        assert(left>0);
    }
    assert(budget({0,0,0,300},100,1).hard==200);
    assert(budget({0,0,0,0},100,1).hard==0);
    std::cout<<"時計の上限・切れ負け OK\n";
}
