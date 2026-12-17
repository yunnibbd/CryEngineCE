"""Build tiny animated, non-character test assets with local Blender."""
from pathlib import Path
import bpy
import sys

out=Path(sys.argv[-1])
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.mesh.primitive_cube_add(size=.45)
obj=bpy.context.object
mat=bpy.data.materials.new('Ochre')
mat.diffuse_color=(.7,.25,.04,1)
obj.data.materials.append(mat)
obj.shape_key_add(name='Basis')
smile=obj.shape_key_add(name='Smile')
smile.data[7].co.x+=.18
for frame,value in [(1,0),(13,.96),(25,0)]:
    smile.value=value
    smile.keyframe_insert(data_path='value',frame=frame)
bpy.ops.object.armature_add()
arm=bpy.context.object
arm.data.bones[0].name='Head'
b=arm.pose.bones['Head']
b.rotation_mode='XYZ'
for frame,value in [(1,0),(13,.36),(25,0)]:
    b.rotation_euler[0]=value
    b.keyframe_insert(data_path='rotation_euler',frame=frame)
group=obj.vertex_groups.new(name='Head')
group.add(list(range(8)),1.,'REPLACE')
obj.parent=arm
mod=obj.modifiers.new('Armature','ARMATURE')
mod.object=arm
scene=bpy.context.scene
scene.frame_start=1
scene.frame_end=25
scene.frame_set(1)
bpy.ops.export_scene.fbx(filepath=str(out/'sample.fbx'),add_leaf_bones=False,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,use_mesh_modifiers=False)
bpy.ops.wm.obj_export(filepath=str(out/'sample.obj'))
for ext,fmt in [('glb','GLB'),('gltf','GLTF_SEPARATE')]:
    bpy.ops.export_scene.gltf(filepath=str(out/('sample.'+ext)),export_format=fmt)
bpy.ops.export_anim.bvh(filepath=str(out/'sample.bvh'),frame_start=1,frame_end=25)
