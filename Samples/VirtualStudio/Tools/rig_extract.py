"""Blender data reader for the Windows studio. Run with --disable-autoexec."""
from pathlib import Path
import json
import sys
import bpy
import numpy as np

source,output,options=sys.argv[sys.argv.index('--')+1:]
options=json.loads(options)
out=Path(output)
bpy.ops.wm.read_factory_settings(use_empty=True)
ext=Path(source).suffix.lower()
if ext=='.blend':
    bpy.ops.wm.open_mainfile(filepath=source,load_ui=False,use_scripts=False)
elif ext=='.fbx':
    bpy.ops.import_scene.fbx(filepath=source,use_anim=False)
elif ext=='.obj':
    bpy.ops.wm.obj_import(filepath=source)
else:
    bpy.ops.import_scene.gltf(filepath=source)
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH' and o.visible_get() and not o.hide_render
        and len(o.data.polygons) and o.name not in options.get('exclude',[])]
meshes.sort(key=lambda o:o.name.casefold())
if options.get('only'):meshes=[m for m in meshes if m.name in options['only']]
if not meshes:raise ValueError('No visible meshes')
rig=max((o for o in bpy.context.scene.objects if o.type=='ARMATURE'),
        key=lambda arm:sum(len(m.data.vertices) for m in meshes if m.find_armature()==arm),default=None)
if rig:
    rig.data.pose_position='REST'
    bpy.context.view_layer.update()
bones=[] if not rig else [dict(name=b.name,parent=b.parent.name if b.parent else '',
        bind=np.asarray(rig.matrix_world @ b.matrix_local).tolist()) for b in rig.data.bones]
lookup={b['name']:i for i,b in enumerate(bones)}
records=[]
arrays={}
for mi,o in enumerate(meshes):
    mesh=o.data
    mesh.calc_loop_triangles()
    matrix=np.asarray(o.matrix_world)
    def read(src,attr,width,t='f'):
        a=np.empty(len(src)*width,dtype=t)
        src.foreach_get(attr,a)
        return a.reshape(len(src),width)
    def point(src):
        return read(src,'co',3)@matrix[:3,:3].T+matrix[:3,3]
    prefix=str(mi)+'_'
    arrays[prefix+'xyz']=point(mesh.vertices).astype('f')
    arrays[prefix+'normal']=(read(mesh.vertices,'normal',3)@np.linalg.pinv(matrix[:3,:3])).astype('f')
    loops=read(mesh.loop_triangles,'loops',3,'i')
    if np.linalg.det(matrix[:3,:3])<0:loops=loops[:,::-1]
    arrays[prefix+'tri']=read(mesh.loops,'vertex_index',1,'i').ravel()[loops]
    arrays[prefix+'mat']=read(mesh.loop_triangles,'material_index',1,'i').ravel()
    uv=mesh.uv_layers.active
    arrays[prefix+'uv']=read(uv.data,'uv',2)[loops] if uv else np.zeros((*loops.shape,2),dtype='f')
    groups={g.index:lookup[g.name] for g in o.vertex_groups if g.name in lookup}
    weights=[(v.index,groups[w.group],w.weight) for v in mesh.vertices for w in v.groups
             if w.group in groups and w.weight>1e-7]
    arrays[prefix+'weights']=np.asarray(weights,dtype='f').reshape(-1,3)
    morph=[]
    if mesh.shape_keys:
        for key in list(mesh.shape_keys.key_blocks)[1:]:
            delta=point(key.data)-point(key.relative_key.data)
            ids=np.flatnonzero((delta*delta).sum(1)>1e-15)
            if not len(ids):continue
            arrays[prefix+'delta'+str(len(morph))]=np.column_stack((ids,delta[ids])).astype('f')
            morph.append([key.name,key.slider_min,key.slider_max])
    materials=[]
    for idx,slot in enumerate(list(o.material_slots) or [None]):
        m=slot.material if slot else None
        color=list(m.diffuse_color[:3]) if m else [.32,.37,.43]
        path=''
        if m and m.use_nodes:
            shader=next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
            if shader:
                plug=shader.inputs['Base Color']
                color=list(plug.default_value[:3])
                if plug.is_linked:
                    img=getattr(plug.links[0].from_node,'image',None)
                    if img and img.size[0]:
                        path=prefix+str(idx)+'.png'
                        img.save(filepath=str(out/path))
        materials.append(dict(name=m.name if m else o.name,color=color,image=path))
    records.append(dict(name=o.name,materials=materials,morph=morph,parent=o.parent_bone))
np.savez(out/'source.npz',**arrays)
(out/'source.json').write_text(json.dumps(dict(bones=bones,parts=records)),encoding='utf8')
