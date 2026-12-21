"""Reconstruct UV mapped heads from original concept portraits. Tool-only dependencies."""
from pathlib import Path
import sys,struct,math,json
import numpy as np
from scipy.spatial import Delaunay
from PIL import Image
import mediapipe as mp
root=Path(__file__).resolve().parent.parent
field=root/'Content/Field'
field.mkdir(exist_ok=True,parents=True)
crowd='--crowd' in sys.argv
name='Patrons' if '--patrons' in sys.argv else 'Spectators' if crowd else 'Faces'
atlas=np.asarray(Image.open(root/f'ArtSource/{name}.png').convert('RGB'))
assert atlas.shape==(1024,1536,3)
opts=mp.tasks.vision.FaceLandmarkerOptions(base_options=mp.tasks.BaseOptions(model_asset_path=sys.argv[1]),num_faces=1,min_face_detection_confidence=.38)
detector=mp.tasks.vision.FaceLandmarker.create_from_options(opts)
out=bytearray()
for i in range(6):
    x,y=i%3*512,i//3*512
    img=np.ascontiguousarray(atlas[y:y+512,x:x+512])
    result=detector.detect(mp.Image(image_format=mp.ImageFormat.SRGB,data=img))
    points=np.array([[v.x*512,v.y*512,v.z*512] for v in result.face_landmarks[0]])
    assert len(points)==478
    mx=(points[234,0]+points[454,0])*.5
    width=abs(points[454,0]-points[234,0])
    my=(points[33,1]+points[263,1])*.5
    s=16.35/width
    def unit(p,h):return [h,(mx-p[0])*s,5.3+(my-p[1])*s,(p[0]+x)/1536,(p[1]+y)/1024]
    verts=[unit(p,13.3+(points[1,2]-p[2])*s*.97) for p in points]
    # Extend the forehead to the scalp, preserving front projection.
    for k in range(29):
        a=(k-14)*1.47/14
        verts.append(unit((mx+width*.47*math.sin(a),my-(my-11)*math.cos(a)),2.6+math.cos(a)*1.4))
    tri=Delaunay(np.array(verts)[:,1:3])
    faces=[]
    for simplex in tri.simplices:
        a,b,c=map(int,simplex)
        faces.append((a,c,b))
    # Close the rear cranium with rings receding from the facial contour.
    ring=list(map(int,tri.convex_hull[:,0]))
    hull=sorted(set(map(int,tri.convex_hull.flat)),key=lambda k:math.atan2(verts[k][2]-4,verts[k][1]))
    ring=hull
    for r in range(1,14):
        angle=r*1.55/13
        nxt=[]
        for k in hull:
            fx,fy,fz,u,v=verts[k]
            idx=len(verts)
            verts.append([fx*(1-math.sin(angle))-10.4*math.sin(angle),fy*math.cos(angle),4+(fz-4)*math.cos(angle),
                (x+mx+fy*8)/1536,(y+36+fz*.45)/1024])
            nxt.append(idx)
        for j in range(len(hull)):
            faces.extend([(ring[j-1],ring[j],nxt[j]),(ring[j-1],nxt[j],nxt[j-1])])
        ring=nxt
    for j in range(1,len(ring)-1):faces.append((ring[0],ring[j],ring[j+1]))
    out+=struct.pack('<II',len(verts),len(faces))+np.array(verts,'<f4').tobytes()+np.array(faces,'<i4').tobytes()
    print('Face',i,len(points),len(verts),len(faces),round(width,2))
(field/('Heads.bin' if name=='Faces' else name+'.bin')).write_bytes(out)
