"""Import data from local native scenes without loading code or extracting packages."""
from pathlib import Path
import json
import zipfile
from character import match_preset
from native_presets import LIMIT,parse,rgb
from studio_model import Document
from scene_packs import preflight
from world import BASE

KINDS={'Person':'person','Empty':'group','SubScene':'group','InvisibleLight':'light','Light':'light',
       'Cube':'block','Box':'block','Sphere':'ball','Chair':'chair','Car':'sedan'}
INPUT={'UISlider':'slider','UIToggle':'switch','UIButton':'button'}


def package_versions(source):
    source=Path(source)
    available={p.stem:p for p in source.parent.glob('*.var')}
    seen={}
    missing=[]
    def choose(dep):
        if dep in available:return dep
        family,_,v=dep.rpartition('.')
        if v not in ('latest','min') and not v.startswith('min'):return None
        lower=int(v[3:]) if v.startswith('min') and v[3:].isdigit() else 0
        options=[(int(n),key) for key in available for name,_,n in [key.rpartition('.')]
                 if name==family and n.isdigit() and int(n)>=lower]
        return max(options,default=(0,None))[1]
    def visit(file):
        if file.stem in seen:return
        if len(seen)>=256:raise ValueError('包依赖过深')
        with zipfile.ZipFile(file) as z:
            if len(z.infolist())>25000 or z.getinfo('meta.json').file_size>LIMIT:raise ValueError('包清单过大')
            meta=json.loads(z.read('meta.json').decode('utf-8-sig'))
        seen[file.stem]={}
        for dep in meta.get('dependencies',{}):
            ref=choose(dep)
            if not ref:
                missing.append(dep)
                continue
            seen[file.stem][dep]=ref
            visit(available[ref])
    visit(source)
    return seen,sorted(set(missing))


def documents(source):
    source=Path(source)
    if source.suffix.lower()!='.var':
        if source.stat().st_size>LIMIT:raise ValueError('场景文件过大')
        raw=json.loads(source.read_text(encoding='utf-8-sig'))
        return [(source.name,raw)] if 'atoms' in raw else []
    with zipfile.ZipFile(source) as z:
        files=[m for m in z.infolist() if m.filename.lower().replace('\\','/').startswith(('custom/subscene/','saves/scene/'))
               and m.filename.lower().endswith('.json')]
        if sum(f.file_size for f in files)>64*1024*1024 or any(f.file_size>LIMIT for f in files):raise ValueError('场景描述过大')
        return [(f.filename,json.loads(z.read(f).decode('utf-8-sig'))) for f in files]


def translate(doc,name,scene,origin,bindings=None):
    nodes={}
    controls=[]
    dropped=[]
    truth=lambda v:str(v).casefold() in ('1','true','on')
    root=doc.add('group',Path(name).stem,record=False)
    for atom in scene['atoms']:
        t=atom['type']
        label=str(atom['id'])
        rows={x['id']:x for x in atom.get('storables',[])}
        if t in INPUT:
            controls.append((atom,rows.get('Trigger',{})))
            continue
        if t not in KINDS:
            dropped.append(label+' · '+t)
            continue
        kind=KINDS[t]
        tr=atom.get('position',atom.get('localPosition',{}))
        r=atom.get('rotation',atom.get('localRotation',{}))
        x,y,z=(float(tr.get(k,0)) for k in 'xyz')
        args=dict(x=x,y=-z,z=y,angle=-float(r.get('y',0)),visible=int(truth(atom.get('on',True))))
        if kind=='person':
            for item in parse(name,atom,origin,bindings):
                fields,skipped,clipped=match_preset(item)
                args.update(fields)
                dropped.extend(skipped+clipped)
        else:
            if kind!='group':args.update(pitch=-float(r.get('x',0)),roll=float(r.get('z',0)))
            args['scale']=float(rows.get('scale',{}).get('scale',1))
            if kind=='light':
                l=rows.get('Light',{})
                args.update(level=float(l.get('intensity',1)),radius=float(l.get('range',5)))
                if not truth(l.get('on',True)):args['visible']=0
                if l.get('type','Point')!='Point':dropped.append(label+' → 点光源')
                args.update(zip(('red','green','blue'),rgb(l.get('color')) or (1.,1.,1.)))
        nodes[label]=doc.add(kind,label,root,record=False,**args)
    for atom in scene['atoms']:
        parent=nodes.get(atom.get('parentAtom'))
        node=nodes.get(atom['id'])
        if node and parent and doc.nodes[parent]['kind']=='group':doc.nodes[node]['parent']=parent
    for atom,st in controls:
        event=INPUT[atom['type']]
        actions=[]
        trigger=st.get('trigger',{})
        for action in trigger.get('startActions',[])+trigger.get('transitionActions',[]):
            n=nodes.get(action.get('receiverAtom'))
            k=action.get('receiverTargetName')
            if not n:
                dropped.append(atom['id'])
                continue
            if k in ('intensity','range') and doc.nodes[n]['kind']=='light':
                actions.append(dict(op='map',target=n,field='level' if k=='intensity' else 'radius',
                                    value=float(action['startValue']),end=float(action['endValue'])))
            elif k=='on':
                actions.append(dict(op='map',target=n,field='visible',value=0,end=1))
            elif k=='ToggleOn':
                actions.append(dict(op='toggle',target=n,field='visible'))
            else:dropped.append(atom['id']+' · '+str(k))
        if actions:
            value=st.get('value',0)
            doc.world['rules'].append(dict(name=root[-4:]+' · '+atom['id'],event=event,actions=actions,
                initial=float(value) if event=='slider' else int(truth(value))))
    return dict(root=root,nodes=nodes,omitted=dropped)


def import_scene(doc,path,part=0):
    source=Path(path)
    other=Document()
    # Build and preflight an isolated candidate. Failure never edits the open document.
    import copy
    candidate=Document()
    candidate.data=copy.deepcopy(doc.data)
    bindings={}
    if source.suffix.lower()=='.vstudio':
        other.load(source,check=preflight)
        ids=[n for n,v in other.nodes.items() if not v['parent'] and (n not in BASE or other.state[n]['visible'])]
        remap=candidate.clone(ids,other,0.)
        group=candidate.add('group',source.stem,record=False)
        for key in ids:candidate.nodes[remap[key]]['parent']=group
        report=dict(root=group,nodes=remap,omitted=[])
    else:
        if source.suffix.lower()=='.var':
            versions,missing=package_versions(source)
            if missing:raise ValueError('缺少依赖包  '+', '.join(missing))
            with zipfile.ZipFile(source) as z:
                total=0
                for info in z.infolist():
                    if not info.filename.lower().endswith('.vam'):continue
                    total+=info.file_size
                    if info.file_size>LIMIT or total>64*1024*1024:raise ValueError('过多组件')
                    desc=json.loads(z.read(info).decode('utf-8-sig'))
                    if isinstance(desc,dict) and desc.get('uid'):
                        slot='hair' if desc.get('itemType','').startswith('Hair') else 'clothing'
                        bindings[slot,info.filename.lower().replace('\\','/')]=desc['uid']
        scenes=documents(source)
        if not scenes:raise ValueError('未找到场景，单件预设请从资源页导入')
        name,data=scenes[part]
        report=translate(candidate,name,data,source.stem,bindings)
    candidate.validate_data(candidate.data)
    preflight(candidate.data)
    doc.checkpoint()
    doc.data=candidate.data
    return report
