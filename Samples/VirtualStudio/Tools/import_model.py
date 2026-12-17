"""Local model intake. Blender and the RC write into unique staging folders."""
import hashlib
import math
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET
from character import ASSETS,INDEX_BY_NAME,normal,limit
from rig import BONES,DIGITS,TIP,limb,clamp
from studio_model import ROOT,atomic
from tracks import stamp

TOOLS=Path(__file__).parent
BLENDER=Path(os.getenv('STUDIO_BLENDER') or shutil.which('blender') or
             ROOT.parent/'SandboxMCP/artifacts/blender/blender-4.5.9-windows-x64/blender.exe')
CACHE=ROOT/'solutions_cmake/virtualstudio-content7/import'
FORMATS={'.obj','.fbx','.glb','.gltf','.bvh'}


def run(cmd,stage):
    log=stage/'conversion.log'
    with log.open('ab') as f:
        p=subprocess.run(cmd,cwd=stage,stdout=f,stderr=subprocess.STDOUT,timeout=240,
                         creationflags=subprocess.CREATE_NO_WINDOW)
    if p.returncode:raise ValueError('转换失败，详见 '+str(log))


def materials(dest,name,stage,data):
    m=ET.Element('Material',MtlFlags='524544',vertModifType='0')
    sub=ET.SubElement(m,'SubMaterials')
    for i,mat in enumerate(data['materials']):
        color=','.join('%.6g'%min(1,max(0,v)) for v in mat['color'])
        part=ET.SubElement(sub,'Material',Name=mat['name'],MtlFlags='524418',Shader='Illum',GenMask='0',
            StringGenMask='',SurfaceType='',Diffuse=color,Specular='0.035,0.035,0.035',Opacity='1',
            Shininess='112',AlphaTest='0',vertModifType='0',LayerAct='1')
        file='%ENGINE%/EngineAssets/Textures/white.dds'
        if mat['texture']:
            from PIL import Image
            dds=dest/f'{name}_{i}_diff.dds'
            with Image.open(stage/mat['texture']) as image:image.convert('RGBA').save(dds)
            file='objects/studio/imports/'+dds.name
        ET.SubElement(ET.SubElement(part,'Textures'),'Texture',Map='Diffuse',File=file)
    ET.ElementTree(m).write(dest/(name+'.mtl'))


def convert(source,weights=None):
    primitive=source in ('block','ball')
    if not BLENDER.is_file():raise FileNotFoundError('请通过 STUDIO_BLENDER 指定本地 Blender 路径')
    src=source if primitive else Path(source).resolve(strict=True)
    if not primitive and src.suffix.lower() not in FORMATS:raise ValueError('不支持的模型格式')
    weights=weights or {}
    if any(not math.isfinite(v) or abs(v)>5 for v in weights.values()):raise ValueError('无效形态权重')
    CACHE.mkdir(parents=True,exist_ok=True)
    stage=Path(tempfile.mkdtemp(dir=CACHE))
    path=stage/'studioMesh.json'
    run([BLENDER,'--background','--factory-startup','--disable-autoexec','--python-exit-code','1',
         '--python',TOOLS/'convert_mesh.py','--',src,path,json.dumps(weights)],stage)
    data=json.loads(path.read_text(encoding='utf-8'))
    if data.get('vertices'):
        # Include converted materials and texture content in the cache identity.
        digest=hashlib.sha256()
        for f in [path,*sorted(stage.glob('*.png')),*stage.glob('*.vsa')]+([] if primitive else [src]):
            with f.open('rb') as stream:
                for part in iter(lambda:stream.read(1024*1024),b''):digest.update(part)
        digest.update(json.dumps(weights,sort_keys=True).encode())
        name=src if primitive else digest.hexdigest()[:32]
        dest=ASSETS if primitive else ASSETS/'imports'
        dest.mkdir(exist_ok=True)
        request=dict(version=1,source_filename='studioMesh.fbx',output_ext='cgf',material_filename=name,
            unit_size='file',scale=1.,forward_up_axes='',merge_all_nodes=False,scene_origin=False,
            ignore_custom_normals=False,ignore_uv=False,materials=[dict(name=m['name'],file='',physicalize='no',
            sub_index=i,ui_autoflag=True) for i,m in enumerate(data['materials'])],
            nodes=[dict(name='studioMesh',path=['studioMesh'],mass=-1.,density=-1.)])
        req=stage/(name+'.cgf.json')
        atomic(req,request)
        run([ROOT/'Tools/rc/rc.exe',req,'/overwriteextension=fbx','/overwritefilename='+name+'.cgf',
             '/logprefix=studio_','/refresh','/userdialog=0','/threads=3'],stage)
        file=stage/(name+'.cgf.cgf')
        if not file.exists():raise ValueError('模型编译失败 '+str(stage/'conversion.log'))
        materials(dest,name,stage,data)
        shutil.copyfile(file,dest/(name+'.cgf'))
        if data.get('samples'):shutil.copyfile(path.with_suffix('.vsa'),dest/(name+'.vsa'))
        data['asset']=name
        atomic(dest/(name+'.json'),data)
    elif not data['frames']:raise ValueError('没有可用的几何体或动画')
    shutil.rmtree(stage)
    return data


def bone(name):
    key=re.sub('[^a-z0-9]','',name.split(':')[-1].lower().removeprefix('mixamorig'))
    lookup={b.lower():b for b in BONES}
    lookup.update(hips='hip',pelvis='hip',spine='abdomen',spine1='abdomen2',spine2='chest',spine3='chest',
                  spine01='abdomen',spine02='abdomen2',spine03='chest',neck01='neck')
    for side,prefix in [('right','r'),('left','l')]:
        for k,v in dict(shoulder='Collar',arm='Shldr',upperarm='Shldr',forearm='ForeArm',lowerarm='ForeArm',
                        hand='Hand',upleg='Thigh',thigh='Thigh',leg='Shin',calf='Shin',foot='Foot',
                        toebase='Toe',toe='Toe',ball='Toe').items():
            for code in (side+k,prefix+k,k+prefix):lookup[code]=prefix+v
        for k,v in zip(('thumb','index','middle','ring','pinky'),DIGITS[:5]):
            lookup[side+'hand'+k+'1']=prefix+v[1:]
            lookup[(prefix+v[1:]+'1').lower()]=prefix+v[1:]
    return lookup.get(key)


def retarget(data):
    names={name:bone(name) for name in data['bones']}
    morphs={name:INDEX_BY_NAME.get(normal(name)) for name in data['morphs']}
    keys={}
    origin=None
    for sample in data['frames']:
        row={}
        for label,angles in sample['bones'].items():
            dest=names[label]
            if not dest:continue
            if dest in DIGITS:
                row['curl/'+dest]=clamp('curl/'+dest,max(angles,key=abs)/70)
                continue
            index=limb(dest)
            if index is not None:row['mix/'+TIP[index]]=0.
            for c,a in zip('XYZ',angles):
                k='fk/'+dest+c
                row[k]=clamp(k,a)
        if sample.get('root') and 'hip' in names.values():
            origin=origin or sample['root']
            for i,k in enumerate('xyz'):row[k]=sample['root'][i]-origin[i]
        for n,value in sample['morphs'].items():
            dst=morphs[n]
            if dst:
                lo,hi=limit(dst)
                row[dst]=min(hi,max(lo,value))
        if row:keys[stamp(sample['t'])]=row
    return dict(duration=max(map(float,keys),default=0),keys=keys,version=1,curves={'body':'linear'},
                omitted=[k for k,v in [*names.items(),*morphs.items()] if not v])


if __name__=='__main__':
    import sys
    for src in sys.argv[1:] or ['ball','block']:
        model=convert(src)
        print(src,model.get('asset'),model.get('vertices'),len(model['frames']))
