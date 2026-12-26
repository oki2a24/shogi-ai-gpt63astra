"""USI対局の検査用。筋と段の差分で着手を調べ、エンジンのコードを共有しない。"""
import re
from collections import Counter

START = 'lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1'
SQUARES = tuple((x, y) for x in range(1, 10) for y in range(1, 10))
MOVE = re.compile(r'([1-9][a-i]|[PLNSGBR]\*)([1-9][a-i])(\+?)')
SIGNS = (-1, 1)


class Illegal(ValueError):
    """着手の形式や将棋の規則に反した場合に送出する。"""


def _text(square):
    return str(square[0]) + chr(96 + square[1])


def _square(text):
    return int(text[0]), ord(text[1]) - 96


def _reaches(board, origin, target):
    player, code = board[origin]
    dx, dy = target[0] - origin[0], target[1] - origin[1]
    x, y, forward = abs(dx), abs(dy), dy * SIGNS[player]
    if x + y == 0:
        return False
    if code == 'P':
        return x == 0 and forward == 1
    if code == 'N':
        return x == 1 and forward == 2
    if code == 'S':
        return (forward == 1 and x <= 1) or (x == y == 1)
    if code in ('G', '+P', '+N', '+L', '+S'):
        return x + y == 1 or (x == 1 and forward == 1)
    if code == 'K' or (code.startswith('+') and max(x, y) == 1):
        return max(x, y) == 1
    if code == 'L' and (x or forward <= 0):
        return False
    if code.endswith('B') and x != y:
        return False
    if code.endswith('R') and x and y:
        return False
    length = max(x, y)
    return all((origin[0] + dx*i//length, origin[1] + dy*i//length) not in board
               for i in range(1, length))


def _zone(player, rank):
    return rank >= 7 if player else rank <= 3


def _stranded(player, code, rank):
    distance = 9 - rank if player else rank - 1
    return (code in ('L', 'P') and distance == 0) or (code == 'N' and distance < 2)


class Position:
    """検証用の局面。各着手で別の局面を作成する。"""

    def __init__(self, sfen=START):
        """検証済みの開始局面を読み込む。"""
        body, turn, hand, _ = sfen.split()
        self.turn = int(turn == 'w')
        self.hand = Counter()
        self.board = {}
        for y, row in enumerate(body.split('/'), 1):
            x = 9
            for word in re.findall(r'\+?[a-zA-Z]|[1-9]', row):
                if word.isdigit():
                    x -= int(word)
                else:
                    self.board[x, y] = (int(word.islower()), word.upper())
                    x -= 1
            assert x == 0
        for count, code in re.findall(r'(\d*)([a-zA-Z])', hand):
            self.hand[int(code.islower()), code.upper()] = int(count or '1')

    def key(self):
        """手数と無関係に局面の同一性を判定する。"""
        return self.turn, frozenset(self.board.items()), frozenset(self.hand.items())

    def checked(self, player=None):
        """指定した玉に敵駒が到達できるかを調べる。"""
        if player is None:
            player = self.turn
        king = next((s for s, pc in self.board.items() if pc == (player, 'K')), None)
        return king is not None and any(side != player and _reaches(self.board, s, king)
                                        for s, (side, _) in self.board.items())

    def play(self, text):
        """USIの一手を検査し、違反時は元の局面を維持して例外を送出する。"""
        match = MOVE.fullmatch(text)
        if not match:
            raise Illegal(text)
        source, end, promote = match.groups()
        player, board = self.turn, self.board
        dest = _square(end)
        victim = board.get(dest)
        if victim and (victim[0] == player or victim[1] == 'K'):
            raise Illegal(text)
        drop = source.endswith('*')
        if drop:
            code = source[0]
            if victim or promote or not self.hand[player, code]:
                raise Illegal(text)
            if code == 'P' and any(x == dest[0] and pc == (player, 'P')
                                   for (x, _), pc in board.items()):
                raise Illegal(text)
        else:
            origin = _square(source)
            if origin not in board or board[origin][0] != player or not _reaches(board, origin, dest):
                raise Illegal(text)
            code = board[origin][1]
            if promote:
                if code not in 'PLNSBR' or not any(_zone(player, s[1]) for s in (origin, dest)):
                    raise Illegal(text)
                code = '+' + code
        if _stranded(player, code, dest[1]):
            raise Illegal(text)
        result = object.__new__(Position)
        result.turn = 1 - player
        result.board, result.hand = board.copy(), self.hand.copy()
        if drop:
            result.hand[player, code] -= 1
            if result.hand[player, code] == 0:
                del result.hand[player, code]
        else:
            del result.board[origin]
        if victim:
            result.hand[player, victim[1][-1]] += 1
        result.board[dest] = (player, code)
        if result.checked(player):
            raise Illegal(text)
        if drop and code == 'P':
            front = dest[0], dest[1] + SIGNS[player]
            if board.get(front) == (1-player, 'K') and not any(result.options(False)):
                raise Illegal(text)
        return result

    def options(self, drops=True):
        """移動元と移動先を総当たりし、表記と着手後の局面を列挙する。"""
        for origin, (player, code) in self.board.items():
            if player != self.turn:
                continue
            for dest in SQUARES:
                if not _reaches(self.board, origin, dest):
                    continue
                for suffix in ('', '+') if code in 'PLNSBR' else ('',):
                    move = _text(origin) + _text(dest) + suffix
                    try:
                        yield move, self.play(move)
                    except Illegal:
                        pass
        if drops:
            for player, code in self.hand:
                if player != self.turn:
                    continue
                for dest in SQUARES:
                    move = code + '*' + _text(dest)
                    try:
                        yield move, self.play(move)
                    except Illegal:
                        pass

    def lost(self):
        """合法手の有無を検査する。"""
        return not any(self.options())

    def declare(self):
        """敵陣内の枚数と点数を数え、宣言勝ちが可能かを返す。"""
        army = [pc for (_, y), (side, pc) in self.board.items()
                if side == self.turn and _zone(side, y)]
        if 'K' not in army or len(army) < 11 or self.checked():
            return False
        army.remove('K')
        army.extend(pc for side, pc in self.hand.elements() if side == self.turn)
        return sum(5 if pc[-1] in 'RB' else 1 for pc in army) >= 28 - self.turn
