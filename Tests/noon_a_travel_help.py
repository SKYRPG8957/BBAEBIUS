from pathlib import Path

source = Path(__file__).resolve().parents[1] / "Source/BBAEBIUS"
controls = (source / 'ArenaMode.cpp').read_text(encoding='utf-8')
book = (source / 'Manuscript.inl').read_text(encoding='utf-8')
for key, action, hint in [('C','Sand::Crouch','앉기'), ('SpaceBar','Sand::Jump','점프'),
                          ('F','Guard','방어'), ('LeftControl','Creep','달리다 Ctrl로 슬라이딩')]:
    assert 'Read(EKeys::' + key + ',' + action + ')' in controls
    assert hint in book
assert 'F  /  Space' not in book
for side in 'AB':
    for row in range(7):
        assert book.count(f'Row({side},{row},') == 1
print('14 control rows, crouch, jump, walk/slide and guard agree with native input')
