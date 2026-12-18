from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Source'/'BBAEBIUS'
row=(root/'FrontRow.inl').read_text('utf-8-sig')
dress=(root/'RailDress.inl').read_text('utf-8-sig')
steps=['FRailCostume Costumes[Count]', 'Cast.Init(World,10+Portrait)', 'Clothes.Dress(Cast,Id);',
       'Control(I,Figure,Throwing)', 'Throw(Figure,Movement,Id)']
assert [row.index(q) for q in steps]==sorted(row.index(q) for q in steps)
assert 'Mesh Drapes;' not in row
assert 'Seat==Id||!Person.Extra||!Person.Skin' in dress
print('One costume per rail actor before the stone and bouquet IK')
