#pragma once
#include "position.h"
#include <chrono>
#include <functional>
#include <atomic>
#include <vector>
#include <memory>
#include <span>

namespace hayate {
constexpr int Win=31500, Terminal=30000;
using Time=std::chrono::steady_clock;

/// 現局面を含む履歴。王手はその局面の手番側が受けているもの。
struct Event {uint64_t id; bool check;};
/// 探索中の制約。期限は単調時計の絶対時刻。空の候補、節点数0なら制限なし。
struct Budget {
    Time::time_point soft=Time::time_point::max(),hard=Time::time_point::max();
    int depth=96;
    uint64_t nodes=0;
    std::vector<Move> choices;
};

/// 手番側からの得点と読み筋。詰みは勝ち点と残り手数の差で表す。
struct Result {
    int score=0,depth=0,selective=0;
    uint64_t nodes=0;
    std::vector<Move> pv;
    /// 探索不能時は0を返す。
    Move best() const {return pv.empty()?0:pv.front();}
};
using Report=std::function<void(const Result&)>;

/// 1接続ごとに置換表と手の履歴を所有し、対局をまたぐ初期化を管理する。
class Search {
    struct Data;
    std::unique_ptr<Data> data;
public:
    /// 置換表をMiB単位で指定する。
    explicit Search(int mb);
    /// 探索用のメモリを解放する。
    ~Search();
    /// 新しい対局のために探索データを消去する。
    void reset();
    /// 反復を完了するごとに通知する。停止時には最後の完了結果を返す。
    Result think(const Position& p,std::span<const Event> past,const Budget& budget,
                 const std::atomic<bool>& stop,Report report={});
};
}
