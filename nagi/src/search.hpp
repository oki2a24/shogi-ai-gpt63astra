#pragma once
#include "eval.hpp"
#include <vector>
#include <functional>
namespace nagi {
constexpr int mateValue=30000,drawCode=31000,maxPly=112;
/// 実戦と探索を連結する履歴。王手は直前の着手によるもの。
struct Visit { Key hash; bool checked; };
using Trail=std::vector<Visit>;
/// 制約のどれかに達したら停止。時計は外部から与える。
struct Limit {
    uint64_t nodes=UINT64_MAX;
    int depth=80;
    std::function<bool()> stop;
    std::function<bool(int,int)> done;
};
/// 完了した反復の値と手順。打ち切った反復の節点も数える。
struct Result {
    int score=0,depth=0;
    uint64_t used=0;
    std::vector<Move> pv;
};
int repeat(const Trail&,int start);
int exchange(const Board&,Move);
/// 単一探索スレッドが置換表、履歴、各深さの作業領域を所有する。
class Search {
    struct Slot {
        Key key;
        Move move;
        int16_t score,eval;
        uint8_t depth,tag;
    };
    struct Group { Slot data[4]; };
    struct Layer {
        Moves list;
        int order[640];
        Move pv[maxPly+1],killer[2];
        int len,context,stat;
        Move last;
    };
    std::vector<Group> table;
    std::vector<Layer> stack;
    std::vector<int16_t> responses;
    std::vector<int16_t> history,captures,corr;
    Trail path;
    Limit limit;
    std::vector<Move> filter;
    uint64_t nodes;
    int generation=0;
    bool aborted;
    int visit(const Board&,Mask,int,int,int,int,int,bool,int);
    int correction(const Board&,int,int);
    int16_t* response(int prev);
public:
    /// ハッシュ領域をMiB単位で指定し、探索用の配列を一度だけ確保する。
    explicit Search(int mb=4);
    /// 前局の履歴と置換表を破棄する。
    void reset();
    /// 実戦履歴の末尾を根とし、指定した合法手の範囲で反復深化する。
    Result run(const Board&,const Trail&,const Limit&,std::vector<Move> allowed={},
               std::function<void(const Result&)> report={});
};
}
