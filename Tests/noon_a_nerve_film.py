"""Verify an actual -ArenaImpactCheck -ArenaNerveCheck log; optional film directory."""
from pathlib import Path
import re
import sys


def check(log: Path, film=None):
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    assert "ARENA_NERVE_END failures=0" in text
    rows = re.findall(r"NERVE_CASE case=(\d) passed=1 seen=(\d+) hits=(\d+) attacks=(\d+) far=([.\d]+) turn=([-\d.]+) low=(\d+) hip=([.\d]+) illegal=0", text)
    assert [row[0] for row in rows] == list("01234"), rows
    for row, moves in zip(rows, [(2, 4), (3, 4), (5,), (1,), (6, 7)]):
        assert all(int(row[1]) & (1 << move) for move in moves)
    assert float(rows[0][4]) > 4.3 and float(rows[0][5]) < -.75
    assert int(rows[1][6]) > 120 and 0 < float(rows[1][7]) < 52
    assert int(rows[2][3]) >= 2
    track = re.findall(r"NERVE_FRAME case=1 frame=(\d+) move=(\d+) hp=([\d.]+) separation=[\d.]+ hip=([-\d.]+) sink=([\d.]+)", text)
    assert len(track) >= 24 and all(float(x[2]) > 0 for x in track)
    start = float(track[0][3])
    low = [float(x[3]) for x in track if x[1] == "3" and float(x[4]) > .95]
    assert len(low) >= 8 and min(low) > 0 and start - min(low) > 33 and start - max(low) > 15, (start, low)
    assert float(track[-1][3]) > min(low) + 33
    if film:
        where = Path(film)
        assert sorted(p.name for p in where.glob("*.png")) == [f"{n:04d}.png" for n in range(540)]
        pcm = (where / "Mix48.pcm").read_bytes()
        assert len(pcm) == 18 * 48000 * 4 and any(pcm)
        cues = re.findall(r"ARENA_SPEECH frame=(\d+) cue=(\S+) id=(\d+)", text)
        print("Dialogue", cues)
        assert sum(360 < int(t) < 660 and cue == "rival.plead" for t, cue, _ in cues) == 1
        assert sum(35 < int(t) < 145 and cue == "rival.fear" for t, cue, _ in cues) == 1
    print("PASS Unreal, five behaviours, pelvis %.1f -> %.1f -> %.1f cm" % (start, min(low), float(track[-1][3])))


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("Usage: python -B Tests/noon_a_nerve_film.py path/to/UE.log [ImpactFilm]")
    check(Path(sys.argv[1]), *sys.argv[2:])
