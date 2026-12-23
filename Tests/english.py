"""Read-only checks for the game and public launcher. Optional local BVO1 path."""
import argparse
import pathlib
import re
import struct

root = pathlib.Path(__file__).resolve().parents[1]
code = root / "Source/BBAEBIUS"
text = lambda file: file.read_text(encoding="utf-8-sig")
table = dict(re.findall(r'\{L"([^"]+)",L"([^"]+)"\}', text(code/"BbaLanguage.h")))
korean = re.compile("[가-힣]")
specs = re.compile(r'%(?:%|[- +#0]*\d*(?:\.\d+)?(?:ll|l|h|z|L|I64)?[a-zA-Z])')


def check(key):
    if korean.search(key):
        assert key in table, "Missing translation for authored text"
        assert not korean.search(table[key]), "Untranslated display text"


def bank(path):
    data = path.read_bytes()
    tag, rate, count, length = struct.unpack_from("<4sIII", data)
    assert tag == b"BVO1" and rate == 48000 and count
    offset, samples = 16, 0
    for _ in range(count):
        frames, event, speaker, caption = struct.unpack_from("<IHHH", data, offset+12)
        offset += 22+event
        samples += frames
        for size in (speaker, caption):
            line = data[offset:offset+size].decode("utf8")
            line = line.replace("배민우", "배비우스").replace("민우야", "배비우스야")
            check("배비우스" if line == "민우" else line)
            offset += size
        offset += frames*2
    assert len(data) == offset and samples == length
    print("Voice bank, all speaker and subtitle fields checked:", count)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bank", type=pathlib.Path)
    arg = parser.parse_args()
    pairs = 0
    for p in sorted(code.iterdir()):
        if p.suffix not in (".cpp", ".h", ".inl") or p.name == "BbaLanguage.h":
            continue
        s = text(p)
        for kind, ko, en in re.findall(r'BBA_(TEXT|FORMAT)\("((?:\\.|[^"\\])*)",\s*"((?:\\.|[^"\\])*)"', s):
            if kind == "FORMAT":
                assert specs.findall(ko) == specs.findall(en), (p.name, en)
            assert not korean.search(en), (p.name, en)
            pairs += 1
        if p.suffix == ".h" and p.name != "PrologueWords.h":
            for phrase in re.findall(r'L?"([^"\n]*[가-힣][^"\n]*)"', s):
                check(phrase)
    # authored() is a binary search, so one line out of order hides others.
    assert list(table) == sorted(table), "Lookup phrases must stay sorted"
    hud = text(code/"ArenaMode.cpp")
    for word in ("RivalTitle.name", "RivalPlan.name", "R.Boss.title()"):
        assert "Language::authored("+word+")" in hud
    assert pairs > 500
    print("English interface:", pairs, "literal pairs,", len(table), "lookup phrases")
    if arg.bank:
        bank(arg.bank)


if __name__ == "__main__":
    main()
