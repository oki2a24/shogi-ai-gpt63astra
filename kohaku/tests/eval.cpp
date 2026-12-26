#include "shogi.hpp"
#include <cassert>
#include <iostream>

using namespace shogi;

namespace {
Position kings() {
    Position p;
    p.king[BLACK] = 76;
    p.king[WHITE] = 4;
    p.board[76] = K;
    p.board[4] = -K;
    return p;
}

void material() {
    // why: 静止探索の交換見積もりと形勢表示には共通の尺度が必要になる。
    assert(value(EMPTY) == 0);
    assert(value(P) == 100);
    assert(value(PP) > value(P));
    assert(value(H) > value(B));
    assert(value(D) > value(R));
    auto p = kings();
    assert(evaluate(p) == 0);
    p.hand[BLACK][R] = 1;
    int score = evaluate(p);
    assert(score > 700);
    p.side = WHITE;
    assert(evaluate(p) == -score);
    p.hand[WHITE][R] = 1;
    assert(evaluate(p) == 0);
}

void symmetry() {
    // why: 手番と盤の向きを同時に入れ替えたときに先後で棋風が変わるのを防ぐ。
    auto p = kings();
    p.board[35] = D;
    p.board[56] = -S;
    p.board[71] = -PP;
    p.hand[WHITE][N] = 2;
    p.hand[BLACK][L] = 1;
    auto reverse = kings();
    reverse.side = WHITE;
    reverse.board[45] = -D;
    reverse.board[24] = S;
    reverse.board[9] = PP;
    reverse.hand[BLACK][N] = 2;
    reverse.hand[WHITE][L] = 1;
    assert(evaluate(p) == evaluate(reverse));
}

void castle() {
    // why: 同じ金銀でも玉から離れた配置より連結した守りを選べるようにする。
    auto p = kings();
    p.board[66] = G;
    p.board[67] = S;
    int safe = evaluate(p);
    p.board[66] = p.board[67] = 0;
    p.board[63] = G;
    p.board[71] = S;
    assert(safe > evaluate(p));
}

void attack() {
    // why: 同じ段にいる龍でも敵玉の逃げ道に利く方が寄せやすい。
    auto p = kings();
    p.board[23] = D;
    int near = evaluate(p);
    p.board[23] = 0;
    p.board[26] = D;
    assert(near > evaluate(p));
}

void diagonal() {
    // why: 初期配置から角道を開く手が、同じ歩を端で突く手より有用。
    auto p = kings();
    p.board[64] = B;
    p.board[56] = P;

    p.board[45] = P;
    int closed = evaluate(p);
    p.board[45] = 0;
    p.board[54] = P;
    p.board[56] = 0;
    p.board[47] = P;
    assert(evaluate(p) > closed);
}

int gain(Position p, int t) {
    int before=evaluate(p);
    ++p.hand[BLACK][t];
    return evaluate(p)-before;
}

void supported_drop() {
    // why: ５二の金打ちを支える金があるとき、持ち金は通常の駒価値以上に利く。
    auto p=kings();
    p.hand[WHITE][B]=2;
    p.hand[WHITE][R]=2;
    p.board[22]=G;
    auto distant=p;
    distant.board[22]=0;
    distant.board[26]=G;
    assert(gain(p,G)>gain(distant,G));
}

void escape_routes() {
    // why: ５二飛打に４一・６一へ逃げられるか、自分の香で塞がっているかを区別する。
    auto p=kings();
    p.board[22]=G;
    p.board[3]=p.board[5]=-L;
    auto open=p;
    open.board[3]=open.board[5]=0;
    open.board[0]=open.board[8]=-L;
    assert(gain(p,R)>gain(open,R));
}

void knight_drop() {
    // why: ４三・６三に桂を打っても歩で取られるなら、安全な桂王手の価値はない。
    auto p=kings();
    p.board[10]=p.board[16]=-P;
    auto defended=kings();
    defended.board[12]=defended.board[14]=-P;
    assert(gain(p,N)>gain(defended,N));
}

void one_king() {
    // why: 片玉の詰将棋で自玉の座標がない場合も通常評価の範囲に収める。
    auto p = kings();
    p.board[76] = 0;
    p.king[BLACK] = -1;
    p.hand[BLACK][G] = 2;
    assert(evaluate(p) > 0 && evaluate(p) < MATE - 1000);
}
}

int main() {
    material();
    symmetry();
    castle();
    attack();
    diagonal();
    supported_drop();
    escape_routes();
    knight_drop();
    one_king();
    std::cout << "評価テスト OK\n";
}
