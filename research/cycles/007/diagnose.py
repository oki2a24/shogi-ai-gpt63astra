"""相振り飛車6局の同一手番を初期化した3エンジンで比較する。"""
from pathlib import Path
from hashlib import sha256
import json
import subprocess
import sys

here = Path(__file__).resolve().parent
root = here.parents[2]
sys.path.insert(0, str(root/'minamo/tests'))
from match import Position


def read_lines(folder, target, positions):
    """各局面を独立に探索し、主変化の合法性を照合する。"""
    subprocess.run(['make','-s','-C',folder,'build/'+target],check=True,stdout=sys.stderr)
    text = ''.join(' '.join(line)+'\n' for line in positions)
    output = subprocess.check_output([folder/'build'/target,'160000'],input=text,text=True)
    results = []
    for line, row in zip(positions, output.splitlines(), strict=True):
        _, _, nodes, depth, score, *pv = row.split()
        assert pv and int(nodes) <= 160000
        state = Position()
        for move in line+pv:
            state = state.play(move)
        results.append([pv[0],int(score),int(depth)])
    return results


for variant, index in [('A',305),('B',313),('AB',321)]:
    folder = Path(sys.argv[1])/variant/'hibiki'
    games = map(json.loads, (here.parent/'006'/variant/'games.jsonl').read_text().splitlines())
    samples = []
    for game in games:
        if game['index'] != index:
            continue
        assert sha256((folder/'Hibiki').read_bytes()).hexdigest() == game['hashes'][0]
        moves = game['opening'].split()
        turn = game['candidate']
        for n, (move, _, _) in enumerate(game['moves']):
            if len(moves)%2 == turn and n//2%4 == 0 and move != 'resign':
                samples.append((turn, n, move, moves.copy()))
            moves.append(move)
    positions = [s[-1] for s in samples]
    trial = read_lines(folder,'bench',positions)
    orig = read_lines(root/'hibiki','bench',positions)
    base = read_lines(root/'saku','measure',positions)
    for sample, t, h, s in zip(samples,trial,orig,base,strict=True):
        side, n, move, _ = sample
        print(json.dumps(dict(index=index,side=side,ply=n,actual=move,trial=t,hibiki=h,saku=s)))
