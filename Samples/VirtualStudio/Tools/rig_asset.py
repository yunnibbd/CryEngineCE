"""V8 character interchange. Mesh and bone data stay local, scene refs are content IDs."""
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import sys
import tempfile
import xml.etree.ElementTree as ET
from functools import lru_cache
import numpy as np
from character import ASSETS
from rig import BONES,DIGITS
from import_model import BLENDER,ROOT,TOOLS,run,bone

CACHE=ROOT/'solutions_cmake/virtualstudio-content8/convert'
DEST=ASSETS/'imports'
FIELDS=('visible','red','green','blue','roughness','metal','glow')
EDIT={'waist':'腰围','shoulder':'肩宽','hip':'胯宽','arm':'手臂','calf':'小腿','jaw':'下颌','cheek':'脸颊','brow':'眉高',
      'eyes':'眼距','nose':'鼻梁','chin':'下巴','lip':'唇宽','neck':'颈部','head':'头宽','thigh':'大腿','ankle':'脚踝'}
ORDER='hip chest head rShldr rForeArm rHand lShldr lForeArm lHand rThigh rShin rFoot lThigh lShin lFoot'.split()
EXTRA='abdomen abdomen2 neck rCollar lCollar rToe lToe'.split()
NAMES=ORDER+EXTRA
SOURCE=('width','build','smile','blink','face')
LABELS=('腰宽','体型','微笑','眨眼','脸型')


def kd(points):
    try:from scipy.spatial import cKDTree
    except ImportError:
        sys.path.append(str(ROOT/'solutions_cmake/virtualstudio-content4/packages'))
        from scipy.spatial import cKDTree
    return cKDTree(points)


def normalized(v):
    return v/np.maximum(1e-9,np.linalg.norm(v,axis=-1,keepdims=True))


def channel(name):
    raw=name.split(':')[-1]
    val=re.sub(r'^(Bip[0-9]* |DEF-)','',raw,flags=re.I)
    if val in BONES:return val
    m=re.fullmatch(r'([lr])[ ._-]?(clavicle|collar|shin|calf)|(clavicle|collar|shin|calf)[ ._-]?([lr])',val.lower())
    if m:return (m[1] or m[4])+('Collar' if (m[2] or m[3]) in ('collar','clavicle') else 'Shin')
    if val.lower() in ('spine','spine1','spine2','spine3'):
        return {'spine':'abdomen','spine1':'abdomen2','spine2':'chest','spine3':'chest'}[val.lower()]
    for i,d in enumerate(DIGITS):
        side=d[0]
        for k in range(1,4):
            if val.lower()==side+' finger'+str(i%5)+('' if k==1 else str(k-1)):return d+str(k)
            if val.lower() in (d.lower()+str(k),d[1:].lower().replace('mid','middle').replace('pinky','little')+str(k)+'.'+side):
                return d+str(k)
    if re.match('^[LR] Toe0$',val):return val[0].lower()+'Toe'
    if val.lower() in ('shin.l','shin.r','shin_l','shin_r'):return val[-1].lower()+'Shin'
    value=bone(val)
    return value+'1' if value in DIGITS else value


def skeleton(records,overrides=None):
    names=[b['name'] for b in records]
    mapping={}
    for i,name in enumerate(names):
        dst=channel(name)
        if dst and (dst not in mapping or name==dst):mapping[dst]=i
    for dst,name in (overrides or {}).items():mapping[dst]=names.index(name)
    missing=set(ORDER)-mapping.keys()
    if missing:raise ValueError('未映射的必要骨骼  '+'  '.join(sorted(missing)))
    if len(names)>2048:raise ValueError('超过 2048 根骨骼')
    matrices=np.array([r['bind'] for r in records])
    point=lambda k:matrices[mapping[k],:3,3]
    right=point('lShldr')-point('rShldr')
    height=point('head')-(point('lFoot')+point('rFoot'))*.5
    if np.linalg.norm(height)<1e-5:raise ValueError('无效骨骼比例')
    up=np.array([0,0,1]) if height[2]>.7*np.linalg.norm(height) else normalized(height)
    forward=normalized(np.cross(up,right))
    basis=np.asarray([np.cross(forward,up),forward,up])
    ratio=np.linalg.norm(height)
    scale=1 if 1.<ratio<2.4 else 1.58/ratio
    basis*=scale
    for r in records:r['parent']=names.index(r['parent']) if r['parent'] else -1
    return mapping,basis


def extract(path,out,options):
    if path.suffix.lower() not in ('.glb','.gltf','.fbx','.obj','.blend'):raise ValueError('不支持的装配源')
    out.mkdir(parents=True,exist_ok=True)
    run([BLENDER,'--background','--factory-startup','--disable-autoexec','--python-exit-code','1',
         '--python',TOOLS/'rig_extract.py','--',path,out,json.dumps(options)],out)
    return out


def bank(path,materials=None):
    data=json.loads((path/'source.json').read_text(encoding='utf8'))
    with np.load(path/'source.npz',allow_pickle=False) as source:
        for i,p in enumerate(data['parts']):
            p['streams']={k.split('_',1)[1]:source[k] for k in source if k.startswith(str(i)+'_')}
            for m in p['materials']:
                for q in m.get('maps',{}).values():
                    if q.get('file'):q['file']=str(path/q['file'])
                if m['image']:m['image']=str(path/m['image'])
                m.update((materials or {}).get(m['name'],{}))
    return data


def read_materials(files):
    """Optional sibling CE material definitions for the local conversion."""
    result={}
    for path in files:
        for n in ET.parse(path).iter('Material'):
            if not n.get('Name'):continue
            key=n.get('Name')
            color=list(map(float,n.get('Diffuse','1,1,1').split(',')))
            file=next((t.get('File','') for t in n.iter('Texture') if t.get('Map')=='Diffuse'),'')
            tex=path.parent/'maps'/Path(file).name if '/maps/' in file else path.parent/Path(file).name
            result[key]=dict(color=color,hidden=n.get('Shader','').lower()=='nodraw',alpha=float(n.get('AlphaTest','0')),opacity=float(n.get('Opacity','1')),
                             image=str(tex) if file and tex.is_file() else '')
    return result


def prepare(data,options):
    records=data['bones']
    mapping,basis=skeleton(records,options.get('mapping'))
    parts=[p for p in data['parts'] if p['name'] not in options.get('exclude',[])]
    if not parts:raise ValueError('缺少角色网格')
    centers=np.array([b['bind'] for b in records])[:,:3,3]@basis.T
    origin=centers[mapping['hip']].copy()
    origin[2]=min((p['streams']['xyz']@basis.T)[:,2].min() for p in parts)
    centers-=origin
    for b,p in zip(records,centers):b['pivot']=p.tolist()
    for p in parts:
        a=p['streams']
        a['xyz']=(a['xyz']@basis.T-origin).astype('f')
        a['normal']=normalized(a['normal']@basis.T).astype('f')
        a['uv'][:,:,1]=1-a['uv'][:,:,1]
        for i,desc in enumerate(p['morph']):a['delta'+str(i)][:,1:]=a['delta'+str(i)][:,1:]@basis.T
        n=len(a['xyz'])
        w=a['weights']
        total=np.bincount(w[:,0].astype(int),w[:,2],minlength=n)
        w[:,2]/=total[w[:,0].astype(int)]
        missing=np.flatnonzero(total==0)
        if len(missing):
            if p['parent']:
                nearest=[b['name'] for b in records].index(p['parent'])
                dst=np.full(len(missing),nearest)
            else:dst=kd(centers).query(a['xyz'][missing])[1]
            a['weights']=np.vstack((w,np.column_stack((missing,dst,np.ones(len(missing)))))).astype('f')
        low=p['name'].lower()
        p['kind']='footwear' if any(s in low for s in ('shoe','boot','sandal','sneaker')) else 'hair' if any(s in low for s in ('hair','fringe','wig')) else 'garment' if any(
            s in low for s in ('shirt','dress','jean','coat','cardigan','jumper','tights','skirt','pants','outfit')) and low!='dressed' else 'body'
    return dict(bones=records,mapping=mapping,basis=basis.tolist(),origin=origin.tolist(),parts=parts)


def custom_shapes(points,joints):
    """Compactly supported, continuous fields apply the same fit to every visible layer."""
    x,y,z=points.T
    waist,chest,head,neck=(joints[k][2] for k in ('abdomen','chest','head','neck'))
    sh=abs(joints['lShldr'][0])
    side=np.tanh(x/.03)
    def weight(z0,r,half=10.):
        return np.exp(-((z-z0)/r)**2)*np.clip((half+.115-np.abs(x))/.115,0.,1.)
    face=np.clip((joints['head'][1]-y)/.064,0.,1.)
    center=head+.005
    def move(a=0.,b=0.,c=0.):
        return np.column_stack([np.broadcast_to(v,len(x)) for v in (a,b,c)]).astype('f')
    def swell(h,r,s,half):
        w=weight(h,r,half)
        return move(x*w*s,y*w*s)
    eye=weight(center+.044,.026,.075)*face
    mouth=weight(center-.008,.017,.04)*face
    return dict(waist=swell((waist+chest)*.5,.13,.18,.205),hip=swell(joints['hip'][2]-.055,.112,.15,.235),
        shoulder=move(.032*side*weight(joints['lShldr'][2],.118)*np.clip((np.abs(x)-.066)/.138,0,1)),
        arm=move(0,y*.25*np.clip((np.abs(x)-sh-.025)/.09,0,1)*weight(joints['lForeArm'][2],.23)),
        calf=swell(joints['rShin'][2]-.165,.11,.11,.28),thigh=swell(joints['rThigh'][2]-.21,.185,.095,.255),
        ankle=swell(joints['rFoot'][2]+.045,.062,.083,.27),neck=swell(neck,.051,.1,.072),
        head=move(x*.105*weight(head+.035,.13,.102)),cheek=move(.008*side*face*weight(center+.01,.03,.065)),
        jaw=move(.011*side*weight(center-.03,.034,.068)),brow=move(0,0,.008*face*weight(center+.069,.019,.063)),
        nose=move(0,-.009*weight(center+.025,.028,.002)*face*np.exp(-(x/.017)**2)),
        eyes=move(.006*side*eye),chin=move(0,0,-.008*face*weight(center-.044,.019,.025)),
        lip=move(.006*side*mouth),smile=move(.004*mouth*side,0,.007*mouth*np.clip(abs(x)/.025,0,1)),
        blink=move(0,0,-(z-center-.041)*eye*.86*np.exp(-((abs(x)-.032)/.016)**2)))


def material(dest,key,slot,mat):
    name=f'{key}_{slot}'
    texture='%ENGINE%/EngineAssets/Textures/white.dds'
    if mat.get('image'):
        image=Path(mat['image'])
        target=dest/(name+'_diff.dds')
        if image.suffix.lower()=='.dds':
            shutil.copyfile(image,target)
            for f in image.parent.glob(image.name+'.*'):
                if f.suffix[1:].isdigit():shutil.copyfile(f,str(target)+f.suffix)
        else:
            from PIL import Image
            with Image.open(image) as im:
                im.thumbnail((2048,2048))
                im.convert('RGBA').save(target)
        texture='objects/studio/imports/'+target.name
    color=','.join('%.6f'%max(0,min(1,k)) for k in mat['color'])
    m=ET.Element('Material',MtlFlags='524416',Shader='Illum',GenMask='0',StringGenMask='',SurfaceType='',
                 Diffuse=color,Specular='0.028,0.028,0.028',Opacity=str(mat.get('opacity',1)),Shininess='102',
                 AlphaTest=str(mat.get('alpha',0)),vertModifType='0',LayerAct='1')
    ET.SubElement(ET.SubElement(m,'Textures'),'Texture',Map='Diffuse',File=texture)
    ET.ElementTree(m).write(dest/(name+'.mtl'))


def contact_map(asset,info,points):
    """Bind clothing to a local patch of the body, independent of UV and material splits."""
    host=[]
    layers=[]
    for p,entry in zip(asset['parts'],info['parts']):
        if p['kind'] in ('hair','footwear'):continue
        a=p['streams']
        if p['kind']=='garment':
            layers.append(np.arange(entry['start'],entry['start']+entry['count']))
            continue
        # Some FBX exports join outer fabric to the body by material. Never
        # separate sewn vertices or push a continuous skin/lining seam apart.
        slots=[i for i,m in enumerate(p['materials']) if any(w in m['name'].casefold() for w in
               ('bikini','shirt','cloth','skirt','dress','sweater','jacket','pants'))]
        outer=np.isin(a['mat'],slots)
        ids=np.unique(a['tri'][~outer])+entry['start']
        host.append(ids)
        if outer.any():layers.append(np.setdiff1d(np.unique(a['tri'][outer])+entry['start'],ids))
    if not layers or not host:return np.empty((0,17),'<u4')
    ids=np.concatenate(host)
    contributors=np.concatenate(layers)
    if len(ids)<8:return np.empty((0,17),'<u4')
    tree=kd(points[ids])
    rows=[]
    for k in range(0,len(contributors),32768):
        targets=contributors[k:k+32768]
        dist,near=tree.query(points[targets],k=8)
        take=dist[:,0]<.065
        w=1/np.maximum(.0015,dist[take])**2
        w/=w.sum(1)[:,None]
        row=np.empty((len(w),17),'<u4')
        row[:,0]=targets[take]
        row[:,1:9]=ids[near[take]]
        row[:,9:]=w.astype('<f4').view('<u4')
        rows.append(row)
    return np.vstack(rows) if rows else np.empty((0,17),'<u4')


def publish(asset):
    """Write a compact stream for the plugin and a source archive for future re-fitting."""
    DEST.mkdir(parents=True,exist_ok=True)
    CACHE.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=CACHE) as tmp:
        folder=Path(tmp)
        raw=folder/'skin'
        info={k:v for k,v in asset.items() if k!='parts'}
        info.update(version=8,parts=[],morphs=[],materials=[])
        shapes={}
        start=0
        triangles=0
        chunks=[]
        images=[]
        archive={}
        for part_id,part in enumerate(asset['parts']):
            a=part['streams']
            for label,v in a.items():archive[f'{part_id}_{label}']=v
            n=len(a['xyz'])
            entry={k:v for k,v in part.items() if k not in ('streams','materials','parent')}
            entry.update(start=start,count=n,slots=[])
            entry['identity']=hashlib.sha256((entry['name']+'#'+str(sum(
                1 for a in info['parts'] if a['name']==entry['name']))).encode()).hexdigest()[:24]
            info['parts'].append(entry)
            for i,(label,lo,hi) in enumerate(part['morph']):
                m=a['delta'+str(i)].copy()
                m[:,0]+=start
                shapes.setdefault(label,[float(lo),float(hi),[]])[2].append(m)
            for i,mat in enumerate(part['materials']):
                polys=np.flatnonzero(a['mat']==i)
                from portrait import archive_maps
                slot=len(images)
                maps=archive_maps(mat.get('maps',{}))
                images.append(mat)
                entry['slots'].append(slot)
                info['materials'].append(dict(name=mat['name'],part=part_id,maps=maps,issues=mat.get('issues',[]),
                    identity=hashlib.sha256((part['name']+'#'+mat['name']+'#'+str(sum(
                        1 for t in info['materials'] if t['name']==mat['name'] and info['parts'][t['part']]['name']==part['name']))).encode()).hexdigest()[:24],color=mat['color'],hidden=bool(mat.get("hidden")),
                    alpha=mat.get('alpha',0),opacity=mat.get('opacity',1),texture=bool(mat['image'])))
                for j in range(0,len(polys),18000):
                    tri=polys[j:j+18000]
                    faces=a['tri'][tri].ravel()+start
                    uv=a['uv'][tri].reshape(-1,2)
                    # One render vertex per position and UV seam. Keep the original
                    # source index explicitly, including coincident garment layers.
                    # Split opposite tangent handedness even if the seam shares an identical UV.
                    du,dv=uv.reshape(-1,3,2)[:,1]-uv[::3],uv.reshape(-1,3,2)[:,2]-uv[::3]
                    det=du[:,0]*dv[:,1]-du[:,1]*dv[:,0]
                    entry['degenerate_uv']=entry.get('degenerate_uv',0)+int(np.sum(abs(det)<1.e-10))
                    entry['negative_uv']=entry.get('negative_uv',0)+int(np.sum(det<0))
                    stream=np.empty((len(faces),4),dtype='<u4')
                    stream[:,0]=faces
                    stream[:,1:3]=uv.astype('<f4').view('<u4')
                    stream[:,3]=np.repeat(det<0,3)
                    unique,idx=np.unique(stream,axis=0,return_inverse=True)
                    chunks.append((slot,unique[:,:3].copy(),idx.ravel().astype('<u4')))
                    triangles+=len(tri)
            start+=n
        pos=np.vstack([part['streams']['xyz'] for part in asset['parts']])
        normals=np.vstack([part['streams']['normal'] for part in asset['parts']])
        bones=asset['bones']
        mapping=asset['mapping']
        points={name:np.array(bones[idx]['pivot']) for name,idx in mapping.items()}
        for name,parent in [('abdomen','hip'),('abdomen2','abdomen'),('neck','head')]:points.setdefault(name,points[parent])
        info['native']=list(shapes)
        for label,v in custom_shapes(pos,points).items():
            ids=np.flatnonzero((v*v).sum(1)>1e-11)
            if len(ids):
                shapes['edit/'+label]=[-1.,1.,[np.column_stack((ids,v[ids])).astype('f')]]
        # Outer tops need extra ease around the waist over a separate
        # waistband as the thighs flex. Keep this corrective out of native.
        bottoms=[p for p in info['parts'] if p['kind']=='garment' and
                 any(k in p['name'].casefold() for k in ('jean','pants','trouser','skirt'))]
        if bottoms:
            info['waist_slots']=[j for p in bottoms for j in p['slots']]
            hemlines=[]
            for p in info['parts']:
                if p['kind']!='garment' or p in bottoms:continue
                ids=np.arange(p['start'],p['start']+p['count'])
                x,y,z=pos[ids].T
                h=points['hip'][2]
                if z.max()<points['chest'][2] or z.min()>h+.1:continue
                r=np.sqrt(x*x+y*y)
                falloff=np.exp(-((z-h+.055)/.14)**2)*np.clip((.29-r)/.08,0.,1.)
                delta=normalized(np.column_stack((x,y,np.zeros_like(x))))*(falloff*.014)[:,None]
                keep=np.flatnonzero(falloff>.0005)
                if len(keep):hemlines.append(np.column_stack((ids[keep],delta[keep])).astype('f'))
            if hemlines:shapes['fit/waistband']=[0.,1.,hemlines]
        verts=np.column_stack((pos,normals)).astype('<f4')
        weights=[]
        for desc,p in zip(info['parts'],asset['parts']):
            w=p['streams']['weights'].copy()
            w[:,0]+=desc['start']
            weights.append(w)
        weights=np.vstack(weights).astype('<f4')
        deltas=[]
        for i,(name,(lo,hi,values)) in enumerate(shapes.items()):
            info['morphs'].append(dict(name=name,min=lo,max=hi))
            delta=np.vstack(values)
            deltas.append(np.column_stack((delta[:,0],np.full(len(delta),i),delta[:,1:])).astype('<f4'))
        delta=np.vstack(deltas)
        if (start>2000000 or len(chunks)>512 or len(images)>256 or len(shapes)>2048 or
            not all(np.isfinite(a).all() for a in (verts,weights,delta))):raise ValueError('模型过大或网格数值异常')
        if min(pos[:,2])<-.5 or abs(pos).max()>40:raise ValueError('角色尺寸或轴向异常，请检查原文件单位')
        info.update(vertices=start,triangles=triangles,weights=len(weights),batches=len(chunks),
                    height=float(pos[:,2].max()),bounds=(pos.max(0)-pos.min(0)).tolist())
        anchors=contact_map(asset,info,pos)
        info['patches']=len(anchors)
        with raw.open('wb') as f:
            f.write(struct.pack('<4s7I',b'VSR8',len(verts),len(weights),len(delta),len(chunks),len(bones),len(shapes),len(images)))
            verts.tofile(f)
            weights.tofile(f)
            delta.tofile(f)
            for slot,unique,idx in chunks:
                f.write(struct.pack('<3I',slot,len(unique),len(idx)))
                unique.tofile(f)
                idx.tofile(f)
            f.write(struct.pack('<I',len(anchors)))
            anchors.tofile(f)
        np.savez(folder/'edit.npz',**archive)
        digest=hashlib.sha256(json.dumps(info,sort_keys=True,allow_nan=False).encode())
        for path in [raw,*[Path(m['image']) for m in images if m.get('image')]]:
            with path.open('rb') as f:
                for block in iter(lambda:f.read(1048576),b''):digest.update(block)
        key=digest.hexdigest()[:32]
        info['id']=key
        for i,mat in enumerate(images):material(folder,key,i,mat)
        raw.rename(folder/(key+'.vsr'))
        (folder/'edit.npz').rename(folder/(key+'.npz'))
        for file in folder.iterdir():
            dest=DEST/file.name
            if not dest.exists():file.replace(dest)
        from studio_model import atomic
        atomic(DEST/(key+'.json'),info)
        return info


def convert_person(path,options=None):
    options=options or {}
    path=Path(path).resolve(strict=True)
    CACHE.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=CACHE) as stage:
        folder=extract(path,Path(stage),options)
        material_map=read_materials([path.with_suffix('.mtl')]) if path.with_suffix('.mtl').is_file() else {}
        material_map.update(options.get('materials',{}))
        return publish(prepare(bank(folder,material_map),options))


@lru_cache(maxsize=32)
def load_asset(key):
    if not re.fullmatch('[a-f0-9]{32}',key):raise ValueError('无效骨架编号')
    f=DEST/(key+'.json')
    data=json.loads(f.read_text(encoding='utf-8'))
    if data['version']!=8 or data['id']!=key:raise ValueError('角色资源与版本不一致')
    return data


@lru_cache(maxsize=64)
def collision_roles(key):
    """Semantic, per-material contact layer. Keep imported material and mesh IDs intact."""
    info=load_asset(key)
    roles=[]
    for material in info['materials']:
        part=info['parts'][material['part']]
        name=material['name'].casefold()
        part_name=part['name'].casefold()
        text=part_name+' '+name
        if part['kind']=='hair' or any(k in name for k in ('hair','fringe','wig')):
            layer=5
        elif part['kind']=='footwear':
            layer=0
        elif part['kind']=='garment':
            if any(k in text for k in ('coat','cardigan','jacket','overcoat','blazer')):
                layer=4
            elif any(k in text for k in ('tights','jeans','pants','trousers','stocking','underlayer','lining')):
                layer=2
            else:
                layer=3
        elif any(k in name for k in ('lining','underwear','swim','bikini','shirt','cloth','dress','pants','skirt','jacket')):
            layer=2 if 'lining' in name else 3
        elif name=='base' or any(k in name for k in ('eyelash','eyeliner','brow','cornea','lacrimal',
                                                     'eyeball','eye','pupil','iris','teeth','tongue','nostril','mouth','insert')) or name=='liner':
            layer=0
        else:
            layer=1
        # Distinct garments at the same authored layer retain independent
        # geometry. All body regions and all hair regions share their layer.
        group=material['part']+1 if 2<=layer<=4 else 0
        roles.append((layer<<16)|group if layer else 0)
    return struct.pack('<4sI',b'VSC1',len(roles))+struct.pack('<'+'I'*len(roles),*roles)


def prepare_collision_roles(key):
    """Derived sidecar; older scenes and portable packages need no migration."""
    path=DEST/(key+'.vsc')
    encoded=collision_roles(key)
    if path.is_file() and path.read_bytes()==encoded:return
    with tempfile.NamedTemporaryFile(dir=DEST,delete=False) as stream:
        stream.write(encoded)
    Path(stream.name).replace(path)


def unpack(key):
    info=load_asset(key)
    data={k:info[k] for k in ('bones','basis','origin','mapping')}
    data['parts']=[]
    with np.load(DEST/(key+'.npz'),allow_pickle=False) as source:
        for i,row in enumerate(info['parts']):
            streams={k.partition('_')[2]:source[k] for k in source if k.startswith(str(i)+'_')}
            mats=[dict(info['materials'][j],image=str(DEST/f'{key}_{j}_diff.dds') if info['materials'][j]['texture'] else '') for j in row['slots']]
            data['parts'].append(dict(name=row['name'],kind=row['kind'],morph=row['morph'],streams=streams,materials=mats))
    return data


def fit_item(key,path,mode='garment',align='source',margin=.005,adjust=(0,0,0,1),only=None,materials=None):
    """Project a separate garment or hairstyle onto the host in bind space."""
    if mode not in ('hair','garment') or align not in ('source','auto','studio','lower','full') or not .0<=margin<=.08 or not .01<=adjust[3]<=100:
        raise ValueError('装配方式、间隙或比例无效')
    CACHE.mkdir(parents=True,exist_ok=True)
    data=unpack(key)
    with tempfile.TemporaryDirectory(dir=CACHE) as stage:
        path=Path(path).resolve(strict=True)
        bank_mtl=read_materials([path.with_suffix('.mtl')]) if path.with_suffix('.mtl').is_file() else {}
        bank_mtl.update(materials or {})
        source=bank(extract(path,Path(stage),dict(only=only or [])),bank_mtl)
        base=[p for p in data['parts'] if p['kind']=='body']
        if not base:raise ValueError('缺少身体参照网格')
        points=np.vstack([part['streams']['xyz'] for part in base])
        normals=np.vstack([part['streams']['normal'] for part in base])
        # A sparse influence table transfers skin and shape deltas without
        # assuming that garment and body have matching vertex IDs.
        tree=kd(points)
        from scipy.sparse import csr_matrix
        offset=0
        weights=[]
        shapes={}
        for part in base:
            a=part['streams']
            w=a['weights'].copy()
            w[:,0]+=offset
            weights.append(w)
            for i,(label,*_) in enumerate(part['morph']):
                d=a['delta'+str(i)]
                shapes.setdefault(label,np.zeros_like(points))[offset+d[:,0].astype(int)]=d[:,1:]
            offset+=len(a['xyz'])
        w=np.vstack(weights)
        skin=csr_matrix((w[:,2],(w[:,0].astype(int),w[:,1].astype(int))),shape=(len(points),len(data['bones'])))
        raw=np.vstack([p['streams']['xyz'] for p in source['parts']])
        scale=np.eye(3)
        shift=np.zeros(3)
        if align=='source':
            scale=np.asarray(data['basis'])
            shift=-np.asarray(data['origin'])
        if align in ('auto','lower','full'):
            pivot=lambda k:np.array(data['bones'][data['mapping'][k]]['pivot'])
            extent=np.maximum(.0001,np.ptp(raw,axis=0))
            top=raw.max(0)
            bottom=raw.min(0)
            origin=(top+bottom)*.5
            ref=pivot('hip')
            shoulder=(pivot('rShldr')+pivot('lShldr'))*.5
            if mode=='hair':
                anchor=pivot('head')+np.array([0.,0.,.168])
                origin[2]=top[2]
                ratio=.245/extent[0]
            elif align=='lower':
                anchor=ref+[0,0,.088]
                origin[2]=top[2]
                ratio=abs(pivot('lThigh')[0]-pivot('rThigh')[0])*2.5/extent[0]
            else:
                anchor=shoulder+[0,-.02,.055]
                origin[2]=top[2]
                if align=='full':ratio=(anchor[2]-.065)/extent[2]
                elif extent[0]>1.38*extent[2]:
                    ratio=np.linalg.norm(pivot('lHand')-pivot('rHand'))*1.03/extent[0]
                else:ratio=np.linalg.norm(pivot('lShldr')-pivot('rShldr'))*1.42/extent[0]
            # A garment exported in studio metres may already be registered
            # much more accurately than a silhouette estimate.
            if align=='auto':
                sample=raw[::max(1,len(raw)//512)]
                choices=[(scale,shift),(np.asarray(data['basis']),-np.asarray(data['origin'])),(scale*ratio,anchor-ratio*origin)]
                scale,shift=min(choices,key=lambda tr:float(np.quantile(tree.query(sample@tr[0].T+tr[1])[0],.78)))
            else:
                scale*=ratio
                shift=anchor-ratio*origin
        sequence=[b['name'] for b in data['bones']]
        same=align=='source' and sequence==[b['name'] for b in source['bones']]
        for part in source['parts']:
            a=part['streams']
            xyz=(a['xyz']@scale.T+shift)*adjust[3]+np.array(adjust[:3])
            a['normal']=normalized(a['normal']@scale.T).astype('f')
            a['uv'][:,:,1]=1-a['uv'][:,:,1]
            dist,near=tree.query(xyz,k=4)
            blend=1/np.maximum(dist,.001)**2
            blend/=blend.sum(1)[:,None]
            v=csr_matrix((blend.ravel(),(np.repeat(np.arange(len(xyz)),4),near.ravel())),shape=(len(xyz),len(points)))
            directions=normalized(v@normals)
            distance=np.sum(directions*(xyz-v@points),axis=1)
            correction=np.where(dist[:,0]<.065,np.clip(margin-distance,0,.035),0)
            a['xyz']=(xyz+directions*correction[:,None]).astype('f')
            # Preserve compatible authored weights and shape keys, including
            # helper bones. Loose geometry takes the interpolated influence path.
            original=a['weights']
            if same and len(original) and len(np.unique(original[:,0]))==len(xyz):
                idx=original[:,0].astype(int)
                original[:,2]/=np.bincount(idx,original[:,2])[idx]
            elif mode=='hair':
                a['weights']=np.column_stack((np.arange(len(xyz)),np.full(len(xyz),data['mapping']['head']),np.ones(len(xyz)))).astype('f')
            else:
                weights=(v@skin).tocoo()
                a['weights']=np.column_stack((weights.row,weights.col,weights.data)).astype('f')
            if same:
                for i in range(len(part['morph'])):a['delta'+str(i)][:,1:]=a['delta'+str(i)][:,1:]@scale.T*adjust[3]
            else:
                for i in range(len(part['morph'])):a.pop('delta'+str(i))
                part['morph']=[]
            for name,delta in shapes.items():
                if any(name==m[0] for m in part['morph']):continue
                d=v@delta
                ids=np.flatnonzero((d*d).sum(1)>1e-11)
                if len(ids):
                    a['delta'+str(len(part['morph']))]=np.column_stack((ids,d[ids])).astype('f')
                    part['morph'].append([name,0,1])
            part['kind']=mode
            data['parts'].append(part)
        return publish(data)
