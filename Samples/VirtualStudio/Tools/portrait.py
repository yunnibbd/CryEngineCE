"""Per-instance Win64 shading. Immutable sources, redoable assignments, archived texture inputs."""
import hashlib
import json
import re
from pathlib import Path
import xml.etree.ElementTree as ET
import numpy as np
from PIL import Image
from rig_asset import DEST,load_asset

ROLES=dict(plain='普通',skin='身体皮肤',face='面部皮肤',iris='眼球与虹膜',cornea='角膜',lash='睫毛',hair='头发',
           knit='针织',cotton='棉布',denim='牛仔',leather='皮革',lip='嘴唇')
MAPS=dict(base='基础色',normal='切线法线',rough='粗糙度',metal='金属度',spec='高光',ao='遮蔽',alpha='透明度')
BANDS={'knit':(.81,.035),'cotton':(.72,.025),'denim':(.68,.032),'leather':(.34,.057),'hair':(.51,.065),
       'lip':(.32,.04),'cornea':(.09,.07),'iris':(.22,.053),'skin':(.53,.04),'face':(.51,.039)}
PROPS=dict(skin=True,micro=True,eye=True,hair=True,cloth=True,sss=True,contact=True,fill=False)
def digest(v):
    return hashlib.sha256(json.dumps(v,sort_keys=True,ensure_ascii=False,allow_nan=False).encode()).hexdigest()[:32]


def archive_maps(inputs):
    result={}
    for k,q in inputs.items():
        if k not in MAPS:raise ValueError('未知贴图用途')
        v=dict(q)
        if 'file' in v:
            src=Path(v['file'])
            if not src.is_absolute():src=DEST/src.name
            if not src.is_file():raise ValueError('找不到贴图 '+src.name)
            with Image.open(src) as img:
                if img.width*img.height>67108864:raise ValueError('贴图分辨率过大')
                img=img.convert('RGBA')
                img.thumbnail((2048,2048))
                target=DEST/('map'+hashlib.sha256(str(img.size).encode()+img.tobytes()).hexdigest()[:32]+'.dds')
                if not target.is_file():img.save(target)
            v['file']=target.name
            v['usage']='sRGB' if k=='base' else 'linear'
        result[k]=v
    return result


def role(part,name):
    n=name.lower()
    for key,tags in [('cornea',('cornea','lacrimal')),('lash',('eyelash','brow','liner')),
                     ('iris',('pupil','iris','sclera','eyeball')),('face',('head','porcelain','face')),
                     ('lip',('lip','mouth')),('hair',('hair','fringe')),
                     ('skin',('skin','body','arms','joy_arm','joy_leg','neck')),
                     ('leather',('leather','patent')),('denim',('denim','jeans')),
                     ('knit',('rib','mocha','knit','sweater'))]:
        if any(t in n for t in tags):return key
    if n in ('eye','eyes'):return 'iris'
    return {'hair':'hair','garment':'cotton','footwear':'leather'}.get(part['kind'],'plain')


def identity(info,i):
    m=info['materials'][i]
    name=info['parts'][m['part']]['name']
    return m.get('identity') or digest([name,m['name'],sum(1 for v in info['materials'][:i]
        if v['name']==m['name'] and info['parts'][v['part']]['name']==name)])[:24]


def texture(m):
    if not re.fullmatch(r'map[a-f0-9]{32}\.dds',m['file']):raise ValueError('无效贴图编号')
    return 'objects/studio/imports/'+m['file']


def build_pbr(base,maps,tag,i,color,rough,metal):
    # CryEngine Illum consumes RGB specular and alpha gloss. Bake AO in
    # linear space and convert metallic workflow without modifying the input.
    needs={'rough','metal','spec','ao','alpha'}
    if not any('file' in maps.get(k,{}) for k in needs) and not metal:return base,None
    dst=DEST/f'{tag}_{i}_pbr.dds'
    spec=DEST/f'{tag}_{i}_spec.dds'
    if not dst.exists() or not spec.exists():
        try:img=Image.open(DEST/Path(base).name).convert('RGBA')
        except (OSError,ValueError):img=Image.new('RGBA',(512,512),'white')
        def get(key,fallback):
            m=maps.get(key,{})
            if 'file' not in m:return np.float32(m.get('value',fallback))
            src=Image.open(DEST/m['file']).convert('RGBA').resize(img.size)
            c=m.get('channel','R')
            if key=='spec' and c=='RGB':return np.asarray(src,'f')[:,:,:3]/255
            return np.asarray(src.getchannel(c if c in ('R','G','B','A') else 'R'),'f')[:,:,None]/255
        values=np.asarray(img,'f')/255.
        rgb=values[:,:,:3]**2.2
        t=get('metal',metal)
        albedo=(rgb*(1-t)*get('ao',1.))**(1/2.2)
        specular=(1-t)*get('spec',.5)*.08+rgb*t
        specmap=np.zeros_like(values)
        specmap[:,:,:3]=specular
        specmap[:,:,3:]=1-get('rough',rough)
        values[:,:,:3]=albedo
        values[:,:,3:]=get('alpha',values[:,:,3:])
        for target,v in [(dst,values),(spec,specmap)]:
            Image.fromarray(np.clip(v*255+.5,0,255).astype('uint8')).save(target)
    return 'objects/studio/imports/'+dst.name,'objects/studio/imports/'+spec.name


def slots(info,config):
    for i,m in enumerate(info['materials']):
        sid=identity(info,i)
        part=info['parts'][m['part']]
        data=config.get('slots',{}).get(sid,{})
        kind=data.get('role',role(part,m['name']))
        if kind not in ROLES:raise ValueError('未知材质类型')
        yield i,kind,data,{**m.get('maps',{}),**data.get('maps',{})}


def generate(info,conf):
    tag=digest([info['id'],conf['switch'],conf['slots'],'material9-1'])
    sw=conf['switch']
    for i,kind,data,maps in slots(info,conf):
        file=DEST/f'{tag}_{i}.mtl'
        if file.exists():continue
        mat=ET.parse(DEST/f"{info['id']}_{i}.mtl").getroot()
        textures=mat.find('Textures')
        src=textures.find('Texture').get('File')
        for q in maps.values():
            if 'file' in q:texture(q)
        if 'file' in maps.get('base',{}):src=texture(maps['base'])
        rough=float(maps.get('rough',{}).get('value',BANDS.get(kind,(.6,0))[0]))
        metal=float(maps.get('metal',{}).get('value',0.))
        src,spec=build_pbr(src,maps,tag,i,mat.get('Diffuse'),rough,metal)
        images=dict(Diffuse=src)
        textures.clear()
        params={}
        shader='Illum'
        if kind in ('skin','face') and sw['skin']:
            shader='HumanSkin'
            params.update(SSSIndex=data.get('scatter',1.19) if sw['sss'] else 0.,Melanin=data.get('melanin',.015),
                          TranslucencyMultiplier=data.get('transmission',.055))
            images['Specular']='objects/studio/studio_skin_spec.dds'
            if sw['micro']:images['Bumpmap']='objects/studio/studio_skin_ddn.dds'
        if kind=='iris' and sw['eye']:
            shader='Eye'
            params.update(IrisDepth=data.get('depth',.0018),CorneaRefraction=data.get('refraction',.009),
                          CorneaSmoothness=.91,IrisShadowing=1.3)
            images.update(Bumpmap='objects/studio/studio_iris_ddn.dds',Custom='objects/studio/studio_cornea_ddn.dds',
                          Heightmap='objects/studio/studio_iris_displ.dds')
        if kind=='hair' and sw['hair']:
            shader='Hair'
            params.update(SecondaryHighlightWidth=data.get('highlight',1.65),ShiftVariation=.075,
                          DiffuseWrap=data.get('transmission',.48))
            images.update(Bumpmap='objects/studio/studio_wisp_ddn.dds',Detail='objects/studio/studio_flow_ddn.dds')
            mat.set('MtlFlags','524418')
            if data.get('cutout') is not None:mat.set('AlphaTest',str(data['cutout']))
        if kind in ('knit','cotton','denim') and sw['cloth']:
            images.update(Bumpmap='objects/studio/studio_weave_ddn.dds')
        if spec:images['Specular']=spec
        if 'file' in maps.get('normal',{}):images['Bumpmap']=texture(maps['normal'])
        mat.set('Shader',shader)
        mat.set('StringGenMask',('%NORMAL_MAP' if 'Bumpmap' in images else '')+('%SPECULAR_MAP' if 'Specular' in images else ''))
        if params:ET.SubElement(mat,'PublicParams',{k:str(v) for k,v in params.items()})
        for k,v in images.items():ET.SubElement(textures,'Texture',Map=k,File=v)
        file.write_bytes(ET.tostring(mat))
    return tag

def configure(doc,n,enabled=True,slot=None,edits=None,switch=None,**settings):
    from copy import deepcopy
    node=doc.nodes[n]
    info=load_asset(node['skeleton'])
    config=deepcopy(node.get('portrait',{}))
    config.update(enabled=bool(enabled),source=info['id'],switch={**PROPS,**config.get('switch',{}),**(switch or {})},
                  slots=config.get('slots',{}),**settings)
    if slot is not None:
        sid=identity(info,slot)
        data=config['slots'].setdefault(sid,{})
        if edits is None:config['slots'].pop(sid)
        else:
            edits=dict(edits)
            if 'maps' in edits:data.setdefault('maps',{}).update(archive_maps(edits.pop('maps')))
            data.update(edits)
    if enabled:
        config['surface']=generate(info,config)
    else:config.update(surface='',guides='')
    validate(dict(skeleton=info['id'],portrait=config))
    node['portrait']=config
    return config


def validate(node):
    pr=node['portrait']
    if pr['source']!=node['skeleton'] or type(pr['enabled'])!=bool or set(pr['switch'])!=set(PROPS):
        raise ValueError('近景设置与当前装配不匹配')
    for t in [pr['surface'],pr.get('guides','')]:
        if t and not re.fullmatch('[a-f0-9]{32}',t):raise ValueError('无效人物效果编号')
    if pr['enabled']!=bool(pr['surface']):raise ValueError('材质状态不一致')
    if not all(isinstance(v,bool) for v in pr['switch'].values()):raise ValueError('无效效果开关')


def dependencies(node):
    cfg=node['portrait']
    validate(node)
    if not cfg['enabled']:return []
    info=load_asset(node['skeleton'])
    names=[]
    for i,kind,data,maps in slots(info,cfg):
        names.append(f"imports/{cfg['surface']}_{i}.mtl")
        for v in maps.values():
            if 'file' in v:names.append(texture(v).removeprefix('objects/studio/'))
    return names


def extension_bytes(info,cfg,p,mats):
    import struct
    for i,kind,data,maps in slots(info,cfg):
        if kind in BANDS:
            group={'face':'skin','skin':'skin','lip':'skin','iris':'eye','cornea':'eye','hair':'hair'}.get(kind,'cloth')
            if not cfg['switch'][group]:continue
            rough,spec=BANDS[kind]
            mats[i,4]=np.clip(mats[i,4]-.6+maps.get('rough',{}).get('value',rough),.02,.99)
            mats[i,5]=max(mats[i,5],maps.get('metal',{}).get('value',0))
    return struct.pack('<32s32s40f',cfg['surface'].encode(),cfg.get('guides','').encode(),*([0.]*40))
