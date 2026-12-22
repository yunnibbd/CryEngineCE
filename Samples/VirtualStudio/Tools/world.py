"""Persistent hierarchy and world transforms. Spatial edits use metres and Z-up."""
from copy import deepcopy
import math
import re
import secrets
from rig import BONES,TIP
from manipulators import pin,LIMBS

KINDS=['group','chair','sedan','block','ball','mesh','light','person']
LABELS=['组','椅子','汽车','方块','球体','模型','点光源','人物']
BASE='ABCD'
ANCHORS=TIP+('hip','chest','head')
ENV=dict(grading=0,sunPower=1.,skyPower=1.,fogEnable=0,fogR=.6,fogG=.7,fogB=.8,contrast=1.,
         saturation=1.,brightness=1.,vignette=0.,reflections=1,shadows=1,sunR=1.,sunG=.94,sunB=.83,
         bloom=.1,exposure=0.)
SURFACE=dict(baseR=1.,baseG=1.,baseB=1.,rough=.6,metal=0.,glow=0.)
NATIVE_VIEW=dict(nativePhysics=0,spatialVR=0,traceTextures=128)
OBJECT=dict(phase=0.,x=0.,y=0.,z=0.,angle=0.,pitch=0.,roll=0.,scale=1.,sx=1.,sy=1.,sz=1.,
            visible=1,red=1.,green=.94,blue=.86,level=2.,radius=4.,collision=0,
            dynamic=0,mass=1.,bounce=.26,friction=.4,stiffness=185.,drag=20.,spin=60.,angularDrag=12.)
OBJECT.update(SURFACE,castShadow=0)
OBJ_LIMITS=dict(baseR=(0,1),baseG=(0,1),baseB=(0,1),rough=(0,1),metal=(0,1),glow=(0,50),phase=(0,1),scale=(.01,80),sx=(.01,50),sy=(.01,50),sz=(.01,50),red=(0,1),green=(0,1),blue=(0,1),
                level=(0,80),radius=(.05,150),mass=(.02,1000),bounce=(0,1),friction=(0,1),
                stiffness=(0,2000),drag=(0,120),spin=(0,2000),angularDrag=(0,120))
SPLIT=4*1024*1024


class Scene(dict):
    world=None
    baked=None
    handles=()
    local=False
    runtime_running=False
    runtime_grips=None
    runtime_actor=None


def blank():
    return dict(version=8,duets=[],machines={},bakes={},nodes={i:dict(kind='person',name=i,parent='',locked=False) for i in BASE},
                bindings={},locks={},layers=[],curves={},variables={},rules=[])


def people(s):
    return list(BASE)+[n for n in s if n.startswith('p')]


def remap_ref(value,source,dest,mapping=None):
    if not value or int(value)>len(source):return 0
    ref=source[int(value)-1]
    if mapping:ref=mapping.get(ref,ref)
    return 1+dest.index(ref) if ref in dest else 0


def number(v):
    return type(v) in (int,float) and math.isfinite(v) and abs(v)<=10000


def volume(nodes,handles=0):
    count=sum(n['kind']=='person' for n in nodes.values())
    live=0
    for node in nodes.values():
        if node.get('skeleton'):
            from rig_asset import load_asset
            info=load_asset(node['skeleton'])
            live+=224+128+76*len(info['bones'])+4*len(info['morphs'])+32*len(info['materials'])
    if 452+1868*count+live+128*(len(nodes)-count+handles)>SPLIT:
        raise ValueError('当前场景超出共享内存容量，请分成子场景')


def check_object(k,v):
    lo,hi=OBJ_LIMITS.get(k,(-10000,10000))
    if not number(v) or not lo<=v<=hi or k in ('dynamic','visible','collision','castShadow') and v not in (0,1):
        raise ValueError('无效物体属性 '+k)


def ancestry(nodes,n):
    seen=set()
    while n:
        if n in seen or n not in nodes:raise ValueError('无效父级或层级循环')
        seen.add(n)
        yield n
        n=nodes[n]['parent']


def locked(nodes,n):
    return any(nodes[k]['locked'] for k in ancestry(nodes,n)) if n in nodes else False


def check_world(w,s):
    nodes=w['nodes']
    if w['version']==7:
        w.update(version=8,duets=[],machines={},bakes={})
    if w['version']!=8 or not set(BASE)<=nodes.keys():raise ValueError('未知层级版本')
    for k,n in nodes.items():
        if not k:raise ValueError('无效节点编号')
        if k not in s or n['kind'] not in KINDS or not isinstance(n['name'],str) or type(n['locked'])!=bool:
            raise ValueError('无效场景节点')
        if k not in tuple(BASE) and not re.fullmatch(('p' if n['kind']=='person' else 'o')+'[0-9a-f]{10}',k):
            raise ValueError('无效节点编号')
        if k in BASE and n['kind']!='person':raise ValueError(k)
        if 'skeleton' in n and (n['kind']!='person' or not re.fullmatch('[a-f0-9]{32}',n['skeleton'])):
            raise ValueError('角色 ID 无效')
        if n.get('retargetFrom'):
            source=n['retargetFrom']
            if not n.get('skeleton') or source==k or not nodes.get(source,{}).get('skeleton') or nodes[source].get('retargetFrom'):
                raise ValueError('动作重定向需要独立的导入人物作为来源')
        if 'portrait' in n:
            from portrait import validate
            validate(n)
        if n['kind']=='mesh' and not re.fullmatch('[a-f0-9]{32}',n['asset']):raise ValueError('无效模型编号')
        if 'bounds' in n and (len(n['bounds'])!=3 or not all(number(x) and x>0 for x in n['bounds'])):
            raise ValueError('模型包围盒无效')
        if n.get('animated') and n['kind']!='mesh':raise ValueError('动画模型无效')
        for parent in list(ancestry(nodes,k))[1:]:
            if nodes[parent]['kind']!='group':raise ValueError('父级必须为组')
    volume(nodes)
    for who,pins in w['bindings'].items():
        for tip,link in pins.items():
            if (who not in people(s) or tip not in ANCHORS or link['target'] not in nodes or who==link['target']
                or len(link['offset'])!=3 or not all(map(number,link['offset']))):raise ValueError('无效绑定')
    for who,bones in w['locks'].items():
        if who not in people(s) or not set(bones)<=set(BONES):raise ValueError('无效关节锁')


def xyz(p):
    return (p['x'],p['y'],p['z'])


def rot(p):
    x,y,z=(math.radians(p.get(k,0))*.5 for k in ('pitch','roll','angle'))
    a,b,c=map(math.cos,(x,y,z))
    i,j,k=map(math.sin,(x,y,z))
    return (a*b*c+i*j*k,i*b*c-a*j*k,a*j*c+i*b*k,a*b*k-i*j*c)


def turn(q,v):
    w,x,y,z=q
    a,b,c=v
    h,j,k=2*(y*c-z*b),2*(z*a-x*c),2*(x*b-y*a)
    return a+w*h+y*k-z*j,b+w*j+z*h-x*k,c+w*k+x*j-y*h


def factors(p):
    return tuple(p.get('scale',p.get('size',1))*p.get('s'+k,1) for k in 'xyz')


def position(p,v,inverse=False):
    q=rot(p)
    if inverse:
        r=turn((q[0],-q[1],-q[2],-q[3]),[x-y for x,y in zip(v,xyz(p))])
        return tuple(x/y for x,y in zip(r,factors(p)))
    r=turn(q,[x*y for x,y in zip(v,factors(p))])
    return tuple(x+y for x,y in zip(r,xyz(p)))


def resolve(s):
    w=getattr(s,'world',None)
    if not w:return s
    out={k:v.copy() for k,v in s.items()}
    nodes=w['nodes']
    done=set()
    for name in nodes:
        for n in reversed(list(ancestry(nodes,name))):
            if n in done:continue
            done.add(n)
            p=out[n]
            parent=nodes[n]['parent']
            if not parent:continue
            a=out[parent]
            p.update(zip('xyz',position(a,xyz(p))))
            p['angle']+=a['angle']
            p['visible']*=a['visible']
            p['size' if 'size' in p else 'scale']*=a['scale']
    for who,pins in w['bindings'].items():
        for tip,link in pins.items():
            if tip not in TIP:continue
            dst=out[link['target']]
            if dst['visible']:
                pin(out[who],TIP.index(tip),position(dst,link['offset']),True)
                if link.get('orient'):
                    for k,axis in zip(('pitch','roll','angle'),'XYZ'):
                        from rig import clamp
                        key='fk/'+tip+axis
                        angle=dst.get(k,0)-(out[who]['angle'] if axis=='Z' else 0)
                        out[who][key]=clamp(key,(angle+180)%360-180)
    from director import constrained_order,follow
    for who in constrained_order(w,people(out)):
        baked=getattr(s,'cache_frame',{}).get(who)
        if baked and 'bones' in baked[0]:
            out[who]['_cached']=baked
            continue
        follow(w,who,out)
        for tip,point in (getattr(s,"baked",None) or {}).get(who,{}).items():pin(out[who],TIP.index(tip),point,True)
        if out[who].get('bodyIK'):
            from body_ik import reach
            reach(out[who],w['bindings'].get(who,{}),out,w['locks'].get(who,[]),nodes[who].get('skeleton'))
    return out


def next_id(kind):
    return ('p' if kind=='person' else 'o')+secrets.token_hex(5)


class World:
    @property
    def world(self):
        return self.data['world']

    @property
    def nodes(self):
        return self.world['nodes']

    def guard(self,n):
        if locked(self.nodes,n):raise ValueError('物体或父组已锁定')

    def add(self,kind,name='',parent='',asset=None,record=True,**values):
        if kind not in KINDS:raise ValueError(kind)
        if parent:
            self.guard(parent)
            if self.nodes[parent]['kind']!='group':raise ValueError('父级必须为组')
        n=next_id(kind)
        node=dict(kind=kind,name=name or LABELS[KINDS.index(kind)]+' '+str(len(self.nodes)+1),parent=parent,locked=False)
        if kind=='person':
            from studio_model import scene,bounded
            p=scene()['A']
            for key,v in values.items():bounded(key,v)
        else:
            p=OBJECT.copy()
            if kind=='light':p['z']=1.7
            if kind in ('block','ball'):p.update(scale=.32,z=.6,collision=1)
            if kind=='mesh':
                if not re.fullmatch('[0-9a-f]{32}',asset or ''):raise ValueError('请导入模型')
                node['asset']=asset
            for key,v in values.items():check_object(key,v)
        if not values.keys()<=p.keys():raise ValueError('未知属性')
        p.update(values)
        volume({**self.nodes,n:node})
        if record:self.checkpoint()
        self.nodes[n]=node
        self.state[n]=p
        return n

    def model(self,name,data,start=0.):
        from resources import verify
        from tracks import stamp
        required=['imports/'+data['asset']+'.cgf']
        if data.get('samples'):
            required.append('imports/'+data['asset']+'.vsa')
            end=start+data['frames'][-1]['t']
            if end>600:raise ValueError('片段超出时间轴')
        verify(required)
        n=self.add('mesh',name,asset=data['asset'],z=max(.01,data['size'][2]*.5))
        self.nodes[n]['bounds']=[max(.001,x) for x in data['size']]
        if data.get('samples'):
            self.nodes[n]['animated']=True
            self.data['keys'].setdefault(stamp(start),{})[n]={'phase':0.}
            self.data['keys'].setdefault(stamp(end),{})[n]={'phase':1.}
            self.data['modes'][n+'.object']='linear'
            self.data['duration']=max(self.data['duration'],round(end,3))
        return n

    def subtree(self,ids):
        return [n for n in self.nodes if set(ancestry(self.nodes,n)).intersection(ids)]

    def reparent(self,n,parent,record=True):
        self.guard(n)
        if parent:
            self.guard(parent)
            if n in ancestry(self.nodes,parent) or self.nodes[parent]['kind']!='group':raise ValueError('禁止循环或非组父级')
        scene=resolve(self.state)
        p=scene[n]
        key='size' if 'size' in p else 'scale'
        scale=p[key]/(scene[parent]['scale'] if parent else 1)
        lo,hi=(.5,1.6) if key=='size' else OBJ_LIMITS['scale']
        if not lo<=scale<=hi:raise ValueError('父级缩放超出可编辑范围')
        if record:self.checkpoint()
        self.nodes[n]['parent']=parent
        local=self.state[n]
        local.update(zip('xyz',position(scene[parent],xyz(p),True) if parent else xyz(p)))
        local['angle']=p['angle']-(scene[parent]['angle'] if parent else 0)
        local[key]=scale

    def assemble(self,ids,name='新组'):
        roots=[k for k in ids if not set(list(ancestry(self.nodes,k))[1:]).intersection(ids)]
        for k in roots:self.guard(k)
        resolved=resolve(self.state)
        center={a:sum(resolved[k][a] for k in roots)/max(1,len(roots)) for a in 'xyz'}
        group=self.add('group',name,**center)
        try:
            for k in roots:self.reparent(k,group,False)
        except Exception:
            self.undo()
            raise
        return group

    def clone(self,ids,other=None,dx=.45):
        src=other or self
        names=src.subtree(ids)
        remap={k:next_id(src.nodes[k]['kind']) for k in names}
        original=people(src.state)
        final=people(self.state)+[n for n in remap.values() if n.startswith('p')]
        copies={remap[k]:deepcopy(src.nodes[k]) for k in names}
        volume({**self.nodes,**copies})
        poses=resolve(src.state)
        self.checkpoint()
        for old,n in remap.items():
            node=copies[n]
            p=src.state[old].copy()
            if node['parent'] in remap:node['parent']=remap[node['parent']]
            else:
                if other:
                    p=poses[old].copy()
                    node['parent']=''
                p['x']+=dx
                node['name']+=' · 副本'
            if 'lookAt' in p:p['lookAt']=remap_ref(p['lookAt'],original,final,remap)
            source=node.get('retargetFrom')
            if source in remap:node['retargetFrom']=remap[source]
            elif source and other:node.pop('retargetFrom',None)
            self.nodes[n]=node
            self.state[n]=p
            for tip,link in src.world['bindings'].get(old,{}).items():
                if link['target'] in remap or not other:
                    self.world['bindings'].setdefault(n,{})[tip]=dict(deepcopy(link),target=remap.get(link['target'],link['target']))
            if old in src.world['locks']:self.world['locks'][n]=list(src.world['locks'][old])
        for t,row in list(src.data['keys'].items()):
            for old in names:
                if old not in row:continue
                values=row[old].copy()
                if 'lookAt' in values:values['lookAt']=remap_ref(values['lookAt'],original,final,remap)
                if src.nodes[old]['parent'] not in remap and 'x' in values:values['x']+=dx
                self.data['keys'].setdefault(t,{})[remap[old]]=values
        for t,k,field,value in list(src.data['events']):
            if field=='lookAt':value=remap_ref(value,original,final,remap)
            if k in remap:self.data['events'].append([t,remap[k],field,value])
        for layer in list(src.world['layers']):
            if layer['target'] in remap:
                self.world['layers'].append(dict(deepcopy(layer),target=remap[layer['target']]))
                if src.nodes[layer['target']]['parent'] not in remap and 'x' in layer['channels']:
                    copied=self.world['layers'][-1]
                    copied['origin']['x']+=dx
                    for pair in copied['channels']['x']:pair[1]+=dx
        for line in list(src.data.get('lines',[])):
            if line['who'] in remap:
                self.data.setdefault('lines',[]).append(dict(line,who=remap[line['who']]))
        for track,mode in list(src.data['modes'].items()):
            old,sep,suffix=track.partition('.')
            if old in remap:self.data['modes'][remap[old]+sep+suffix]=mode
        for track in list(src.data['muted']):
            old,sep,suffix=track.partition('.')
            if old in remap:self.data['muted'].append(remap[old]+sep+suffix)
        # Namespace copied rule graphs, including delayed signal edges. External
        # references may remain in the same document but never cross documents.
        prefix=next(iter(remap.values()),'')[-6:]+' · '
        rules=[]
        for rule in src.world['rules']:
            refs={obj['target'] for obj in (rule,*rule['actions']) if 'target' in obj}
            if 'source' in rule:refs.add(rule['source'])
            if other:
                if not refs<=remap.keys():continue
            elif not refs.intersection(remap):continue
            rules.append(rule)
        variable_map={k:prefix+k for k in src.world['variables']} if other else {}
        from director import duplicate
        duplicate(self,src,remap,variable_map,dx)
        for k,key in variable_map.items():self.world['variables'][key]=src.world['variables'][k]
        names={r['name']:prefix+r['name'] for r in rules}
        for original in rules:
            r=deepcopy(original)
            r['name']=names[r['name']]
            for field in ('source','target'):
                if r.get(field) in remap:r[field]=remap[r[field]]
            if r.get('when'):
                v,op,t=r['when']
                r['when']=[variable_map.get(v,v),op,t]
            for action in r['actions']:
                if action.get('target') in remap:action['target']=remap[action['target']]
                if action['op']=='emit':
                    key=action['field']
                    action['field']=names.get(key,prefix+key if other else key)
                elif action['op'] in ('variable','increase'):
                    key=action['field']
                    action['field']=variable_map.get(key,key)
            self.world['rules'].append(r)
        for key,v in list(src.world['curves'].items()):
            group,sep,track=key.partition('.')
            if group in remap:self.world['curves'][remap[group]+sep+track]=v[:]
        self.data['duration']=max(self.data['duration'],src.data['duration'])
        return remap

    def remove(self,ids):
        gone=set(self.subtree(ids))
        old=people(self.state)
        for k in gone:self.guard(k)
        self.checkpoint()
        for k in gone:
            self.nodes.pop(k)
            del self.state[k]
            if k in BASE:
                from studio_model import scene
                self.nodes[k]=blank()['nodes'][k]
                self.state[k]=dict(scene()[k],visible=0)
            self.world['locks'].pop(k,None)
        for node in self.nodes.values():
            if node.get('retargetFrom') in gone:node.pop('retargetFrom',None)
        for t,row in list(self.data['keys'].items()):
            for n in gone:row.pop(n,None)
            if not row:del self.data['keys'][t]
        live=people(self.state)
        def adjust(i):
            if i and int(i)<=len(old) and old[int(i)-1] in gone:return 0
            return remap_ref(i,old,live)
        for sample in [self.state,*self.data['keys'].values()]:
            for p in sample.values():
                for k in ('focus','lookAt'):
                    if k in p:p[k]=adjust(p[k])
        for item in self.data['events']:
            if item[2] in ('focus','lookAt'):item[3]=adjust(item[3])
        for key in ('modes','muted','curves'):
            group=self.world if key=='curves' else self.data
            for track in list(group[key]):
                if track.partition('.')[0] in gone:
                    if key=='muted':group[key].remove(track)
                    else:del group[key][track]
        self.data['events']=[e for e in self.data['events'] if e[1] not in gone]
        if 'lines' in self.data:self.data['lines']=[line for line in self.data['lines'] if line['who'] not in gone]
        self.world['bindings']={a:{t:v for t,v in pins.items() if v['target'] not in gone}
                                for a,pins in self.world['bindings'].items() if a not in gone}
        self.world['duets']=[link for link in self.world['duets'] if {link['who'],link['target']}.isdisjoint(gone)]
        for n in gone:
            self.world['machines'].pop(n,None)
            self.world['bakes'].pop(n,None)
        self.world['layers']=[l for l in self.world['layers'] if l['target'] not in gone]
        self.world['rules']=[r for r in self.world['rules'] if not gone.intersection(
            [r.get('source'),r.get('target')]+[a.get('target') for a in r['actions']])]

    def set_retarget(self,who,source=''):
        self.guard(who)
        if not self.nodes[who].get('skeleton') or (source and (source==who or not self.nodes.get(source,{}).get('skeleton') or self.nodes[source].get('retargetFrom'))):
            raise ValueError('请选择独立的导入人物作为动作来源')
        if source and any(n.get('retargetFrom')==who for n in self.nodes.values()):
            raise ValueError('动作来源当前被其他人物使用')
        self.checkpoint()
        if source:self.nodes[who]['retargetFrom']=source
        else:self.nodes[who].pop('retargetFrom',None)

    def bind(self,who,index,target='',offset=(0,0,0),orient=False):
        self.guard(who)
        if target==who or target and target not in self.nodes:raise ValueError('请选择其他物体')
        if len(offset)!=3 or not all(map(number,offset)):raise ValueError('绑定偏移无效')
        self.checkpoint()
        links=self.world['bindings'].setdefault(who,{})
        if target:
            links[ANCHORS[index]]=dict(target=target,offset=list(offset),orient=orient)
            if index<4:self.state[who]['mix/'+TIP[index]]=1.
            else:self.state[who]['bodyIK']=1
        else:
            links.pop(ANCHORS[index],None)
            if index<4:self.state[who][LIMBS[index][1]]=0

    def lock_bone(self,who,bone):
        self.guard(who)
        self.checkpoint()
        bones=self.world['locks'].setdefault(who,[])
        if bone in bones:bones.remove(bone)
        else:bones.append(bone)
