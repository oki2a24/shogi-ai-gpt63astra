"""自己対局を分割し、整数化した係数の検査結果を比較する。"""
import subprocess

def test_fit():
    """検証局の勝敗を変更しても更新結果に影響しないことを確かめる。"""
    # why: 検証局が混じると見かけの予測性能が上がってしまう。
    rows=subprocess.check_output(['build/self','0','10','230','2'],text=True).splitlines()
    def run():
        return subprocess.run(['build/fit','4','.80','1'],input='\n'.join(rows)+'\n',
                              check=True,text=True,capture_output=True).stdout
    a=run()
    rows[0]=rows[0].replace('0 1 ','0 -1 ',1) if rows[0].startswith('0 1 ') else '0 1 '+' '.join(rows[0].split()[2:])
    assert a==run()
    assert len(a.strip().rstrip(',').split(','))==24400
    print('学習・検証の分離と係数の数を確認')

if __name__=='__main__':test_fit()
