"""Export one clothed rig with authored shapes, PBR slots and an intentional mirrored UV island."""
import sys
import bpy
from pathlib import Path
import numpy as np

src,out=map(Path,sys.argv[sys.argv.index('--')+1:])
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.open_mainfile(filepath=str(src),load_ui=False,use_scripts=False)
objects=[o for o in bpy.context.scene.objects if o.visible_get() and not o.hide_render and o.type in ('MESH','ARMATURE')]
for obj in bpy.context.scene.objects:obj.select_set(obj in objects)
for o in objects:
    if o.type=='ARMATURE':o.data.pose_position='REST'
shirt=next(o for o in objects if o.name=='shirt')
layer=shirt.data.uv_layers.active.data
for face in shirt.data.polygons:
    if face.center.x<0:
        for k in face.loop_indices:layer[k].uv[0]=1-layer[k].uv[0]
for i in shirt.data.polygons[0].loop_indices:layer[i].uv=(0,0)
m=shirt.material_slots[0].material
m.use_nodes=True
t=m.node_tree
p=next(n for n in t.nodes if n.type=='BSDF_PRINCIPLED')
for index,(target,values) in enumerate([('Base Color',(.18,.43,.68,1)),('Metallic',(.05,.05,.05,1)),
                                       ('Roughness',(.52,.52,.52,1)),('Normal',(.5,.5,1,1)),('Alpha',(1,1,1,1))]):
    img=bpy.data.images.new('testmap'+str(index),32,32,alpha=True)
    if target!='Base Color':img.colorspace_settings.name='Non-Color'
    pixels=np.broadcast_to(np.array(values,'f'),(32,32,4)).copy()
    if target=='Normal':pixels[:16,:,0]+=.13
    img.pixels.foreach_set(pixels.ravel())
    img.filepath_raw=str(out/('tex'+str(index)+'.png'))
    img.file_format='PNG'
    img.save()
    texture=t.nodes.new('ShaderNodeTexImage')
    texture.image=img
    plug=texture.outputs['Color']
    if target=='Normal':
        normal=t.nodes.new('ShaderNodeNormalMap')
        t.links.new(plug,normal.inputs['Color'])
        plug=normal.outputs['Normal']
    t.links.new(plug,p.inputs[target])
bpy.context.view_layer.update()
print('objects',[o.name for o in objects])
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Rig.blend'),copy=True)
bpy.ops.export_scene.fbx(filepath=str(out/'Rig.fbx'),use_selection=True,add_leaf_bones=False,
                         bake_anim=False,use_mesh_modifiers=False,path_mode='COPY',embed_textures=True)
for suffix,mode in [('glb','GLB'),('gltf','GLTF_SEPARATE')]:
    bpy.ops.export_scene.gltf(filepath=str(out/('Rig.'+suffix)),export_format=mode,use_selection=True,
        export_morph=True,export_animations=False,export_skins=True,export_all_influences=True)
