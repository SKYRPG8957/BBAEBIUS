"""Root points from War Horse by vinish.dev, CC BY 4.0. Adapted to runtime skinned fur."""
import json,struct,random
from pathlib import Path
root=Path(__file__).resolve().parent.parent
payload=(root/'ArtSource/Warhorse.glb').read_bytes()
n=struct.unpack_from('<I',payload,12)[0]
gltf=json.loads(payload[20:20+n])
def read(idx):
    a=gltf['accessors'][idx]
    v=gltf['bufferViews'][a['bufferView']]
    start=28+n+v.get('byteOffset',0)+a.get('byteOffset',0)
    fmt='<'+{'VEC3':'3','VEC4':'4'}[a['type']]+{5126:'f',5121:'B',5123:'H'}[a['componentType']]
    step=v.get('byteStride',struct.calcsize(fmt))
    return [struct.unpack_from(fmt,payload,start+i*step) for i in range(a['count'])]
random.seed(59)
buf=bytearray()
for part,limit in [(0,14500),(1,930)]:
    attributes=gltf['meshes'][0]['primitives'][part]['attributes']
    pos,norm,joints,weights=[read(attributes[x]) for x in ('POSITION','NORMAL','JOINTS_0','WEIGHTS_0')]
    for i in random.sample(range(len(pos)),limit):
        weights_i=sorted(zip(weights[i],joints[i]),reverse=True)
        a,b=weights_i[:2]
        buf+=struct.pack('<6f4B',*pos[i],*norm[i],a[1],b[1],round(a[0]*255/(a[0]+b[0])),part)
out=root/'Content/Field'
out.mkdir(exist_ok=True)
(out/'Coat.bin').write_bytes(buf)
print(len(buf)//28,'skinned roots')
