"""Data-only local transfer of authored assets between matching Win64 installations."""
import json
import os
from pathlib import Path
import re
import shutil
import tempfile
import zipfile
from character import ASSETS
from pose_cache import file_hash
from scene_packs import preflight
from resources import verify
from studio_model import Document,LIBRARY,atomic

ITEM=re.compile(r'imports/(?:map)?[a-f0-9]{32}(?:_[a-z0-9_]+)?\.(?:vsr|json|npz|mtl|dds(?:\.\d{1,2})?|v9g|cgf|vsa)|imports/[a-f0-9]{64}\.v9c|speech/[a-f0-9]{64}\.wav')
MAX_BYTES=4*1024**3


def files(doc):
    required=verify(preflight(doc.data))
    for name in required:
        if not name.startswith('imports/'):continue
        if not ITEM.fullmatch(name):raise ValueError('外部依赖不受支持 '+name)
        path=ASSETS/name
        yield name,path
        if name.endswith('.dds'):
            for part in sorted(path.parent.glob(path.name+'.*')):
                rel='imports/'+part.name
                if ITEM.fullmatch(rel):yield rel,part
    for sha in {line['key'] for line in doc.data.get('lines',[])}:
        yield 'speech/'+sha+'.wav',LIBRARY/'Dialogue'/(sha+'.wav')


def bundle(doc,path):
    source=dict(files(doc))
    if sum(p.stat().st_size for p in source.values())>MAX_BYTES:raise ValueError('拆分作品后再传送')
    manifest=dict(version=1,requires='VirtualStudio Windows V9',files={k:file_hash(p)for k,p in source.items()})
    with zipfile.ZipFile(path,'x',zipfile.ZIP_DEFLATED,compresslevel=1) as archive:
        archive.writestr('scene.json',json.dumps(doc.data,allow_nan=False))
        archive.writestr('manifest.json',json.dumps(manifest))
        for key,file in source.items():archive.write(file,key)


def receive(path,output):
    if Path(output).exists():raise FileExistsError(output)
    added=[]
    root=ASSETS/'imports'
    root.mkdir(exist_ok=True)
    dialogue=LIBRARY/'Dialogue'
    with zipfile.ZipFile(path) as z,tempfile.TemporaryDirectory(dir=root) as temp:
        members=z.infolist()
        if (len(members)>6000 or len(set(m.filename.lower() for m in members))!=len(members)
            or sum(m.file_size for m in members)>MAX_BYTES+32*1024**2
            or any(z.getinfo(k).file_size>16*1024**2 for k in ['scene.json','manifest.json'])):
            raise ValueError('传输包目录或长度无效')
        info=json.loads(z.read('manifest.json'))
        work=json.loads(z.read('scene.json'))
        if info['version']!=1 or set(z.namelist())!={'manifest.json','scene.json',*info['files']}:
            raise ValueError('清单不一致')
        pending=[]
        for name,sha in info['files'].items():
            if not ITEM.fullmatch(name):raise ValueError('非法资源名')
            file=Path(temp)/Path(name).name
            dest=(dialogue if name.startswith('speech/') else root)/file.name
            if dest.is_symlink():raise ValueError('请使用本地资源文件')
            with z.open(name) as a,file.open('xb') as b:shutil.copyfileobj(a,b)
            if file_hash(file)!=sha or (file.suffix in ('.wav','.v9c') and file.stem!=sha):
                raise ValueError('校验失败 '+name)
            if dest.exists():
                if file_hash(dest)!=sha:raise ValueError('同名资源内容不同，原文件未改动 '+name)
            else:pending.append((file,dest))
        try:
            for src,dst in pending:
                dst.parent.mkdir(exist_ok=True,parents=True)
                # On Windows rename never replaces an existing destination.
                if dst.exists():raise FileExistsError(dst)
                os.rename(src,dst)
                added.append(dst)
            d=Document()
            d.validate_data(work)
            d.data=work
            if set(dict(files(d)))!=set(info['files']):raise ValueError('作品引用与明细不同')
            atomic(Path(output),work)
        except BaseException:
            for f in added:f.unlink(missing_ok=True)
            from rig_asset import load_asset
            load_asset.cache_clear()
            raise
    return len(added)
