#pragma once
#include "eval.hpp"
#include <functional>
#include <memory>
#include <vector>
namespace ibuki {
constexpr int Mate=31000,Fresh=2;
/// その手を指す直前の局面と王手状態。現在の局面は履歴に含めない。
struct Past{U64 key;bool check;};
using History=std::vector<Past>;
/// 完了した最後の反復と中断分を含む節点数。
struct Result{
    int score=0,depth=0;
    U64 nodes=0;
    std::vector<Move> line;
};
/// 反復中の停止、反復間の停止、読み筋通知を別に指定する。
struct Limits{
    U64 nodes=~U64(0);
    int depth=80;
    std::function<bool()> halt;
    std::function<bool(const Result&)> done;
};
int repetition(const Board& b,const History& h,int floor);
int exchange(const Board& b,Move m);
/// 一対局分の置換表と手順評価を所有する単一スレッド探索。
class Search{
    struct Data;
    std::unique_ptr<Data> mem;
public:
    /// 置換表容量をMiBで受け取る。
    explicit Search(int mb);
    /// 探索中に確保した領域を解放する。
    ~Search();
    /// 対局の履歴と、任意の合法な候補リストを与えて反復深化する。
    Result run(const Board&,const History&,const Limits&,const std::vector<Move>& root={});
};
}
