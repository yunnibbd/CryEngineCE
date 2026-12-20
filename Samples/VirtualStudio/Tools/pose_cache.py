"""Versioned external animation cache. Each clip is immutable, with an atomic scene reference.
The shape basis stays with the rig. Store bone transforms and modal coordinates rather
than one copy of the mesh per frame. Final skinning, UV frames and the one-sided fit
are render-time operations, shared by live and cached poses.
"""
from copy import deepcopy
from functools import lru_cache
from pathlib import Path
import hashlib
import math
import re
import tempfile
import numpy as np
from portrait import digest
from portrait_rig import Dynamics,channels,direct_gaze
from rig_asset import load_asset,DEST
from live_pose import solve,expressions
from world import resolve,people

TRACKS={'bones':'骨骼','expression':'表情','soft':'软体','cloth':'布料','hair':'发束'}
VERSION=2


def signature(doc):
    w=doc.world
    rigs={n:[v.get('skeleton'),{k:x for k,x in v.get('portrait',{}).items()
        if k in ('enabled','guides','mapping','convergence','motion','zones','corrections')}] for n,v in w['nodes'].items()}
    return digest([VERSION,rigs,{k:w.get(k)for k in ('bindings','duets','machines','curves','layers','locks','variables','bakes')},
                   {k:doc.data.get(k) for k in ('keys','duration','range','muted','modes','events')}])


def status(doc):
    m=doc.world.get('pose_cache')
    if not m:return ''
    if m.get('version')!=VERSION:return '绑定版本已变化'
    for n,row in m['cast'].items():
        actor=doc.nodes.get(n,{})
        if actor.get('skeleton')!=row['key']:return '演员装配已更换'
        if actor.get('portrait',{}).get('guides')!=row['guides']:return '引导数据已变更'
    if signature(doc)!=m['signature']:return '动画轨道或动力学参数已变化'
    return ''


def file_hash(path):
    with path.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()


def name(row):
    sha=row['sha']
    if not re.fullmatch('[a-f0-9]{64}',sha):raise ValueError('无效缓存文件名')
    return sha+'.v9c'


@lru_cache(5)
def read(sha,stamp,size):
    f=DEST/name(dict(sha=sha))
    if not 0<size<=512*1024**2 or file_hash(f)!=sha:raise ValueError('动作缓存校验失败 '+f.name)
    # Fixed-width, little-endian float rows. Never deserialize objects.
    return np.fromfile(f,dtype='<f4')


def array(meta,row):
    f=DEST/name(row)
    if not f.is_file():raise ValueError('缺少烘焙缓存 '+f.name)
    info=load_asset(row['key'])
    count=math.ceil((meta['stop']-meta['start'])*meta['rate']-1.e-8)+1
    width=len(info['bones'])*19+len(info['morphs'])+40
    st=f.stat()
    if st.st_size!=count*width*4:raise ValueError('动作缓存长度与人物不符')
    return read(row['sha'],st.st_mtime_ns,st.st_size).reshape(count,width)


def dependencies(doc):
    meta=doc.world.get('pose_cache')
    if not meta:return []
    if (meta.get('version')!=VERSION or not 0<=meta['start']<meta['stop']<=600 or
        meta['rate'] not in (12,15,24,30,48,60,120) or not set(meta['groups'])<=TRACKS.keys()):
        raise ValueError('无效的动作缓存')
    result=[]
    for row in meta['cast'].values():
        array(meta,row)
        result.append('imports/'+name(row))
    return result


def evaluate(doc,t):
    s=doc.state
    s.cache_frame={}
    meta=doc.world.get('pose_cache')
    if not meta or not meta.get('play') or not meta['start']<=t<=meta['stop']:return
    s.cache_warning=status(doc)
    if s.cache_warning:return
    idx=round((t-meta['start'])*meta['rate'])
    for n,row in meta['cast'].items():
        data=array(meta,row)
        frame=data[len(data)-1 if t==meta['stop'] else min(idx,len(data)-1)]
        info=load_asset(row['key'])
        k=len(info['bones'])*19
        if not np.isfinite(frame).all():raise ValueError('无效姿态数据')
        s.cache_frame[n]=(frozenset(meta['groups']),frame[:k].reshape(-1,19).copy(),frame[k:-40].copy(),frame[-40:].copy())


def replace(doc,rate,groups,progress=None,start=None,stop=None):
    if not set(groups)<=TRACKS.keys():raise ValueError('无效的缓存轨道')
    sample=type(doc)()
    sample.data=deepcopy(doc.data)
    sample.world.pop('pose_cache',None)
    def update(frac):
        if progress:progress(int(frac*10000),10000)
    steps=sample.bake(rate,start,stop,lambda j,n:update(.65*j/n))
    a=next(iter(sample.world['bakes'].values()))
    start,stop=a['start'],a['stop']
    total=len(a['samples'])
    live=[n for n,v in sample.nodes.items()if v.get('portrait',{}).get('enabled')]
    meta=dict(version=VERSION,groups=sorted(groups),cast={},play=True,signature=signature(sample),
              rate=rate,start=start,stop=stop)
    if groups and live:
        dynamics=Dynamics()
        previous={}
        motion_states={}
        with tempfile.TemporaryDirectory(dir=DEST) as tmp:
            for n in live:
                key=sample.nodes[n]['skeleton']
                desc=load_asset(key)
                if (19*len(desc['bones'])+len(desc['morphs'])+40)*total*4>512*1024**2:
                    raise ValueError('单角色缓存过大，请缩短区间')
            for i in range(total):
                update(.65+.34*i/total)
                t=min(stop,start+i/rate)
                sample.evaluate(t)
                world=resolve(sample.state)
                for n in live:
                    cfg=sample.nodes[n]['portrait']
                    p=world[n]
                    direct_gaze(world,n,people(world),cfg)
                    p['_cursor']=t
                    p['_modes']=dynamics.values(n,p,cfg,t)
                    info=load_asset(cfg['source'])
                    with (Path(tmp)/n).open('ab')as f:
                        frame=solve(info['id'],p,config=cfg,previous=previous.get(n),time_step=1./rate,
                                    motion_state=motion_states.setdefault(n,{}))
                        previous[n]=frame
                        frame.tofile(f)
                        expressions(info,p,cfg).tofile(f)
                        channels(info,cfg,p).tofile(f)
            for n in live:
                file=Path(tmp)/n
                sha=file_hash(file)
                cfg=sample.nodes[n]['portrait']
                row=dict(key=cfg['source'],guides=cfg['guides'],sha=sha)
                dest=DEST/name(row)
                if not dest.exists() or file_hash(dest)!=sha:file.replace(dest)
                meta['cast'][n]=row
        sample.world['pose_cache']=meta
        dependencies(sample)
    update(1.)
    doc.checkpoint()
    doc.world['bakes']=sample.world['bakes']
    doc.world.pop('pose_cache',None)
    if meta['cast']:doc.world['pose_cache']=meta
    doc.state.cache_frame={}
    return steps
