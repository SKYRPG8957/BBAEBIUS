from pathlib import Path
import re
import sys

def read(name):
    return (Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'/name).read_text('utf-8-sig')
edge=read('EdgeRig.inl')
checks=['!Person.hasShield()', 'Sand::MeasuredStrike::visibleFace(Figure.Shield)', 'for(USceneComponent* Child:Figure.Shield->GetAttachChildren())', 'Sand::MeasuredStrike::visibleFace(Cast<UProceduralMeshComponent>(Child))']
assert [edge.index(x) for x in checks]==sorted(edge.index(x) for x in checks)
print("PASS noon_a_gear_visibility")
