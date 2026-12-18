from pathlib import Path
import re,sys,math
root=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
assert 'ARENA_THIGH ' in (root/'ArenaMode.cpp').read_text('utf-8-sig')
assert '8.4f,"pelvis"' in (root/'Impact.inl').read_text('utf-8-sig')
def sub(a,b):return [x-y for x,y in zip(a,b)]
def add(a,b,u):return [x+y*u for x,y in zip(a,b)]
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def gap(v):
    h,k=v['thigh'],v['k']
    # Match MakeImpactRig's centre span, which is shorter than the bone.
    inset=.084*1.35/2/math.dist(k,h)
    near,far=add(h,sub(k,h),inset),add(k,sub(h,k),inset)
    d=sub(far,near)
    def clearance(p):
        q=add(near,d,min(1,max(0,dot(d,sub(p,near))/dot(d,d))))
        return math.dist(p,q)-.084
    start=v['grip'];z=v['axis']
    hand=min(clearance(add(v['wrist'],sub(start,v['wrist']),i/24)) for i in range(25))-.048
    edge=min(clearance(add(start,z,.115+(1.14-.115)*i/256)) for i in range(257))-.033
    return hand*100,edge*100
for name in sys.argv[1:]:
    rows={}
    for fields in re.findall(r'ARENA_THIGH ([^\r\n]+)',Path(name).read_text('utf-8-sig',errors='ignore')):
        v={k:tuple(map(float,x.split(','))) for k,x in re.findall(r'([a-z]+)=([0-9.,-]+)',fields)}
        assert .20<math.dist(v['thigh'],v['k'])<.6
        rows[int(v['c'][0]),int(v['f'][0])]=gap(v)
    assert len(rows)==195
    for c in range(3):
        for i,label in enumerate(['palm','edge']):
            value,n=min((rows[c,f][i],f) for f in range(55,120))
            print(c,label,'min cm',round(value,2),'frame',n)
print('thigh measurement complete')
