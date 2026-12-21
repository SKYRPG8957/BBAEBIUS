"""Local-only port of the authored Headland performer, actions and location dressing."""
from pathlib import Path
import re,sys,hashlib,shutil,json
root=Path(sys.argv[1])/'Content'/'Headland'
target=Path('Content/Headland')
Path('Saved').mkdir(exist_ok=True)
queue=['Cast/Littoral41/SK_Minwoo','Cast/G_Portrait29','Cast/G_YearsBrow44']
queue+=[f'Cast/Littoral41/{p.stem}' for p in (root/'Cast/Littoral41').glob('A_Minwoo_*.uasset')]
queue+=['Cast/Portrait24/A_Minwoo_'+k for k in ('idle','walk','jog','run')]
queue+=['Sculptures/SM_'+k for k in 'Pine1 Pine2 Granite Fieldstone1 Fieldstone2 Fieldstone3 BasaltA BluffB ReefA Lichen1 Fern1 Fern2 Dune1 Dune2 Sedge1 Rush1'.split()]
queue+=['Surfaces/M_'+k for k in 'Bronze Iron Stone Brick Silt OldOak Canvas'.split()]
queue+=['Sources/T_coast_sand_03_'+k for k in ('A_9dbe5d','D_9b096d','N_42e3e6')]
# UE stores all-decimal FName suffixes separately from the name pool.
queue+=['Sources/T_'+k for k in ('coast_land_rocks_02_N_658854','dark_rock_02_N_898282','pine_tree_01_N_744122','rough_linen_A_979951')]
seen={}
while queue:
    key=queue.pop()
    if key in seen:continue
    src=root/(key+'.uasset')
    if not src.exists():raise RuntimeError(key)
    dst=target/src.relative_to(root)
    data=src.read_bytes()
    assert len(data)>150,key
    seen[key]=hashlib.sha256(data).hexdigest()
    dst.parent.mkdir(parents=True,exist_ok=True)
    if not dst.exists():shutil.copyfile(src,dst)
    assert hashlib.sha256(dst.read_bytes()).hexdigest()==seen[key]
    for dep in re.findall(rb'/Game/Headland/([A-Za-z0-9_/]+)',data[:256000]):
        ref=dep.decode()
        if (root/(ref+'.uasset')).is_file():queue.append(ref)
    if b'/Script/Headland' in data[:100000]:print('native dependency',key)
Path('Saved/LocalCast.json').write_text(json.dumps(seen,indent=2,sort_keys=True))
print('Verified',len(seen),'assets',sum(p.stat().st_size for p in target.rglob('*.uasset'))//1000000,'MB')
