from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/Manuscript.inl').read_text('utf-8-sig')
title=''.join(s.split())
assert '배비우스의콜로세움' in title and '배민우' not in title
print('manuscript title OK')
