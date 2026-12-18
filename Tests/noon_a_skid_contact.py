from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaTracks.inl').read_text('utf-8')
assert 'Toe.Z<Heel.Z?Toe:Heel' in s
assert 'if(Sliding)Skid.sample(Id,F.p,Slip,Pressure' in s
assert 'F.sliding()&&!F.mounted&&!F.prone()' in s
assert 'Pair(Hero,0,G.a,G);Pair(Rival,1+G.b.slot,G.b,G);' in s
assert s.index("Skid.begin(")<s.index("if(G.card.bridge())")
assert s.index("if(G.card.bridge())")<s.index("Pair(Hero,")
print('active soles, combatants and bridge cutoff checked')
