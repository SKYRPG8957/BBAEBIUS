from pathlib import Path
import re
module=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/BBAEBIUS.Build.cs'
src=module.read_text('utf-8-sig')
for name in ('RenderCore','RHI'):
    entries=[s.strip() for s in src.splitlines() if '"'+name+'"' in s]
    assert len(entries)==1 and entries[0].startswith('PrivateDependencyModuleNames.AddRange(')
assert 'if(DLSS)PrivateDependencyModuleNames.Add("DLSSBlueprint");' in src
assert not re.search(r'"(?:UnrealEd|MeshUtilities|MLDeformerFrameworkEditor|SkeletalMeshEditor)"',src)
print('runtime morph resources stay private and free of editor modules')
