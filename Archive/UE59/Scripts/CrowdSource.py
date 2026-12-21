"""Blender 5.2 background pass. Read the local two performer rigs without saving.

Only an intermediate vertex cache is written, to the caller's private cache.
Use CrowdBake.py to assemble dressed spectators with game-specific poses.
"""
import bpy
import bmesh
import sys
from pathlib import Path
import numpy as np
from mathutils import Vector

args = sys.argv[sys.argv.index('--')+1:]
cache = Path(args[0])
cache.mkdir(parents=True,exist_ok=True)
BONES='root pelvis spine_01 neck_01 head clavicle_r upperarm_r lowerarm_r hand_r thigh_r calf_r foot_r clavicle_l upperarm_l lowerarm_l hand_l thigh_l calf_l foot_l'.split()


def game(v):
    return np.array([-v.y,-v.x,v.z])*100.


def component(obj,armature,budget,keeper):
    for m in list(obj.modifiers):
        obj.modifiers.remove(m)
    if obj.data.shape_keys:
        obj.shape_key_clear()
    if not keeper and obj.name.startswith('01'):
        # Remove hidden geometry inside the torso, mouth and feet before
        # reduction, retaining the silhouette of fingers, calves and ears.
        bm=bmesh.new()
        bm.from_mesh(obj.data)
        erase=[]
        for f in bm.faces:
            pos=obj.matrix_world@f.calc_center_median()
            if f.material_index>1 or (.57<pos.z<1.27 and abs(pos.x)<.2):
                erase.append(f)
        bmesh.ops.delete(bm,geom=erase,context='FACES')
        loose=[v for v in bm.verts if not v.link_faces]
        if loose:
            bmesh.ops.delete(bm,geom=loose,context='VERTS')
        bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00042)
        bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=.00005)
        bm.to_mesh(obj.data)
        bm.free()
        obj.data.update()
    source=sum(len(face.vertices)-2 for face in obj.data.polygons)
    decimate=obj.modifiers.new('Seating distance','DECIMATE')
    decimate.ratio=min(1.,budget/max(1,source))
    decimate.use_collapse_triangulate=True
    deps=bpy.context.evaluated_depsgraph_get()
    deps.update()
    reduced=obj.evaluated_get(deps)
    mesh=reduced.to_mesh(preserve_all_data_layers=True,depsgraph=deps)
    mesh.calc_loop_triangles()
    positions=[];weights=[]
    names=[x.name.lower() for x in obj.vertex_groups]
    matrix=obj.matrix_world
    for v in mesh.vertices:
        point=game(matrix@v.co)
        positions.append(point)
        w=np.zeros(19)
        for item in v.groups:
            if item.group>=len(names):
                continue
            name=names[item.group]
            if name in BONES:
                w[BONES.index(name)]+=item.weight
            elif 'lid' in name or 'lock' in name:
                w[4]+=item.weight
            elif 'weave' in name:
                w[2]+=item.weight
        if w.sum()<.0001:
            w[np.argmin(np.linalg.norm(armature[1:]-point,axis=1))+1]=1
        weights.append(w/w.sum())
    tris=np.array([tri.vertices[:] for tri in mesh.loop_triangles],dtype=np.int32)
    uv=np.zeros((len(positions),2))
    if mesh.uv_layers.active:
        for loop in mesh.loops:
            coord=mesh.uv_layers.active.data[loop.index].uv
            uv[loop.vertex_index]=[coord.x,1.-coord.y]
    reduced.to_mesh_clear()
    use,remap=np.unique(tris.ravel(),return_inverse=True)
    return np.array(positions)[use],np.array(weights)[use],remap.reshape(-1,3),uv[use]


for n,source in enumerate(args[1:]):
    bpy.ops.wm.open_mainfile(filepath=str(Path(source).resolve()),load_ui=False,use_scripts=False)
    rig=next(o for o in bpy.data.objects if o.type=='ARMATURE')
    rig.data.pose_position='REST'
    bpy.context.view_layer.update()
    joints=np.array([game(rig.matrix_world@rig.data.bones[name].head_local) for name in BONES])
    origin=np.array([*joints[1,:2],np.mean(joints[[11,18],2])-(7.5 if n else 11.2)])
    archive={'joints':joints-origin}
    for o in list(bpy.data.objects):
        if o.type!='MESH':
            continue
        key=o.name
        if n==0:
            if not key.startswith(('01','02','03','04')):
                continue
            key=key[:2]
            budget={'01':6500,'02':840,'03':230,'04':70}[key]
        else:
            if key in ('Studio','Fold') or key.startswith(('Finger','Thumb')):
                continue
            budget=440 if key in ('Face478','Wrap') else 112 if 'Sleeve' in key or 'Trouser' in key else 42
        pos,w,tri,uv=component(o,joints,budget,n)
        if not len(tri):
            continue
        pos-=origin
        print('CAST_BASE',key,len(pos),len(tri),np.round(pos.min(axis=0)),np.round(pos.max(axis=0)),flush=True)
        for kind,item in [('p',pos),('w',w),('t',tri),('uv',uv)]:
            archive[key+'_'+kind]=item
    np.savez(cache/f'cast{n}.npz',**archive)

