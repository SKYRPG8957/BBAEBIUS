from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
for key in ['Bars(G.a,65,TEXT("배비우스")','Names[G.style()]:TEXT("배비우스")','TEXT("왕"):TEXT("배비우스")','DisplayLine(Spoken.speaker)','DisplayLine(Spoken.text)','배비우스, 네 차례다.']:
    assert key in s,key
assert all("ReplaceInline" in row for row in s.splitlines() if "배민우" in row)
print('hero name, entrance, HUD, speaker labels and subtitles checked')
