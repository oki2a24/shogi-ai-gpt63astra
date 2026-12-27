#pragma once
#include "value.hpp"
#include <functional>
#include <memory>
#include <vector>

namespace dawn {
constexpr int Mate=30000,MaxPly=112;

/// 実戦と探索中の各局面で手番側に王手がかかっていたかを記録する。
struct Visit {Key key; bool checked;};
using Path=std::vector<Visit>;
enum class Repeat {None,Draw,Loss,Win};
/// 末尾が4回目なら、現手番から見た連続王手の勝敗または引き分けを返す。
Repeat repetition(const Path&,int start=0);

/// 探索の上限、任意の着手制限、停止条件。
struct Limits {
    int depth=80;
    uint64_t nodes=UINT64_MAX;
    bool restricted=false;
    std::vector<Move> candidates;
    std::function<bool()> abort,finish;
};
/// 最後に完了した反復の結果と累積探索節点。
struct Result {
    std::vector<Move> pv;
    uint64_t nodes=0;
    int score=0,depth=0;
};
using Report=std::function<void(const Result&)>;
/// 対局単位で置換表と着手履歴を所有する単一スレッド探索。
class Search {
    struct State;
    std::unique_ptr<State> state;
public:
    /// 指定MiB以内の置換表を用意する。
    explicit Search(int mb=64);
    /// 探索用領域を解放する。
    ~Search();
    /// 前局の置換表と手の履歴を破棄する。
    void reset();
    /// 現在局面を含む履歴を用いて反復し、未完なら許可された合法手を返す。
    Result run(const Board&,const Path&,const Limits&,Report report={});
};
}
