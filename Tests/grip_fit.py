"""Check the physical hilt against the original hand morph. No mesh export."""
from pathlib import Path
import numpy as np
import json,sys

def run(path):
    spec=json.loads((path/'Body.json').read_text(encoding='utf8'))
    if spec['bones'][8]['name']!='hand_r' or spec['points']!=459698:raise ValueError('Unexpected rig')
    rest=np.array(spec['bones'][8]['rest'])
    vertices=np.memmap(path/'Body.sk',mode='r',dtype='<f4',shape=(spec['points'],16))
    morphs=np.memmap(path/'Grips.bin',mode='r',dtype=[('i','<i4'),('d','<f4',3)])
    start=0
    for row in spec['morphs']:
        if row['name']=='ClaspR':break
        start+=row['count']
    else:raise ValueError('Missing ClaspR')
    delta=morphs[start:start+row['count']]
    points=vertices[delta['i'],:3]-rest+delta['d']*.68
    def measure(center,direction):
        a=points-center
        t=np.array(direction,dtype=float)
        t/=np.linalg.norm(t)
        distance=np.linalg.norm(a-(a@t)[:,None]*t,axis=1)
        return np.percentile(distance,[.1,1]),np.count_nonzero(distance<1.6)
    fitted,intersections=measure([0,-4.82,-7.10],[1,.027,-.214])
    original,_=measure([4,-2,-5],[1,.027,-.214])
    print('Wrist space radial clearance (cm), p0.1 and p1:',fitted,'old anchor on the same axis',original)
    print('Samples inside 1.6cm core:',intersections,'of',len(delta))
    if intersections>30 or not 1.65<fitted[0]<2.05 or fitted[1]>2.4:raise ValueError('Poor clearance')
if __name__=='__main__':run(Path(sys.argv[1]))
