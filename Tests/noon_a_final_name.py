from pathlib import Path

root = Path(__file__).resolve().parents[1]
# Keep the runtime strings and the original E08 behavioural test in agreement.
for path in ('Source/BBAEBIUS/StoryEpilogue.h', 'Tests/noon_e08.cpp'):
    text = (root / path).read_text('utf-8-sig')
    for caption in ('배비우스야… 제발 나 좀 구해다오.',
                    '배비우스야, 여기서 쓰러지면 안 된단다. 더 높은 곳을 바라보렴.'):
        assert text.count('L"' + caption + '"') == 1, (path, caption)
    assert '민우야' not in text, path
print('Both ending captions and E08 agree')
