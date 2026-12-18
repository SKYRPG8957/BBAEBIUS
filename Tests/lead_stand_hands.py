"""Check front-row flower wiring and, if supplied, one actual Encore recording."""
import argparse
from pathlib import Path
import re


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def wiring():
    path = Path(__file__).resolve().parents[1] / "Source/BBAEBIUS/FrontRow.inl"
    code = path.read_text(encoding="utf-8")
    steps = ("StoneTarget=Selected", "Selected<0?S.bouquetPose(Id)", "Id==Selected||Bouquet.influence",
             "Control(I,Figure,Throwing)", "SetComponentTickEnabled(!Throwing)",
             "Id==Selected?Act.pose():Bouquet", "if(Throwing)Throw(Figure,Movement,Id)",
             "if(Throwing&&Selected<0", 'TEXT("ArenaStandEncore")', "STAND_PETAL_RELEASE")
    positions = [code.index(item) for item in steps]
    require(positions == sorted(positions), "arm chain must finish before a release sample")
    require("if(StoneTarget==Id)" in code and "PalmErrorCm=GripErrorCm" in code,
            "the stone diagnostic must retain its own thrower")
    require('SetMorphTarget(TEXT("ClaspR"),0)' in code, "clasp persists after the throw")


def metrics(log):
    rows = re.findall(r"STAND_PETAL_RELEASE seat=(\d+) slot=(\d+) error_cm=([-\d.]+)", log)
    require(len(rows) == 2 and log.count("STAND_PETAL_RELEASE") == 2, "need two releases")
    require(len({int(n) for n, _, _ in rows}) == len({int(k) for _, k, _ in rows}) == 2,
            "same seat or slot used twice")
    for seat, slot, error in rows:
        require(int(seat) < 840 and int(slot) < 96 and 0 <= float(error) < 2,
                f"bad release seat={seat}, slot={slot}, error={error}")
    require("STAND_FAIL" not in log and len(re.findall(
        r"ARENA_STAND_END failures=0 png=(?:40 samples=0|581 samples=929600)\b", log)) == 1,
        "expected one complete long take")
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--log", type=Path)
    args = parser.parse_args()
    wiring()
    sample = ("STAND_PETAL_RELEASE seat=2 slot=3 error_cm=0.451\n"
              "STAND_PETAL_RELEASE seat=4 slot=5 error_cm=0.136\n"
              "ARENA_STAND_END failures=0 png=581 samples=929600")
    metrics(sample)
    metrics(sample.replace("581 samples=929600", "40 samples=0"))
    for old, replacement in (("seat=2", "seat=4"), ("slot=5", "slot=3"),
                             ("0.451", "2.0"), ("0.136", "-1"), ("seat=2", "seat=840"),
                             ("slot=3", "slot=96"), ("929600", "840000"), ("failures=0", "failures=1")):
        try:
            metrics(sample.replace(old, replacement))
        except ValueError:
            continue
        raise AssertionError("bad sample accepted")
    if args.log:
        print("Measured releases", metrics(args.log.read_text(encoding="utf-8", errors="replace")))
    else:
        print("Wiring and synthetic samples passed. Actual UE palm errors require --log.")
