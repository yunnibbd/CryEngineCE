"""Resolve the local files for a scene without loading the model or executing package code."""
from collections import Counter
from itertools import product
from pathlib import Path
import re
import xml.etree.ElementTree as XML

from character import ASSETS, HAIR, PANTS, SHOES, TOPS,look_name
from native_catalogue import KITS


def actor_files(actor):
    names=[look_name(actor)]
    kit=actor.get('kit',0)
    if kit:
        for n in ('vs_liner','outfit%02d'%kit):names.extend([n+'.skin',n+'.mtl'])
    if actor.get('solid'):
        body='vs_liner' if kit else 'vs_coveredbody' if actor['jumper'] in (2,4,5,6) else 'vs_body'
        names.append(body+'.vsm')
    if actor.get('triangles'):
        from surface_basis import TOPS as UPPER,PANTS as LOWER
        if kit:names.append('outfit%02d.vsm'%kit)
        else:names.extend([UPPER[int(actor['jumper'])]+'.vsm',LOWER[int(actor['pants'])]+'.vsm'])
    if actor.get('strands'):
        names.extend('fiber%02d.'%max(1,int(actor['hair']))+ext for ext in ('skin','mtl','vsm'))
    return names


def catalogue():
    sets = product(range(1,len(HAIR)),range(len(TOPS)),range(len(PANTS)),range(len(SHOES)))
    from surface_basis import TOPS as UPPER,PANTS as LOWER,BODIES
    extra=['vs_liner']+['outfit%02d'%k for k in range(1,len(KITS)+1)]+['fiber%02d'%k for k in range(1,len(HAIR))]
    return (['look_%d%d%d%d.cdf' % item for item in sets] + ['sedan.cgf','chair.cgf','cove.cgf']
            +[n+'.vsm' for n in UPPER+LOWER+BODIES]+[n+'.'+ext for n in extra for ext in ('skin','mtl','vsm')])


def verify(names, base=ASSETS):
    """Check each local dependency once. Engine assets are resolved by CryPak."""
    base = Path(base).resolve()
    checked, errors = set(), []
    def visit(name, parent):
        name = name.replace('\\','/')
        if name.lower().startswith('%engine%/'):return
        name = name.removeprefix('objects/studio/')
        if not re.fullmatch(r'(?:imports/)?[a-zA-Z0-9_-]+\.(?:cdf|mtl|cgf|chr|skin|dds|json|vsm|vsa|vsr|v9g|v9c|npz)',name):
            raise ValueError('无效本机资源引用  '+parent+' → '+name)
        if name in checked:return
        checked.add(name)
        file = (base/name).resolve()
        if file.parent not in (base,base/'imports') or not file.is_file() or not file.stat().st_size:
            errors.append(parent+' → '+name)
            return
        if file.suffix=='.v9g':
            import struct
            with file.open('rb') as fh:header=fh.read(12)
            if len(header)!=12:raise ValueError('近景引导数据不完整')
            magic,n,m=struct.unpack('<4sII',header)
            if magic!=b'VSG9' or n>2000000 or m>16000000 or file.stat().st_size!=12+n+20*m:
                raise ValueError('近景引导数据损坏 '+name)
        if file.suffix=='.vsa':
            import struct
            with file.open('rb') as fh:header=fh.read(12)
            if len(header)!=12:raise ValueError('顶点动画文件头不完整')
            magic,n,m=struct.unpack('<4sII',header)
            if magic!=b'VSA1' or not n or m<2 or n*m*24>256*1024**2 or file.stat().st_size!=12+n*m*24:
                raise ValueError('顶点动画损坏 '+name)
        if file.suffix=='.vsm':
            import struct
            with file.open('rb') as fh:header=fh.read(24)
            if len(header)!=24:raise ValueError('碰撞数据缺少文件头  '+name)
            magic,kind,n,tr,m,e=struct.unpack('<6I',header)
            size={1:m*28+e*16+n*32,2:n*4+m,3:n*4}.get(kind,0)
            trailing=file.stat().st_size-24-size
            valid_trim=kind==2 and 0<trailing<=8*m and trailing%8==0
            if (magic!=0x34534456 or not size or (trailing and not valid_trim)
                    or not 0<m<=100000 or not 0<n<=100000 or not 0<tr<=300000
                    or (kind==1 and not 0<e<=100000) or (kind==3 and m*22>n)):
                raise ValueError('动态网格数据损坏  '+name)
            if valid_trim:
                with file.open('rb') as fh:
                    fh.seek(24+4*n)
                    movable=fh.read(m)
                    links=fh.read()
                seen=set()
                for node,host in struct.iter_unpack('<II',links):
                    if node>=m or host>=m or movable[node] or not movable[host] or node in seen:
                        raise ValueError('装饰片绑定损坏  '+name)
                    seen.add(node)
            visit(file.stem+'.skin',name)
        if file.suffix=='.cgf':
            visit(name[:-4]+'.mtl',name)
        elif file.suffix in ('.cdf','.mtl'):
            try:doc=XML.parse(file)
            except XML.ParseError as error:raise ValueError('损坏的资源  '+name) from error
            if file.suffix=='.mtl':
                for texture in doc.iter('Texture'):visit(texture.get('File',''),name)
            else:
                model = doc.find('Model')
                if model is None:raise ValueError(name+' 缺少骨架')
                visit(model.get('File',''),name)
                visit(model.get('Material','')+'.mtl',name)
                parts={node.get('AName'):node for node in doc.iter('Attachment')}
                required={'top','body','jeans','shoes','hair','base'}
                if re.fullmatch(r'look_(3|14)\d{3}\.cdf',name):required.add('hair2')
                if not required.issubset(parts):
                    raise ValueError(name+' 缺少部件  '+'、'.join(sorted(required-parts.keys())))
                for node in parts.values():
                    mesh=node.get('Binding','')
                    visit(mesh,name)
                    visit(node.get('Material','')+'.mtl',name)
                    # Hot swapping resolves the replacement material by mesh stem.
                    visit(mesh.removesuffix('.skin')+'.mtl',name)
    for name in sorted(set(names)):visit(name,'场景')
    if any(s.endswith('.cdf') for s in checked):visit('channels.json','形态')
    if errors:raise ValueError(f'缺少 {len(errors)} 项本机资源  '+'，'.join(errors[:4]))
    return sorted(checked)


def audit():
    return dict(Counter(Path(f).suffix[1:] for f in verify(catalogue())))


if __name__=='__main__':
    print(audit())
