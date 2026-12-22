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
MAPS=dict(base='基础色',normal='切线法线',rough='粗糙度',metal='金属度',spec='高光',ao='遮蔽',alpha='透明度',
          flow='光追纤维方向 RG',detail='光追细节法线',transmission='光追透射',eyeMask='光追眼部遮罩 RGBA',
          corneaNormal='光追角膜法线',height='光追虹膜深度')
PT_MODELS=dict(auto='自动',hair='发束',eye='组合眼球',iris='独立虹膜',sclera='巩膜',pupil='瞳孔',
               cornea='角膜',tear='泪膜',cotton='棉布',satin='丝绸/缎面',velvet='绒面',leather='皮革',
               sheer='透光织物',knit='针织',denim='牛仔',lash='睫毛')
BANDS={'knit':(.81,.035),'cotton':(.72,.025),'denim':(.68,.032),'leather':(.34,.057),'hair':(.51,.065),
       'lip':(.32,.04),'cornea':(.09,.07),'iris':(.22,.053),'skin':(.53,.04),'face':(.51,.039)}
PROPS=dict(skin=True,micro=True,eye=True,hair=True,cloth=True,sss=True,contact=True,fill=False)
def digest(v):
    return hashlib.sha256(json.dumps(v,sort_keys=True,ensure_ascii=False,allow_nan=False).encode()).hexdigest()[:32]


def decode(path):
    # BC1/2/3 SRGB use the same block layout. Some DDS readers only accept
    # UNORM headers. Preserve the bytes and the sRGB sampling semantics.
    import io
    path=Path(path)
    if path.suffix.lower()=='.dds' and path.exists():
        with path.open('rb') as f:
            h=f.read(148)
            if len(h)==148 and h[84:88]==b'DX10':
                fmt=int.from_bytes(h[128:132],'little')
                if fmt in (72,75,78):
                    return Image.open(io.BytesIO(h[:128]+bytes([h[128]-1])+h[129:]+f.read()))
                if fmt in (49,51):
                    # Resource Compiler stores two-channel tangent normals as R8G8.
                    # Convert SNORM to the UNORM representation consumed by the tracer.
                    height,width,pitch=map(lambda offset:int.from_bytes(h[offset:offset+4],'little'),(12,16,20))
                    stride=pitch if int.from_bytes(h[8:12],'little')&8 else width*2
                    if not width or not height or width*height>67108864 or stride<width*2:
                        raise ValueError('无效的 DDS 法线贴图布局 '+path.name)
                    raw=f.read(height*stride)
                    if len(raw)!=height*stride:raise ValueError('DDS 法线贴图被截断 '+path.name)
                    channels=np.frombuffer(raw,dtype='i1' if fmt==51 else 'u1').reshape(height,stride)[:,:width*2]
                    xy=channels.reshape(height,width,2).astype(np.float32)
                    xy=(np.maximum(xy/127.,-1.) if fmt==51 else xy/127.5-1.)
                    z=np.sqrt(np.maximum(0.,1.-np.sum(xy*xy,axis=2)))
                    rgb=np.concatenate((xy,z[:,:,None]),axis=2)
                    return Image.fromarray(np.clip((rgb*.5+.5)*255+.5,0,255).astype('u1'),'RGB')
    return Image.open(path)


def archive_maps(inputs):
    result={}
    for k,q in inputs.items():
        if k not in MAPS:raise ValueError('未知贴图用途')
        v=dict(q)
        if 'file' in v:
            src=Path(v['file'])
            if not src.is_absolute():src=DEST/src.name
            if not src.is_file():raise ValueError('找不到贴图 '+src.name)
            with decode(src) as img:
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
        try:img=decode(DEST/Path(base).name).convert('RGBA')
        except (OSError,ValueError):img=Image.new('RGBA',(512,512),'white')
        def get(key,fallback):
            m=maps.get(key,{})
            if 'file' not in m:return np.float32(m.get('value',fallback))
            src=decode(DEST/m['file']).convert('RGBA').resize(img.size)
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


def card_atlas(info,slot):
    # Small, flat eye islands commonly use a face projection, not spherical UVs.
    # Paint an analytic sclera, limbal ring, radial iris and pupil in those islands.
    dest=DEST/(digest(['card9',info['id'],slot])+'_eye.dds')
    if not dest.exists():
        j=info['materials'][slot]['part']
        with np.load(DEST/(info['id']+'.npz'),allow_pickle=False) as data:
            rows=data[f'{j}_mat']==info['parts'][j]['slots'].index(slot)
            uv=data[f'{j}_uv'][rows].reshape(-1,2)
            pts=data[f'{j}_xyz'][data[f'{j}_tri'][rows].ravel()]
        img=np.full((1024,1024,3),[218,209,200],dtype='u1')
        for side in [-1,1]:
            use=uv[pts[:,0]*side>0]
            if len(use)<3:continue
            low=use.min(0)
            high=use.max(0)
            if np.any(high-low<.0001):continue
            center=(low+high)*512
            width,height=(high-low)*1024
            u,v=np.meshgrid(np.arange(1024),np.arange(1024))
            x=(u-center[0])/(.212*width)
            y=(v-center[1])/(.54*height)
            r=np.hypot(x,y)
            a=np.arctan2(x,y)
            value=1+.11*np.sin(63*a+3*np.sin(r*4))+.056*np.sin(a*17)
            value*=np.clip((1.01-r)*6,.31,1)*np.clip((r-.35)*8,.25,1)
            color=np.clip(value[:,:,None]*np.array([86,56,38]),0,255)
            img[r<1]=color[r<1]
            img[((x+.31)**2+(y+.35)**2)<.014]=[240,237,229]
        Image.fromarray(img).convert('RGBA').save(dest)
    return 'objects/studio/imports/'+dest.name


def card_optical_mask(info,slot):
    """The same UV islands as card_atlas, with independent iris/pupil and radial data."""
    dest=DEST/(digest(['card-optical4',info['id'],slot])+'_eye_mask.dds')
    if not dest.exists():
        j=info['materials'][slot]['part']
        with np.load(DEST/(info['id']+'.npz'),allow_pickle=False) as data:
            rows=data[f'{j}_mat']==info['parts'][j]['slots'].index(slot)
            uv=data[f'{j}_uv'][rows].reshape(-1,2)
            pts=data[f'{j}_xyz'][data[f'{j}_tri'][rows].ravel()]
        mask=np.zeros((1024,1024,4),dtype='u1')
        mask[:,:,2:]=255
        u,v=np.meshgrid(np.arange(1024),np.arange(1024))
        for side in (-1,1):
            use=uv[pts[:,0]*side>0]
            if len(use)<3:continue
            low,high=use.min(0),use.max(0)
            if np.any(high-low<.0001):continue
            center=(low+high)*512
            width,height=(high-low)*1024
            r=np.hypot((u-center[0])/(.212*width),(v-center[1])/(.54*height))
            inside=r<1
            mask[inside,0]=255
            # The path-tracing layer introduces the pupil using the radial field.
            mask[inside,2]=np.clip(r[inside]*255,0,255).astype('u1')
        Image.fromarray(mask,'RGBA').save(dest)
    return 'objects/studio/imports/'+dest.name


def fibre_gradient(src,data):
    root=data.get('rootRGB',[1.,1.,1.])
    tip=data.get('tipRGB',[1.,1.,1.])
    if root==tip==[1.,1.,1.]:return src
    target=DEST/(digest(['fibre',src,root,tip])+'_strand.dds')
    if not target.exists():
        texture=DEST/Path(src).name
        img=decode(texture).convert('RGBA') if texture.is_file() else Image.new('RGBA',(32,256),'white')
        a=np.array(img)
        t=np.linspace(0.,1.,img.height,dtype='f')[:,None,None]
        shade=np.clip((1.-t)*root+t*tip,0,3)**(1/2.2)
        a[:,:,:3]=np.clip(a[:,:,:3]*shade,0,255)
        Image.fromarray(a).save(target)
    return 'objects/studio/imports/'+target.name


def contact_map(src,info,cfg,index,kind):
    # Local crease darkening from real surface proximity, packed into the UV atlas.
    # This is a bind-pose term. Screen-space shadows handle moving contacts.
    from rig_asset import kd
    if kind not in ('face','hair','knit','cotton','denim','leather') or not cfg['switch']['contact']:return src
    strength=cfg.get('contact',[1.]*4)[{'face':0,'hair':1}.get(kind,2)]
    if not strength:return src
    mat=info['materials'][index]
    j=mat['part']
    tag=digest(['crease2',src,info['id'],index,kind,strength,cfg['guides']])
    file=DEST/(tag+'_crease.dds')
    if not file.exists():
        with np.load(DEST/(info['id']+'.npz'),allow_pickle=False) as raw:
            group={'face':('hair',),'hair':('face','skin')}.get(kind,('face','skin','hair'))
            other=[]
            for k,role,_,_ in slots(info,cfg):
                if role not in group:continue
                q=info['materials'][k]['part']
                select=raw[f'{q}_mat']==info['parts'][q]['slots'].index(k)
                if select.any():other.append(raw[f'{q}_xyz'][np.unique(raw[f'{q}_tri'][select])])
            if not other:return src
            match=raw[f'{j}_mat']==info['parts'][j]['slots'].index(index)
            if not match.any():return src
            pos=raw[f'{j}_xyz'][raw[f'{j}_tri'][match].ravel()]
            uv=raw[f'{j}_uv'][match].reshape(-1,2)
        if kind in ('knit','cotton','denim','leather'):
            neck=info['bones'][info['mapping']['neck']]['pivot'][2]
            mask=abs(pos[:,2]-neck)<.145
            if not mask.any():return src
            pos,uv=pos[mask],uv[mask]
        src_img=DEST/Path(src).name
        try:img=decode(src_img).convert('RGBA') if src_img.exists() else Image.new('RGBA',(256,256),'white')
        except (OSError,NotImplementedError):return src
        if img.height>2048 or img.width>2048:return src
        distance=kd(np.vstack(other)).query(pos,k=1)[0]
        ao=np.exp(-(distance/.014)**2)
        if ao.max()<.01:return src
        from scipy.ndimage import gaussian_filter
        u,v=np.clip(uv*256.,0,255).astype(int).T
        attenuation=np.zeros((256,256),'f')
        count=np.zeros_like(attenuation)
        np.add.at(attenuation,(v,u),ao)
        np.add.at(count,(v,u),1.)
        density=gaussian_filter(attenuation,3.)/(gaussian_filter(count,3.)+.024)
        light=np.uint8(255*np.clip(1.-strength*density*.16,.45,1.))
        from PIL import ImageChops
        scalar=Image.fromarray(light).resize(img.size,Image.Resampling.BILINEAR)
        tone=Image.merge('RGB',(scalar,)*3)
        shaded=ImageChops.multiply(img.convert('RGB'),tone)
        shaded.putalpha(img.getchannel('A'))
        shaded.save(file)
    return 'objects/studio/imports/'+file.name


def generate(info,conf):
    tag=digest([info['id'],{k:v for k,v in conf['switch'].items() if k!='fill'},conf['slots'],conf.get('contact'),conf.get('guides'),'material9-5'])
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
        conversion=digest(['cry9',src,maps,rough,metal])
        src,spec=build_pbr(src,maps,conversion,0,mat.get('Diffuse'),rough,metal)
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
        if kind=='iris' and sw['eye'] and conf['support']['card'] and 'base' not in data.get('maps',{}):
            images['Diffuse']=card_atlas(info,i)
        elif kind=='iris' and sw['eye']:
            shader='Eye'
            params.update(IrisDepth=data.get('depth',.0018),CorneaRefraction=data.get('refraction',.009),
                          CorneaSmoothness=.91,IrisShadowing=1.3)
            images.update(Bumpmap='objects/studio/studio_iris_ddn.dds',Custom='objects/studio/studio_cornea_ddn.dds',
                          Heightmap='objects/studio/studio_iris_displ.dds')
        if kind=='hair' and sw['hair']:
            shader='Hair'
            images['Diffuse']=fibre_gradient(src,data)
            if data.get('order') is not None:mat.set('SortPrio',str(int(data['order'])))
            params.update(SecondaryHighlightWidth=data.get('highlight',1.65),ShiftVariation=.075,
                          DiffuseWrap=data.get('transmission',.48))
            images.update(Bumpmap='objects/studio/studio_wisp_ddn.dds',Detail='objects/studio/studio_flow_ddn.dds')
            mat.set('MtlFlags','524418')
            if data.get('cutout') is not None:mat.set('AlphaTest',str(data['cutout']))
        if kind in ('knit','cotton','denim') and sw['cloth']:
            images.update(Bumpmap='objects/studio/studio_weave_ddn.dds')
        # The same optical metadata is persisted on the native .mtl for
        # Sandbox and GameLauncher. The raster shader ignores PT parameters.
        from trace_scene import optical_model,optical_values,MODEL_IDS,TEXTILE,EYE
        model=optical_model(kind,info['materials'][i]['name'],data)
        group='eye' if model in EYE else 'hair' if model in ('hair','lash') else 'cloth' if model in TEXTILE else 'skin'
        if (model!='auto' or kind in ('skin','face','lip')) and sw[group]:
            values,absorption=optical_values(model,data)
            if model!='auto':params['PTModel']=MODEL_IDS[model]
            names=dict(ior='PTIOR',innerIor='PTInnerIOR',outerIor='PTOuterIOR',anisotropy='PTAnisotropy',
                       azimuthRoughness='PTAzimuthRoughness',cuticleTilt='PTCuticleTilt',fiberDiameter='PTFiberDiameter',
                       fiberScatter='PTFiberScatter',sheen='PTSheen',sheenRoughness='PTSheenRoughness',
                       transmission='PTTransmission',thickness='PTThickness',coatWeight='PTCoatWeight',
                       coatRoughness='PTCoatRoughness',irisDepth='PTIrisDepth',pupilScale='PTPupilScale',
                       normalStrength='PTNormalStrength',detailStrength='PTDetailStrength')
            for label,key in names.items():params[key]=values[label]
            for axis,value in zip('RGB',absorption):
                if value:params['PTAbsorption'+axis]=value
            if data.get('strandRibbon'):params['PTStrandRibbon']=1
            for name,slot in [('flow','[1] Custom'),('detail','Detail'),('transmission','Translucency'),
                              ('eyeMask','[1] Custom'),('corneaNormal','Custom'),('height','Heightmap')]:
                if 'file' not in maps.get(name,{}):continue
                images[slot]=texture(maps[name])
                if name=='flow':params['PTFlowMap']=1
                if name=='detail':params['PTDetailMap']=1
                if name=='eyeMask':params['PTEyeMask']=1
            if model=='eye' and conf['support']['card'] and 'base' not in data.get('maps',{}) and 'eyeMask' not in maps:
                images['[1] Custom']=card_optical_mask(info,i)
                params['PTEyeMask']=1
        images['Diffuse']=contact_map(images['Diffuse'],info,conf,i,kind)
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
        from portrait_rig import prepare
        prepare(info,config)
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
    from character import FACE_ACTIONS
    actions=pr.get('actionMapping',{})
    if not isinstance(actions,dict) or not all(k in FACE_ACTIONS and isinstance(v,str) and len(v)<=512 for k,v in actions.items()):
        raise ValueError('无效的面部动作映射')


def dependencies(node):
    cfg=node['portrait']
    validate(node)
    if not cfg['enabled']:return []
    info=load_asset(node['skeleton'])
    names=['imports/'+cfg['guides']+'.v9g'] if cfg.get('guides') else []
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
            mats[i,7]=data.get('highlightStrength',spec)
            if kind in ('skin','face') and cfg['switch']['skin'] and cfg['support']['card']:
                mats[i,1:4]*=([1.01,.87,.82] if kind=='face' else [.92,1.08,1.22])
            mats[i,4]=np.clip(mats[i,4]-.6+maps.get('rough',{}).get('value',rough),.02,.99)
            mats[i,5]=max(mats[i,5],maps.get('metal',{}).get('value',0))
    from portrait_rig import channels
    return struct.pack('<32s32s40f',cfg['surface'].encode(),cfg.get('guides','').encode(),*channels(info,cfg,p))
