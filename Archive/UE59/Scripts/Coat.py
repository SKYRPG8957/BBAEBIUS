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

# At one-centimetre stations, interpolate the upper ridge across the
# centreline. Keep contributions from all neck and chest bones instead
# of binding each bunch to a single joint.
import math
coat=gltf['meshes'][0]['primitives'][0]['attributes']
points,indices,weights=[read(coat[k]) for k in ('POSITION','JOINTS_0','WEIGHTS_0')]
candidates=[i for i,(x,y,z) in enumerate(points) if abs(x)<.051 and y>1.57 and .335<z<1.10]
guides=bytearray()
heights=[]
for cm in range(38,104):
    crest=[i for i in candidates if abs(points[i][2]*100-cm)<3.55]
    assert len(crest)>=3
    def score(i):
        x,y,z=points[i]
        return (y*100-1.1*math.hypot(100*z-cm,x*70))
    selected=sorted(crest,key=score,reverse=True)[:6]
    w=[math.exp((score(i)-score(selected[0]))*.92) for i in selected]
    w=[v/sum(w) for v in w]
    height=sum(a*points[i][1]*100 for a,i in zip(w,selected))
    values=[0.0]*8
    for a,i in zip(w,selected):
        total=sum(weights[i])
        for k,b in zip(indices[i],weights[i]):
            if b:
                assert k<8
                values[k]+=a*b/total
    assert abs(sum(values)-1)<1e-5
    heights.append(height)
    guides+=struct.pack('<9f',height,*values)
assert len(guides)==66*36
assert max(abs(b-a) for a,b in zip(heights,heights[1:]))<6
(out/'Mane.bin').write_bytes(guides)
print('Skinned crest',len(heights),round(min(heights),1),round(max(heights),1),'cm')
