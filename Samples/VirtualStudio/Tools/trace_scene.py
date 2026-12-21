"""Create versioned CPU texture inputs for the native engine path tracer.
The camera, lights, posed meshes and all integration are supplied by C++.
"""
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import numpy as np
from character import ASSETS
from portrait import slots,decode
from rig_asset import DEST,load_asset
from atelier import architecture
from world import resolve,people

ROLES={'skin':1,'face':1,'lip':1,'iris':2,'cornea':3,'hair':4,'cotton':5,'denim':5,'knit':5,'leather':5}
SPECULAR_MULTIPLIER=16


def room():
    file=ASSETS/'atelier.pt9'
    data=architecture()
    names=list(data['palette'])
    with tempfile.NamedTemporaryFile(dir=ASSETS,delete=False) as f:
        f.write(struct.pack('<4sIII',b'ATR1',len(names),len(data['points']),len(data['faces'])*2))
        for label in names:
            emit=[1.8,1.65,1.45] if label=='diffuser' else [0.,0.,0.]
            metal=label in ('bronze','copper')
            f.write(struct.pack('<8f',*data['palette'][label],*emit,.27 if metal else .69,float(metal)))
        np.asarray(data['points'],'<f4').tofile(f)
        for label,a,b,c,d in data['faces']:
            i=names.index(label)
            f.write(struct.pack('<8I',a,b,c,i,a,c,d,i))
    Path(f.name).replace(file)


def palette(cfg):
    key=cfg['surface']
    info=load_asset(cfg['source'])
    file=DEST/(key+'.pt9')
    if file.exists():
        with file.open('rb') as existing:
            if existing.read(4)==b'MAT3':return
    def read_texture(texture,limit):
        if not texture or texture.startswith('%ENGINE%'):return None
        path=(ASSETS/texture.removeprefix('objects/studio/')).resolve()
        if not path.is_relative_to(ASSETS.resolve()):raise ValueError('仅支持项目贴图')
        with decode(path) as src:
            src.thumbnail((limit,limit))
            return src.convert('RGBA')
    def map_file(node,slot):
        tex=node.find(f".//Texture[@Map='{slot}']")
        return tex.get('File') if tex is not None else None
    def authored(maps,key):
        item=maps.get(key,{})
        return ('objects/studio/imports/'+item['file'],{'R':0,'G':1,'B':2,'A':3,'RGB':4}.get(item.get('channel','R'),0)) if item.get('file') else (None,0)
    with tempfile.NamedTemporaryFile(dir=DEST,delete=False) as f:
        f.write(struct.pack('<4sI',b'MAT3',len(info['materials'])))
        for i,kind,edits,maps in slots(info,cfg):
            root=ET.parse(DEST/f'{key}_{i}.mtl')
            image=read_texture(map_file(root,'Diffuse'),2048)
            w,h=image.size if image else (0,0)
            f.write(struct.pack('<IIIfff',ROLES.get(kind,0),w,h,float(root.getroot().get('Opacity','1')),
                                float(root.getroot().get('AlphaTest','0')),edits.get('scatter',1.19)))
            if image:f.write(image.tobytes())
            group={'face':'skin','skin':'skin','lip':'skin','iris':'eye','cornea':'eye','hair':'hair'}.get(kind,'cloth')
            enabled=ROLES.get(kind,0)!=0 and cfg['switch'].get(group,False)
            scattering=(.0018,.0008,.00035)
            transmission=edits.get('transmission',.48 if kind=='hair' else .055)
            f.write(struct.pack('<I9f',int(enabled),*scattering,1.376,.7,.35,1.,float(np.clip(transmission,0,1)),.002))
            spec=map_file(root,'Specular')
            rough,rough_channel=authored(maps,'rough')
            if not rough:
                rough=map_file(root,'Smoothness')
                rough_channel=8
                if not rough and spec and spec.endswith('_spec.dds'):
                    rough,rough_channel=spec,11
            metal,metal_channel=authored(maps,'metal')
            # portrait.build_pbr writes absolute F0 maps into the imports directory.
            # The native shader textures multiply the material's authored F0.
            spec_channel=4|(SPECULAR_MULTIPLIER if spec and not spec.startswith('objects/studio/imports/') else 0)
            texmaps=[(map_file(root,'Bumpmap'),0),(rough,rough_channel),(spec,spec_channel),
                     (metal,metal_channel),(map_file(root,'SubSurface'),0)]
            for path,channel in texmaps:
                data=read_texture(path,768) if enabled else None
                w,h=data.size if data else (0,0)
                f.write(struct.pack('<III',w,h,channel))
                if data:f.write(data.tobytes())
    Path(f.name).replace(file)


def prepare(s):
    if not (ASSETS/'atelier.pt9').is_file():room()
    world=resolve(s)
    if any(world['view'][j] for j in ['chairVisible','carVisible']):raise ValueError('当前静帧模式仅包含摄影棚与外部演员')
    for who,v in s.world['nodes'].items():
        if not world[who].get('visible',1):continue
        if who not in people(s):raise ValueError('请先收起额外道具，当前静帧仅捕获外部演员和摄影棚')
        cfg=v.get('portrait')
        if not cfg or not cfg['enabled']:raise ValueError('请为所有可见角色启用近景材质')
        palette(cfg)
