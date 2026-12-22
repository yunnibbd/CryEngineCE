"""Create versioned CPU texture inputs for the native engine path tracer.
The camera, lights, posed meshes and all integration are supplied by C++.
"""
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import numpy as np
from character import ASSETS
from portrait import slots,decode,card_optical_mask,PT_MODELS
from rig_asset import DEST,load_asset
from atelier import architecture
from world import resolve,people

ROLES={'skin':1,'face':1,'lip':1,'iris':2,'cornea':3,'hair':4,'cotton':5,'denim':5,'knit':5,'leather':5}
SPECULAR_MULTIPLIER=16
MODEL_IDS={name:i for i,name in enumerate(PT_MODELS)}
TEXTILE={'cotton','satin','velvet','leather','sheer','knit','denim'}
EYE={'eye','iris','sclera','pupil','cornea','tear'}


def optical_model(kind,name,edits):
    selected=edits.get('ptModel','auto')
    if selected not in PT_MODELS:raise ValueError('无效的光追材质类型')
    if selected!='auto':return selected
    lower=name.lower()
    if kind=='iris':return 'eye'  # an imported eye atlas may be named "pupil"
    if kind=='cornea':return 'tear' if any(q in lower for q in ('tear','lacrimal','wetline')) else 'cornea'
    if kind=='lash':return 'lash'
    if kind=='hair':return 'hair'
    if kind in TEXTILE or (kind=='plain' and any(q in lower for q in ('lining','cloth','swim','bikini','shirt','dress'))):
        if any(q in lower for q in ('nylon','sheer','chiffon','lace','mesh stocking')):return 'sheer'
        if any(q in lower for q in ('satin','silk')):return 'satin'
        if 'velvet' in lower:return 'velvet'
        return kind if kind in TEXTILE else 'cotton'
    return 'auto'


def optical_values(model,edits):
    p=dict(ior=1.376,anisotropy=.7,sheen=.35,normalStrength=1.,transmission=.2,thickness=.002,
           azimuthRoughness=.3,cuticleTilt=.035,fiberDiameter=.00007,fiberScatter=.15,
           sheenRoughness=.65,coatWeight=.25,coatRoughness=.09,innerIor=1.336,outerIor=1.,
           irisDepth=.0018,pupilScale=1.,detailStrength=1.)
    if model in ('hair','lash'):p.update(ior=1.55,transmission=1.,fiberScatter=.22)
    elif model in ('cornea','tear'):
        p.update(ior=1.336 if model=='tear' else 1.376,thickness=.000008 if model=='tear' else .00055,
                 coatRoughness=.035,transmission=1.)
    elif model in EYE:
        p.update(coatWeight=1. if model in ('eye','sclera') else 0.,coatRoughness=.075,transmission=0.)
    elif model in TEXTILE:
        p.update(ior=1.5,anisotropy=.35,transmission=.025,coatWeight=0.,thickness=.001)
        overrides=dict(satin=dict(anisotropy=.82,sheen=.12),velvet=dict(sheen=.85,sheenRoughness=.6),
            leather=dict(anisotropy=.08,sheen=0.,coatWeight=.35,transmission=0.),
            sheer=dict(transmission=.65,thickness=.00018,anisotropy=.65),
            knit=dict(sheen=.55,thickness=.002),denim=dict(sheen=.45,anisotropy=.45))
        p.update(overrides.get(model,{}))
    else:p['transmission']=.055
    bounds=dict(ior=(1.,3.),innerIor=(1.,3.),outerIor=(1.,3.),anisotropy=(0.,1.),sheen=(0.,1.),normalStrength=(0.,4.),
                transmission=(0.,1.),thickness=(0.,1.),azimuthRoughness=(.035,1.),cuticleTilt=(-.25,.25),
                fiberDiameter=(.000001,.01),fiberScatter=(0.,1.),sheenRoughness=(.035,1.),
                coatWeight=(0.,1.),coatRoughness=(.025,1.),irisDepth=(0.,.02),pupilScale=(.25,4.),detailStrength=(0.,4.))
    for key,(low,high) in bounds.items():
        value=float(edits.get('depth' if key=='irisDepth' else key,p[key]))
        if not low<=value<=high:raise ValueError(f'光追材质参数 {key} 超出范围')
        p[key]=value
    absorption=edits.get('absorption',[0.,0.,0.])
    if len(absorption)!=3 or not all(0<=x<=1.e7 for x in absorption):raise ValueError('无效的 RGB 吸收系数')
    return p,absorption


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
            if existing.read(4)==b'MAT4':return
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
        f.write(struct.pack('<4sI',b'MAT4',len(info['materials'])))
        for i,kind,edits,maps in slots(info,cfg):
            root=ET.parse(DEST/f'{key}_{i}.mtl')
            model=optical_model(kind,info['materials'][i]['name'],edits)
            surface=4 if model in ('hair','lash') else 3 if model in ('cornea','tear') else 2 if model in EYE else 5 if model in TEXTILE else ROLES.get(kind,0)
            group='eye' if model in EYE else 'hair' if model in ('hair','lash') else 'cloth' if model in TEXTILE else 'skin'
            enabled=surface!=0 and cfg['switch'].get(group,False)
            if not enabled:surface=ROLES.get(kind,0)
            image=read_texture(map_file(root,'Diffuse'),2048)
            w,h=image.size if image else (0,0)
            f.write(struct.pack('<IIIfff',surface,w,h,float(root.getroot().get('Opacity','1')),
                                float(root.getroot().get('AlphaTest','0')),edits.get('scatter',1.19)))
            if image:f.write(image.tobytes())
            scattering=(.0018,.0008,.00035)
            values,absorption=optical_values(model,edits)
            f.write(struct.pack('<I9f',int(enabled),*scattering,*[values[k] for k in
                ('ior','anisotropy','sheen','normalStrength','transmission','thickness')]))
            f.write(struct.pack('<II15f',MODEL_IDS[model],int(bool(edits.get('strandRibbon',False))),
                values['azimuthRoughness'],values['cuticleTilt'],*absorption,*[values[k] for k in
                ('fiberDiameter','fiberScatter','sheenRoughness','coatWeight','coatRoughness',
                 'innerIor','irisDepth','pupilScale','detailStrength','outerIor')]))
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
            flow,_=authored(maps,'flow')
            if not flow and model in ('hair','lash'):flow=map_file(root,'Detail')
            mask,_=authored(maps,'eyeMask')
            if not mask and model=='eye' and cfg['support']['card'] and 'base' not in edits.get('maps',{}):
                mask=card_optical_mask(info,i)
            coat,_=authored(maps,'corneaNormal')
            height,height_channel=authored(maps,'height')
            texmaps.extend([(flow,0),authored(maps,'detail'),authored(maps,'transmission'),(mask,0),
                (coat or map_file(root,'Custom') if model in EYE else coat,0),
                (height or map_file(root,'Heightmap') if model in EYE else height,height_channel)])
            for index,(path,channel) in enumerate(texmaps):
                if index in (5,6,8,9):channel=0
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


def prepare_native(s):
    """Publish authored native materials for the renderer's real scene capture."""
    from portrait import generate
    world=resolve(s)
    for who in people(world):
        cfg=s.world['nodes'][who].get('portrait')
        if not world[who].get('visible',1) or not cfg or not cfg['enabled']:
            continue
        # The content ID is a derived cache reference. Older works acquire
        # the current native optical material semantics on first use.
        cfg['surface']=generate(load_asset(cfg['source']),cfg)
