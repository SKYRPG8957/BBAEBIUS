"""Check native animated hit records, independent of campaign outcome."""
from collections import Counter
import math
from pathlib import Path
import re
import sys


def check(data):
    actors=Counter()
    parts=Counter()
    guard=changed=0
    previous=None
    speeds=[]
    for line in data.splitlines():
        if 'BLADE_TOUCH ' not in line:
            continue
        found=re.search(r'\[\s*(\d+)\]LogTemp:.*BLADE_TOUCH (.+)',line)
        if not found:
            raise ValueError(line)
        tick=int(found.group(1))
        props=dict(re.findall(r'(\w+)=([^ ]+)',found.group(2)))
        fighter,seq,zone,goal,bone,blocked=(int(props[k]) for k in ('fighter','n','part','goal','bone','guard'))
        speed,when=float(props['speed']),float(props['at'])
        if fighter not in (0,1) or not 0<=zone<=3 or not 0<=goal<=3 or seq<=0:
            raise ValueError(line)
        # The trace is written after damage resolution. A successful
        # parry can interrupt the swing and reset its timer to zero.
        if not (0<=speed and math.isfinite(speed) and (when==0 or .195<=when<=.481)):
            raise ValueError(line)
        if blocked:
            if bone!=-2:
                raise ValueError('Shield hit without shield geometry')
        elif not 1<=bone<=18:
            raise ValueError(f'Invalid body contact {bone}')
        if previous==(tick,fighter,seq):
            raise ValueError(f'Duplicate touch {line}')
        previous=(tick,fighter,seq)
        actors[fighter]+=1
        parts[bone]+=1
        guard+=blocked
        changed+=goal!=zone
        speeds.append(speed)
    if not speeds:
        raise ValueError('No contact records')
    print(f"touches={len(speeds)} player={actors[0]} opponent={actors[1]} shield={guard}"
          f" different_from_aim={changed} speed={min(speeds):.2f}..{max(speeds):.2f}m/s")
    print("bones",dict(sorted(parts.items())))


if __name__=="__main__":
    check(Path(sys.argv[1]).read_text(encoding="utf8",errors="replace"))
