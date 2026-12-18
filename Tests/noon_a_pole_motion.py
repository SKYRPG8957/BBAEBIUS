"""Inspect actual native hook evidence. A skipped swing capture is a failed long hold."""
from pathlib import Path
import re,sys
root = Path(__file__).resolve().parents[1]
code=(root / 'Source/BBAEBIUS/PoleCheck.inl').read_text('utf-8')
assert 'Held&&T.first&&T.age==T.first+7' in code
if len(sys.argv)>1:
    logs=Path(sys.argv[1]).read_text('utf-8-sig',errors='replace')
    assert 'ARENA_POLE_END fixture=1 cases=6 captures=10 written=10 failures=0' in logs
    assert len(re.findall(r'POLE_HOOK_LOAD ',logs))>=16
print('check the trajectory at least seven steps after both catches')
