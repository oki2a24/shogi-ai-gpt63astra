#pragma once
#include "board.hpp"
#include <vector>
#include <functional>
namespace nagi {
/// 詰みは1、証明した不詰は−1、制限や循環が残る場合は0。
struct Answer {
    int status=0;
    unsigned nodes=0;
    std::vector<Move> moves;
};
/// 子ごとの証明・反証数を持つ連続王手の探索器。表は一回の問い合わせ内だけで使う。
class Proof {
    struct Node {
        int pn=1,dn=1,begin=-1;
        Move edge=0;
        uint16_t size=0;
    };
    std::vector<Node> tree;
    Key path[68];
    unsigned total,cap;
    int maxDepth;
    bool interrupted,uncertain;
    std::function<bool()> stop;
    void expand(int,const Board&,int);
    void descend(int,const Board&,int,int,int);
    std::vector<Move> line(int,int) const;
public:
    /// 資源が尽きても既に証明した解答は保持し、余れば短い手数で再検査する。
    Answer solve(const Board&,std::function<bool()>,unsigned);
};
}
