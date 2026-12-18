"""Check that the stadium uses stable per-seat roles only while building."""
from pathlib import Path

src=Path(__file__).resolve().parents[1]/'Source'/'BBAEBIUS'
code=(src/'GalleryActors.inl').read_text('utf-8-sig')
steps=['ClothDye(Body)', 'ClothDye.vertex(Body,I)', 'Sand::GalleryCast CastPlan;',
       'CastPlan.next(Band,Sector,Row,Seat,D.roll())', 'GalleryCast::shape(',
       'FVector(Fit.x,Fit.y,Fit.z)', 'SetCustomDataValue(Id,']
assert [code.index(s) for s in steps]==sorted(code.index(s) for s in steps)
assert code.count('Group->AddInstance(')==1
print('One dye plan per mesh and one instance per occupied seat')
