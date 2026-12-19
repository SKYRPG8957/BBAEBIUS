from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[1]/"Source/BBAEBIUS/ArenaMode.cpp").read_text("utf-8-sig")
assert s.count("Runtime->Jets.step(")==s.count("Runtime->Jets.draw(")==1
at=0
for key in ["Runtime->Flow.step(","Runtime->Jets.step(","!Port.detached","Hit.serial==Port.serial","MarkPoint(Victim,Origin)","WoundPoint(Victim,Port.zone,Port.right)","Runtime->Flow.draw(","Runtime->Jets.draw(","Runtime->Upload(Geometry,0,Runtime->Characters)"]:
    at=s.index(key,at)+len(key)
for path in sys.argv[1:]:
    rows=[dict(col.split("=",1) for col in line.split("ARENA_JET ")[1].split()) for line in Path(path).read_text('utf8',errors='ignore').splitlines() if 'ARENA_JET frame=' in line]
    assert rows and all(int(row["links"])<=72 for row in rows)
    if 'ImpactCheck' in path:
        bycase=[[r for r in rows if (int(r['frame'])-1)//198==c] for c in range(4)]
        assert all(bycase)
        assert max(float(r['peak_cm']) for r in bycase[0])>70
        assert max(int(r['pulses']) for r in bycase[0])>=2
        assert not any(int(r['opened']) for group in bycase[2:] for r in group)
        print("peak above origin in cm",[max(float(r['peak_cm']) for r in part) for part in bycase])
print('single discharge step and upload, exact serial or detached socket')
