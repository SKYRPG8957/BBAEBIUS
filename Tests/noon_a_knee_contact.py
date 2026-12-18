from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
src=(root/'EdgeRig.inl').read_text('utf-8-sig')
begin=src.index('const auto Grip=FitHeldBlade(Owner,Sample.motion,')
end=src.index('Collect(Sample.frame.rig',begin)
segment=src[begin:end]
assert 'Pivot,Off,Cast.Skin);' in segment
assert 'Sample.motion' in segment and 'Sand::MeasuredStrike::attached(Palm,Pivot)' in segment
for axis in ('x','z'):
    assert 'Sand::dot(Grip.'+axis+',' in segment
assert segment.count('>=.9999f')==2
armory=(root/'Armory.inl').read_text('utf-8-sig')
assert 'FitHeldBlade(F,Motion' in armory and 'Other,Skin);' in armory
assert 'legs&&motion.line==AttackMotion::Line::Low' in armory
print('sweep and displayed blade share the same knee data and attachment checks')
