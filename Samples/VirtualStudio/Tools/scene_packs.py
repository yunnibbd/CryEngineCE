"""Versioned local scene packages. Payloads are scene data, with no extraction or script execution."""
import copy
import hashlib
import json
from pathlib import Path
import re
import zipfile
from studio_model import LIBRARY, Document, atomic
from resources import verify,actor_files
from tracks import paths
from world import people

STORE = LIBRARY/'Packages'
NAME = re.compile(r'[a-z0-9][a-z0-9_-]{0,47}')


def check_skeleton(key):
    from rig_asset import load_asset,DEST
    import struct
    info=load_asset(key)
    base='imports/'+key
    names=[base+e for e in ['.vsr','.npz','.json']]+[base+'_'+str(i)+'.mtl' for i in range(len(info['materials']))]
    verify(names)
    with (DEST/(key+'.vsr')).open('rb') as f:
        head=f.read(32)
        if len(head)!=32:raise ValueError('人物蒙皮头不完整')
        magic,n,w,d,b,j,m,s=struct.unpack('<4s7I',head)
        if (magic!=b'VSR8' or n!=info['vertices'] or w!=info['weights'] or b!=info['batches'] or j!=len(info['bones'])
            or m!=len(info['morphs']) or s!=len(info['materials'])):raise ValueError('骨架与蒙皮不匹配')
        f.seek(n*24+w*12+d*20,1)
        for _ in range(b):
            chunk=f.read(12)
            if len(chunk)!=12:raise ValueError('人物蒙皮缺少分块')
            slot,verts,idx=struct.unpack('<3I',chunk)
            if slot>=s or verts>60000 or idx>60000 or idx%3:raise ValueError('无效角色分块')
            f.seek(verts*12+idx*4,1)
        if 'patches' in info:
            count=f.read(4)
            if len(count)!=4 or struct.unpack('<I',count)[0]!=info['patches'] or not 0<=info['patches']<=n:
                raise ValueError('衣物接触数据无效')
            f.seek(info['patches']*68,1)
        if f.tell()!=f.seek(0,2):raise ValueError('人物蒙皮数据长度异常')
    return names


def deps(data):
    names=set()
    # Only sample boundaries that can change a mesh or visibility.
    d=Document()
    d.data=copy.deepcopy(data)
    d.validate_data(d.data)
    if d.world.get('pose_cache'):
        from pose_cache import dependencies
        names.update(dependencies(d))
    for node in d.nodes.values():
        kind=node['kind']
        if node.get('skeleton'):names.update(check_skeleton(node['skeleton']))
        if node.get('portrait'):
            from portrait import dependencies
            names.update(dependencies(node))
        if kind=='mesh':names.add('imports/'+node['asset']+'.cgf')
        if node.get('animated'):names.add('imports/'+node['asset']+'.vsa')
        if kind in ('block','ball','chair','sedan'):names.add(kind+'.cgf')
    changed={'kit','form','solid','triangles','strands','visible','hair','jumper','pants','shoes','chairVisible','carVisible','cove'}
    times={float(t) for t,row in data['keys'].items() if any(k in changed for _,k,_ in paths(row))}
    times.update(t for t,_,k,_ in data['events'] if k in changed)
    for t in [None,*sorted(times)]:
        if t is not None:d.evaluate(t)
        for id in people(d.state):
            actor=d.state[id]
            if actor['visible'] and not d.nodes[id].get('skeleton'):names.update(actor_files(actor))
        for key,name in [('chairVisible','chair.cgf'),('carVisible','sedan.cgf'),('cove','cove.cgf')]:
            if d.state['view'][key]:names.add(name)
    return sorted(names)


def preflight(data):
    required=deps(data)
    verify(required+['look_1000.cdf','look_1100.cdf'])
    return required


def build(doc, path, package, version):
    if not NAME.fullmatch(package) or not 1<=version<=9999:raise ValueError('无效包名或版本号')
    info=dict(format=1,id=package,version=version,requires=preflight(doc.data))
    with zipfile.ZipFile(path,'x',compression=zipfile.ZIP_DEFLATED) as file:
        file.writestr('manifest.json',json.dumps(info))
        file.writestr('scene.json',json.dumps(doc.data,allow_nan=False))


def install(path):
    with zipfile.ZipFile(path) as z:
        if sorted(z.namelist())!=['manifest.json','scene.json']:raise ValueError('仅支持包含清单和场景数据的内容包')
        if any(o.file_size>16*1024*1024 for o in z.infolist()):raise ValueError('内容包超出大小上限')
        info=json.loads(z.read('manifest.json'))
        data=json.loads(z.read('scene.json'))
    id=info['id']
    v=info['version']
    if not NAME.fullmatch(id) or info['format']!=1 or type(v)!=int or not 1<=v<=9999:
        raise ValueError('内容包清单无效')
    d=Document()
    legacy=data.get('schema')==1
    d.validate_data(data)
    required=preflight(data)
    if required!=info['requires']:
        aliases={'motion':1,'fancy':2,'soleil':3}
        def upgraded(name):
            old=re.fullmatch(r'(motion|fancy|soleil)_(shirt|jumper)\.cdf',name)
            if not old:return name
            return 'look_%d%d00.cdf'%(aliases[old[1]],int(old[2]=='jumper'))
        if not legacy or sorted(upgraded(f) for f in info['requires'])!=required:
            raise ValueError('依赖清单不一致')
    current=STORE/(id+'.json')
    if current.exists() and json.loads(current.read_text(encoding='utf-8'))['version']>=v:
        raise ValueError('版本未提高，保留当前版本')
    digest=hashlib.sha256(Path(path).read_bytes()).hexdigest()
    # Commit scene first. The active manifest changes last.
    source=STORE/(id+'-'+str(v)+'-'+digest[:12]+'.vstudio')
    atomic(source,data)
    atomic(current,dict(version=v,sha256=digest,file=source.name))
    return id


def installed():
    for f in sorted(STORE.glob('*.json')):
        entry=json.loads(f.read_text(encoding='utf-8'))
        file=STORE/entry['file']
        if file.resolve().parent==STORE.resolve() and file.suffix=='.vstudio' and file.is_file():
            yield f.stem,entry['version'],file


def remove(id):
    if not NAME.fullmatch(id):raise ValueError('无效包名')
    manifest=STORE/(id+'.json')
    if not manifest.is_file():raise ValueError('未安装')
    manifest.replace(STORE/(id+'.inactive'))
