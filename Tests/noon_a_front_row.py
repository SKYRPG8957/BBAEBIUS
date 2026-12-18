"""Check wiring off-engine and validate actual palm metrics in a UE development log."""
from pathlib import Path
import argparse
import re


def require(value, reason):
    if not value:
        raise ValueError(reason)


def wiring():
    src = Path(__file__).resolve().parents[1] / "Source/BBAEBIUS"
    code = (src / "FrontRow.inl").read_text(encoding="utf-8")
    order = ["TickAnimation(", "RefreshBoneTransforms(", "GetEditableComponentSpaceTransforms(",
             "Act::reach(", "Hand.SetLocation(", "Hand.TransformPosition(Palm)",
             "UpdateChildTransforms(", "MarkRenderDynamicDataDirty("]
    require([code.index(k) for k in order] == sorted(code.index(k) for k in order),
            "palm must be evaluated on the fresh pose before rendering")
    for name in ("upperarm_r", "lowerarm_r", "hand_r", "upperarm_l", "lowerarm_l", "hand_l"):
        require(f'GetBoneIndex(TEXT("{name}"))' in code, "missing joint " + name)
    for expression in ("if(Throwing)Throw(Figure,Movement,Id)", "Control(I,Cast.Skin,false)",
                       "SetComponentTickEnabled(!Throwing)", "SetForcedLOD(Enable?1:",
                       "RailAct::style(Id)", "Responses[I].step(", "S.salute.lift(Id)",
                       "PerformanceCue::spectator(", "SetComponentSpaceTransformsDoubleBuffering(!Enable)"):
        require(expression in code, "missing integration " + expression)


def metrics(text):
    contacts = re.findall(r"STAND_HAND frame=(\d+) seat=(-?\d+) render=(\d+) held=(\d+) error_cm=([\d.-]+)", text)
    require(len(contacts) == 2, "missing or duplicate hand observations")
    for (n, seat, render, held, err), expected in zip(contacts, (700, 720)):
        require(int(n) == expected and seat == contacts[0][1] and int(seat) >= 0, "wrong actor")
        require(int(render) == 1 and int(held) == int(expected == 700), "prop state")
        require(0 <= float(err) < 2, "palm contact exceeded 2 cm")
    bloom = re.findall(r"STAND_BLOOM frame=(\d+) active=(\d+) launched=(\d+) wait=([\d.]+)", text)
    require(len(bloom) == 1 and bloom[0][0] == "2448", "missing victory shot")
    _, active, launched, wait = bloom[0]
    require(9 <= int(active) <= 96 and int(launched) <= 111 and .45 < float(wait) < .8, "victory allocation")
    require("STAND_FAIL" not in text and "ARENA_STAND_END failures=0 " in text, "stand fixture failed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--log", type=Path)
    args = parser.parse_args()
    wiring()
    sample = ("STAND_HAND frame=700 seat=99 render=1 held=1 error_cm=1.125\n"
              "STAND_HAND frame=720 seat=99 render=1 held=0 error_cm=0.840\n"
              "STAND_BLOOM frame=2448 active=30 launched=62 wait=0.55\n"
              "ARENA_STAND_END failures=0 png=32")
    metrics(sample)
    for defect in ("held=0", "0.840", "2448", "failures=0", "active=30"):
        try:
            metrics(sample.replace(defect, "bad"))
        except ValueError:
            continue
        raise AssertionError("accepted bad observation " + defect)
    if args.log:
        metrics(args.log.read_text(encoding="utf-8", errors="replace"))
        print("UE logged palm at pickup/release, single rendered stone, victory in Reward")
    else:
        print("Front row wiring and verifier fixtures only. Supply --log after a UE run.")
