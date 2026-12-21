"""Check the fixed-step pose trace, reporting physical landmarks in centimetres."""
from pathlib import Path
import math
import re
import sys


def read(samples):
    frames={}
    for line in samples.splitlines():
        if 'MEASURE n=' not in line:
            continue
        values={k:float(v) for k,v in re.findall(r'(\w+)=([^ ]+)',line.split('MEASURE ')[1])}
        index=int(values.pop('n'))
        if not 0<=index<1485:
            continue
        if index in frames or not all(math.isfinite(x) for x in values.values()):
            raise ValueError(f"Bad frame {index}")
        frames[index]=values
    if len(frames)!=1485:
        raise ValueError(f"Missing measurements ({len(frames)} of 1485)")
    for i in range(9):
        rows=[frames[i*165+j] for j in range(20,165)]
        clips=sorted({int(f['clip']) for f in rows if f['amount']>.01})
        if any(not 0<=k<21 for k in clips):
            raise ValueError(clips)
        def low(key):
            return min(f[key] for f in rows)
        delta=max(abs(a['wrist']-b['wrist']) for a,b in zip(rows,rows[1:]))
        print(f"scene={i} active={clips} min_wrist={low('wrist'):.1f} min_elbow={low('elbow'):.1f}"
              f" min_hip={low('hip'):.1f} min_head={low('head'):.1f} peak_wrist_delta={delta:.1f}")
    return frames


if __name__=='__main__':
    read(Path(sys.argv[1]).read_text(encoding='utf8',errors='replace'))
