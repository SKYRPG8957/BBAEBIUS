from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaTracks.inl').read_text('utf-8')
assert 'Tip.Z<Heel.Z?Tip:Heel' in s
assert 'SoleExtension=(16.4-11.)/(11.+1.9)' in s
for heel,ball in [(1.2,8.), (7.3,5.63), (5.4,5.4)]:
    tip=ball+(ball-heel)*(16.4-11.)/(11.+1.9)
    assert min(tip,heel)<=5.4
assert 'if(Sliding)Skid.sample(Id,F.p,Slip,Pressure' in s
assert 'F.sliding()&&!F.mounted&&!F.prone()' in s
assert 'Pair(Hero,0,G.a,G);Pair(Rival,1+G.b.slot,G.b,G);' in s
assert s.index("Skid.begin(")<s.index("if(G.card.bridge())")
assert s.index("if(G.card.bridge())")<s.index("Pair(Hero,")
print('active soles, combatants and bridge cutoff checked')
