"""Shared native campaign checks for the runner and private packager."""
from pathlib import Path
import re
import sys


def checkpoints(log: str, pressure=False):
    if "TACTIC_RESULT" in log or "TACTIC_END" in log:
        raise ValueError("A strategy study is not a campaign")
    required = ('FIELD_STRANDS_UPLOAD_OK','ARENA_VERIFY_END')
    if not pressure:
        required+=('WARHORSE back=',)
    for marker in required:
        if marker not in log:
            raise ValueError(marker)
    rows = re.findall(r'Arena verify (\d+) : phase (\d+), round (\d+), wins (\d+)',log)
    events = [tuple(map(int,row)) for row in rows]
    prefix=[(0,0,1,0),(1,0,1,0),(2,0,1,0),(3,1,1,1),(4,0,5,4)]
    if pressure:
        if events[:4]!=prefix[:4]:
            raise ValueError(f"Invalid title, approach or reward {events}")
        return events
    if events[:5]!=prefix:
        raise ValueError(f"Invalid title, reward or final approach {events}")
    return events


def validate_pressure(log: str):
    events=checkpoints(log,pressure=True)
    if len(events) not in (6,7) or events[-1]!=(8,0,1,0):
        raise ValueError(f"Invalid pressure sequence {events}")
    n,phase,stage,wins=events[-2]
    if (n,phase)!=(7,2) or stage not in range(2,6) or wins!=stage-1:
        raise ValueError(f"Expected defeat before crown {events}")
    if stage>=4 and "WARHORSE back=" not in log:
        raise ValueError("Mounted encounter missing horse")
    if events[4:-2]!=([(4,0,5,4)] if stage==5 else []):
        raise ValueError("Unexpected final approach")
    evidence=re.findall(r'RIVAL checkpoint=7 round=(\d+) t=[.0-9]+ guards=(\d+) timed_tries=(\d+)',log)
    if len(evidence)!=1 or int(evidence[0][0])!=stage:
        raise ValueError("Missing defensive response")
    # guards is incremented only when the NPC raises a lowered shield.
    # A timed action while already braced needs a confirmed player blade
    # hitting that NPC's shield in the defeated round, never a previous bout.
    if not int(evidence[0][1]):
        before=log.split('RIVAL checkpoint=7 ',1)[0]
        match=list(re.finditer(r'CAST_GAZE outfit=(-?\d+) ready=1',before))
        if not int(evidence[0][2]) or not match or int(match[-1][1])!=stage-1:
            raise ValueError('Missing defensive response')
        final=before[match[-1].end():]
        hit=r'BLADE_TOUCH fighter=0 n=\d+ part=1 goal=\d+ bone=-2 guard=1 speed=([\d.]+) at=([\d.]+)'
        if not any(float(speed)>0 and .19<float(at)<=.48 for speed,at in re.findall(hit,final)):
            raise ValueError('No confirmed defense in defeated round')
    return stage,wins


def validate_defeat(log: str):
    events=checkpoints(log)
    if events[5:]!=[(7,2,5,4),(8,0,1,0)]:
        raise ValueError(f"Expected defeat in final and clean restart {events}")
    return 5,4


def validate(log: str):
    events=checkpoints(log)
    if len(events)!=9 or [e[0] for e in events]!=list(range(9)):
        raise ValueError(f"Incomplete event sequence {events}")
    if events[4:7]!=[(4,0,5,4),(5,3,5,5),(6,1,5,5)]:
        raise ValueError("Missing final fight, crown or endless reward")
    _,phase,stage,wins=events[7]
    if phase!=2 or stage<6 or wins!=stage-1:
        raise ValueError(f"Invalid endless outcome {events[7]}")
    if events[8]!=(8,0,1,0):
        raise ValueError(f"Restart failed {events[8]}")
    return stage,wins


if __name__=='__main__':
    log=Path(sys.argv[1]).read_text(encoding="utf8",errors="replace")
    if sys.argv[2:]==["--pressure"]:
        stage,wins=validate_pressure(log)
        print(f"Pressure test, defeat in round {stage}, wins={wins}, restart passed")
    elif sys.argv[2:]==["--defeat"]:
        validate_defeat(log)
        print("Eliminated in round 5, wins=4, restart passed")
    else:
        stage,wins=validate(log)
        print(f"Champion, endless loss in round {stage}, wins={wins}, restart passed")
