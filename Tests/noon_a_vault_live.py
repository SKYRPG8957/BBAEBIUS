"""Read an actual Win64 -ArenaVaultCheck log. Verify each stage in order."""
from pathlib import Path
import sys
import re
def inspect(path):
    s=Path(path).read_text(encoding='utf-8-sig',errors='replace')
    assert 'ARENA_VAULT_END failures=0' in s
    rows={}
    for row in re.findall(r'ARENA_VAULT frame=[^\n]+',s):
        d={k:float(v) for k,v in re.findall(r'(\w+)=([-.\d]+)',row)}
        rows[d['frame']]=d
    assert len(rows)==23 and all(d['cash']==45 for d in rows.values())
    assert [rows[n]['selected'] for n in [72,101,125,154,179,226]]==[0,1,5,2,4,5]
    assert rows[226]['weapon']==5 and rows[502]['rested']==1
    assert rows[575]['gate']==4 and rows[634]['gate']==5
    assert rows[770]['rival'] and rows[770]['time']==0 and rows[929]['time']>0
    assert 'voices=273' in s and re.search('cue=(rival|boss|herald)\\.',s)
    assert "cue=hero.retry" not in s, "fresh opponent was mistaken for a rematch"
    print('Live route passed, bout',int(rows[929]['level']))
if __name__=='__main__':
    for p in sys.argv[1:]:inspect(p)
