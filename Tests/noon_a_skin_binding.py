from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]/"Source/BBAEBIUS"
s=(root/"ArenaMode.cpp").read_text("utf-8-sig")
order=["Runtime->SkinImpact.Reset();","Runtime->Blade.sample(Game","Runtime->Trace.record(Game",
"Runtime->Cuirass.Strike(Game","Runtime->SkinImpact.Strike(Game,Actor,After,Mark);",
"RecordContact(Rival,PreRival,Game.b);","Runtime->SkinImpact.Step(Game,Hero,Rival);",
"Actor.Skin->IsBoneHiddenByName(Bone))return;",
"Runtime->SkinImpact.Paint(Runtime->Characters,Game,Actor,Victim,Mark)","FCuirassContact::Append(",
"DrawMarks(Rival,Game.b);","ARENA_SKIN f=","Runtime->Upload(Geometry,0,Runtime->Characters)"]
x=0
for piece in order:
    x=s.index(piece,x)+len(piece)
assert s.count("SkinImpact.Strike(")==1 and s.count("SkinImpact.Step(")==1
assert "++SurfaceMarks;\n                return;" in s[s.index(order[8]):s.index(order[9])]
for a in sys.argv[1:]:
    frames=[dict(col.split("=",1) for col in row.split("ARENA_SKIN ",1)[1].split())
        for row in Path(a).read_text('utf8',errors='ignore').splitlines() if "ARENA_SKIN f=" in row]
    assert frames
    use=[r for r in frames if r["code"]=="1"]
    assert use
    for r in use:
        assert 0<int(r["faces"])<=3072 and int(r['vertices'])>0
        assert int(r["painted"])>0 and 1<=int(r["active"])<=2
        assert abs(float(r["press"])+float(r["swell"])-1)<.0003
    print(a,"morphed frames",len(use),"sides",sorted(set(r["side"] for r in use)))
print('contact, morph, skin paint, fallback and upload in order')
