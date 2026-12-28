#pragma once
#include "board.hpp"

namespace ibuki {
/// 王手回避では短縮量を一段戻す。王手駒の位置や枚数には依存しない。
inline int reduction(int base,bool improving,bool pv,Bits checking){
    return base+!improving-int(pv)-int(bool(checking));
}
/// 対局中に歩の並びと両玉の位置ごとに静的評価のずれを蓄積する。
class Feedback{
    int16_t residual[2][2][16384]{};
    static int index(const Board& b,int pattern){
        if(pattern) return b.king[0]*82+b.king[1];
        Bits p=b.type[P];
        U64 v=U64(p)^U64(p>>54)^U64((b.side[1]&p)<<19);
        return int((v*0x9e3779b97f4a7c15ULL)>>50);
    }
public:
    /// 両方の予測を合わせても歩二枚未満に制限する。
    int read(const Board& b)const{
        auto& table=residual[b.turn];
        return (table[0][index(b,0)]+table[1][index(b,1)])/128;
    }
    /// 深く読んだ局面を重くして誤差の移動平均を更新する。
    void record(const Board& b,int diff,int depth){
        int rate=std::min(depth+1,12);
        for(int i=0;i<2;i++){
            auto& n=residual[b.turn][i][index(b,i)];
            n+=(std::clamp(diff,-160,160)*64-n)*rate/64;
        }
    }
};
}
