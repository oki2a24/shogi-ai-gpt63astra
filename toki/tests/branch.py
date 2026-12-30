"""朔戦の相掛かりで、同じ局面への到達前に読んだ内容の影響を切り分ける。"""
import json
import subprocess
import contest

def test_split():
    """提出棋譜138の5手目で置換表と履歴の有無を組み合わせ、全主変化を検算する。"""
    # why: その局面だけで再探索すると実戦と異なる判断の原因が隠れる。
    path=contest.here/'results/final-saku-new.jsonl'
    g=json.loads(path.read_text().splitlines()[0])
    assert (g['index'],g['candidate'],g['winner'])==(138,0,1)
    seq=g['opening'].split()+[m[0] for m in g['moves'][:4]]
    assert g['moves'][4][0]=='7g7f'
    pos=contest.ref.Position()
    for move in seq:pos=pos.play(move)
    pos.play('2e2d')
    out=subprocess.check_output(['build/branch'],input=' '.join(seq)+'\n',text=True)
    seen=set()
    for row in out.splitlines():
        nodes,mode,force,depth,score,*pv=row.split()
        assert pv and (force=='free' or force==pv[0])
        state=pos
        for move in pv:state=state.play(move)
        seen.add((nodes,mode,force))
    assert len(seen)==24
    print(out,end='')

if __name__=='__main__':test_split()
