from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/StoryEpilogue.h').read_text('utf-8-sig')
assert s.count('배비우스야')==2 and '민우' not in s
print('both final captions OK')
