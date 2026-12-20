"""Check combat instructions and the separate shop shortcut in the Korean HUD."""
from pathlib import Path

source = Path(__file__).resolve().parents[1] / "Source" / "BBAEBIUS"
guide = (source / "Manuscript.inl").read_text(encoding="utf-8")
shelves = (source / "ArmoryCaption.inl").read_text(encoding="utf-8")
assert '휠 클릭  /  Q' not in guide and '공격 부위' not in guide
for label in ("상대 쪽 바라보기", "힘 모으기  ·  방향 바꾸기", "휠 방향 감도", "찌르기", "방패 밀기"):
    assert label in guide, label
hint = next(line for line in guide.splitlines() if "1인칭은 마우스로" in line)
assert "3인칭은 휠 버튼을 누른 채" in hint and "베기 방향" in hint
assert "Tab   매대" in shelves and "투구 상점" in shelves
mode = (source / "ArenaMode.cpp").read_text(encoding="utf-8")
assert "Press(EKeys::Tab))Command=Market::FirstTab" in mode
print("Direction guide: both views, wheel click, charge, shop tabs")
