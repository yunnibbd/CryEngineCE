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
    if file.exists():return
    with tempfile.NamedTemporaryFile(dir=DEST,delete=False) as f:
        f.write(struct.pack('<4sI',b'MAT1',len(info['materials'])))
        for i,kind,edits,_ in slots(info,cfg):
            root=ET.parse(DEST/f'{key}_{i}.mtl')
            texture=root.find(".//Texture[@Map='Diffuse']").get('File')
            image=None
            if not texture.startswith('%ENGINE%'):
                path=(ASSETS/texture.removeprefix('objects/studio/')).resolve()
                if not path.is_relative_to(ASSETS.resolve()):raise ValueError('仅支持项目贴图')
                with decode(path) as src:
                    src.thumbnail((2048,2048))
                    image=src.convert('RGBA')
            w,h=image.size if image else (0,0)
            f.write(struct.pack('<IIIfff',ROLES.get(kind,0),w,h,float(root.getroot().get('Opacity','1')),
                                float(root.getroot().get('AlphaTest','0')),edits.get('scatter',1.19)))
            if image:f.write(image.tobytes())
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
