"""開始61の敗戦で、実戦手と王手にならない受けを同一節点数の上限で比較する。"""
import os
import json
import sys
from league import ROOT, match
from endgames import certify
sys.path.insert(0,str(ROOT.parent/'hayate/tests'))
import usi

def read_line(client,seq,forced=None):
    """局面ごとに置換表を空にして反復を終えた手順だけを返す。"""
    client.send('usinewgame','position startpos moves '+' '.join(seq),
                'go nodes 300000'+(' searchmoves '+forced if forced else ''))
    rows=client.read('bestmove',20)
    info=rows[-2].split()
    best=rows[-1].split()[1]
    assert not forced or best==forced
    pv=info[info.index('pv')+1:]
    p=match.Position()
    for m in seq+pv:
        p=p.play(m)
    nodes=int(info[info.index('nodes')+1])
    assert pv[0]==best and nodes<=300000
    score=info.index('score')
    print('指定',forced or '全候補','深さ',info[2],'完了節点',nodes,*info[score+1:score+3],*pv)
    return best

def verify_threat(client,seq,position):
    """相手に連続王手の詰みがあれば別の受けを含めて再帰検証する。"""
    def ask(path):
        """各局面の攻めを改めて問い合わせる。"""
        client.send('position startpos moves '+' '.join(seq+list(path)),'go mate 450')
        return client.read('checkmate',3)[-1].split()[1:]
    line=ask(())
    if line[0] in ('timeout','nomate'):
        print('相手の詰み探索',line[0])
        return 0
    length,replies=certify(position,line,ask)
    print('相手の詰み確認',length,'手以内',replies,'応手',*line)
    return length

def test_defense():
    """前回の実戦で負けた後手の選択肢を比較し詰みの有無を分けて記録する。"""
    # why: 157手目から詰みがあっても156手目に他の受けが残っていたかは分からない。
    games=(ROOT.parent/'ibuki/results/final-hayate-300.jsonl').read_text().splitlines()
    game=next(g for g in map(json.loads,games) if (g['index'],g['candidate'])==(61,1))
    seq=game['opening'].split()+[m[0] for m in game['moves'][:-1]]
    client=usi.Session()
    client.setUp()
    try:
        for ply in (142,146,150,152,154,156):
            prior=seq[:ply-1]
            pos=match.Position()
            for m in prior:
                pos=pos.play(m)
            actual=seq[ply-1]
            print('開始61 対疾風 伊吹後手',ply,'手目 実戦',actual)
            chosen=read_line(client,prior)
            quiet=['2d4f','4d5e','6d5e']
            for m in dict.fromkeys([actual,chosen]+quiet):
                after=pos.play(m)
                if m in quiet:
                    assert not after.checked() and len(after.board)==len(pos.board)
                read_line(client,prior,m)
                proof=verify_threat(client,prior+[m],after)
                if ply==156 and m==actual:
                    assert 0<proof<=5
        # why: 選んだ4候補以外に逃げがないかも独立審判から全合法手を取り出して確かめる。
        print('156手目の全候補を検査')
        prior=seq[:155]
        pos=match.Position()
        for m in prior:
            pos=pos.play(m)
        assert not pos.declare()
        for m,after in pos.options():
            print('156手目',m,end=' ')
            verify_threat(client,prior+[m],after)
    finally:
        client.tearDown()

if __name__=='__main__':
    os.environ.setdefault('ENGINE',str(ROOT/'Nagi'))
    test_defense()
