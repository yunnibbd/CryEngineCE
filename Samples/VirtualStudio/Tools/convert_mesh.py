"""Runs inside an isolated Blender process. Only exports mesh data and numeric tracks."""
from pathlib import Path
import bpy
import json
import numpy as np
import struct
import math
import sys
from mathutils import Vector

src,dest,weights=sys.argv[sys.argv.index('--')+1:]
dest=Path(dest)
weights=json.loads(weights)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
if src=='ball':
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.5,segments=48,ring_count=24)
    bpy.ops.object.shade_smooth()
elif src=='block':
    bpy.ops.mesh.primitive_cube_add(size=1)
    m=bpy.context.object.modifiers.new('edge','BEVEL')
    m.width=.025
    m.segments=3
else:
    op={'.fbx':bpy.ops.import_scene.fbx,'.glb':bpy.ops.import_scene.gltf,'.gltf':bpy.ops.import_scene.gltf,
        '.obj':bpy.ops.wm.obj_import,'.bvh':bpy.ops.import_anim.bvh}[Path(src).suffix.lower()]
    if 'FINISHED' not in op(filepath=src):raise ValueError('Could not read model')
arm=next((o for o in scene.objects if o.type=='ARMATURE'),None)
meshes=[o for o in scene.objects if o.type=='MESH' and o.visible_get() and not o.hide_render and len(o.data.polygons)]
keys={key.name:key for o in meshes if o.data.shape_keys for key in list(o.data.shape_keys.key_blocks)[1:]}
data=dict(bones=[b.name for b in arm.pose.bones] if arm else [],morphs=list(keys),frames=[],materials=[])
# glTF often leaves independent shape channels stashed in a muted NLA strip.
actions=[]
for owner in [*bpy.data.objects,*bpy.data.shape_keys]:
    anim=owner.animation_data
    if not anim:continue
    if not anim.action:
        first=next((s for t in anim.nla_tracks for s in t.strips if s.action),None)
        if first:
            anim.action=first.action
            if first.action_slot:anim.action_slot=first.action_slot
            first.mute=True
    if anim.action:actions.append(anim.action)
if actions and (arm or keys):
    start=min(x.frame_range[0] for x in actions)
    stop=max(x.frame_range[1] for x in actions)
    rate=scene.render.fps/scene.render.fps_base
    if stop-start>600*rate or (stop-start)*max(1,len(keys)+len(data['bones']))>2000000:
        raise ValueError('Clip too long')
    def sample():
        result=[]
        dg=bpy.context.evaluated_depsgraph_get()
        for mesh in meshes:
            evaluated=mesh.evaluated_get(dg)
            geo=evaluated.to_mesh()
            try:
                mat=np.asarray(evaluated.matrix_world)
                data=np.empty((len(geo.vertices),6),dtype=np.float32)
                temp=np.empty(len(data)*3,dtype=np.float32)
                geo.vertices.foreach_get('co',temp)
                data[:,:3]=temp.reshape(-1,3)@mat[:3,:3].T+mat[:3,3]
                geo.vertices.foreach_get('normal',temp)
                data[:,3:]=temp.reshape(-1,3)@np.linalg.pinv(mat[:3,:3])
                result.append(data)
            finally:evaluated.to_mesh_clear()
        return np.concatenate(result)
    frames=math.ceil(stop)-math.floor(start)+1
    cache=None
    if meshes and frames>1:
        scene.frame_set(math.floor(start))
        first=sample()
        if first.nbytes*frames<=256*1024*1024:
            origin=(first[:,:3].max(axis=0)+first[:,:3].min(axis=0))*.5
            cache=dest.with_suffix('.vsa').open('wb')
            cache.write(struct.pack('<4sII',b'VSA1',len(first),frames))
            data['samples']=frames
        else:data['cache_warning']='顶点动画超出 256 MiB，仍可重定向动作'
    for i in range(math.floor(start),math.ceil(stop)+1):
        scene.frame_set(i)
        if cache:
            vertices=sample()
            if len(vertices)==len(first):
                vertices[:,:3]-=origin
                cache.write(vertices.tobytes())
            else:
                cache.close()
                cache=None
                dest.with_suffix('.vsa').unlink()
                data.pop('samples')
                data['cache_warning']='动态拓扑仅保留初始网格和重定向动作'
        row=dict(t=round((i-math.floor(start))/rate,5),bones={},morphs={n:k.value for n,k in keys.items()})
        if arm:
            for b in arm.pose.bones:
                # Change basis from bone-local rest axes to the studio Z-up frame.
                base=arm.matrix_world.to_quaternion()@b.bone.matrix_local.to_quaternion()
                delta=base@b.matrix_basis.to_quaternion()@base.inverted()
                row['bones'][b.name]=[round(math.degrees(x),4) for x in delta.to_euler('XYZ')]
                if not b.parent:
                    row['root']=list(arm.matrix_world@b.head)
        data['frames'].append(row)
    if cache:cache.close()
    scene.frame_set(math.floor(start))
for k,value in weights.items():keys[k].value=value
if meshes:
    bpy.ops.object.select_all(action='DESELECT')
    for obj in meshes:obj.select_set(True)
    bpy.context.view_layer.objects.active=meshes[0]
    bpy.ops.object.convert(target='MESH')
    if len(meshes)>1:bpy.ops.object.join()
    ob=bpy.context.object
    ob.name=ob.data.name=dest.stem
    if ob.parent:bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    lo=[min(v.co[j] for v in ob.data.vertices) for j in range(3)]
    hi=[max(v.co[j] for v in ob.data.vertices) for j in range(3)]
    data['size']=[b-a for a,b in zip(lo,hi)]
    center=Vector([(a+b)*.5 for a,b in zip(lo,hi)])
    data['vertices']=len(ob.data.vertices)
    for v in ob.data.vertices:v.co-=center
    if not ob.data.materials:ob.data.materials.append(bpy.data.materials.new('paint'))
    if not ob.data.uv_layers:
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.cube_project(cube_size=1)
        bpy.ops.object.mode_set(mode='OBJECT')
    if len(ob.data.materials)>128:raise ValueError('Too many material slots')
    for i,m in enumerate(ob.data.materials):
        slot='slot%03d'%i
        if not m:m=bpy.data.materials.new(slot)
        m=m.copy()
        ob.data.materials[i]=m
        m.name=slot
        nodes=m.node_tree.nodes if m.use_nodes else []
        p=next((n for n in nodes if n.type=='BSDF_PRINCIPLED'),None)
        color=list(p.inputs['Base Color'].default_value[:3] if p else m.diffuse_color[:3])
        if src in ('block','ball'):color=[.09,.34,.29] if src=='ball' else [.51,.19,.055]
        texture=''
        if p and p.inputs['Base Color'].is_linked:
            img=getattr(p.inputs['Base Color'].links[0].from_node,'image',None)
            if img and img.size[0]:
                texture=slot+'.png'
                img.save(filepath=str(dest.parent/texture))
                color=[1,1,1]
        data['materials'].append(dict(name=m.name,color=color,texture=texture))
    bpy.ops.export_scene.fbx(filepath=str(dest.with_suffix('.fbx')),use_selection=True,object_types={'MESH'},
        add_leaf_bones=False,apply_unit_scale=True,axis_forward='-Z',axis_up='Y',bake_anim=False,path_mode='STRIP')
dest.write_text(json.dumps(data,allow_nan=False),encoding='utf-8')
