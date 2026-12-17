"""Clip graphs, cross-actor IK, and replayable studio physics tracks."""
from bisect import bisect_right
from copy import deepcopy
import math
from blend import is_locked,check_layer
from manipulators import pin,transform
from rig import TIP
from world import people,number,locked,resolve

MOVES=dict(walk='行走',wave='举手',squat='下蹲',turn='转身',nod='点头',shake='摇头',blink='眨眼',breath='呼吸')
TRANSLATION=('x','y','z','angle')


def constrained_order(w,names):
    order=[]
    pending={n:set() for n in names}
    for link in w['duets']:
        pending[link['who']].add(link['target'])
    while pending:
        ready=[n for n,v in pending.items() if not v]
        if not ready:raise ValueError('多人约束存在循环')
        order.extend(ready)
        for n in ready:del pending[n]
        for v in pending.values():v.difference_update(ready)
    return order


def pose(w,n,s):
    key=w['nodes'][n].get('skeleton')
    if key:
        from live_pose import skeleton_points
        return skeleton_points(key,s[n],s['view'])
    # Offline targets for the stock character use its neutral pivots. The
    # interactive collision pass instead receives the actual Win64 joint stream.
    from manipulators import LIMBS,target
    from live_pose import reach,rotate
    import numpy as np
    p=s[n]
    shift=np.array([0,p['balance']+.11*p['crouch'],-.31*p['crouch']])
    hip=np.array([0.,0.,1.056])+shift
    torso=rotate(p['lean'],0,p['turn'])
    points=[hip,hip+torso@[0,0,.224],hip+torso@[0,0,.566]]
    for i,(_,flag) in enumerate(LIMBS):
        sign=1 if i%2 else -1
        if i<2:
            a=hip+torso@[sign*.14,.05,.413]
            b=a+[sign*.298,0,0]
            c=b+[sign*.272,0,0]
            angle=math.radians(71-137*p['raiseR' if not i else 'raiseL'])
            end=a+[sign*math.cos(angle)*.51,-.12+sign*.18*p['step'],-math.sin(angle)*.51]
        else:
            a=np.array([sign*.085,0,.98])+shift
            b=a+[0,0,-.46]
            c=b+[0,0,-.463]
            end=c-shift+[0,sign*.225*p['step'],max(0.,sign*p['lift'])*.135]
        if p[flag]:end=np.array(transform(p,target(p,i),False))
        r,u=reach(a,b,c,end,np.array([p['pole/'+TIP[i]+k] for k in 'XYZ']))
        mid=a+r@(b-a)
        points.extend([a,mid,mid+u@(c-b)])
    return [transform(p,xyz,True) for xyz in points]


def follow(w,who,s):
    for link in w['duets']:
        other=link['target']
        limb=link['limb']
        if who!=link['who'] or not s[other]['visible'] or TIP[limb] in w['locks'].get(who,[]):continue
        pt=pose(w,other,s)[link['joint']]
        pin(s[who],limb,[float(x)+d for x,d in zip(pt,link['offset'])],True)


def duplicate(doc,src,remap,variables,dx):
    for link in list(src.world['duets']):
        if link['who'] in remap and (link['target'] in remap or doc is src):
            doc.world['duets'].append(dict(deepcopy(link),who=remap[link['who']],target=remap.get(link['target'],link['target'])))
    for old,n in remap.items():
        offset=0 if src.nodes[old]['parent'] in remap else dx
        if old in src.world['machines']:
            m=deepcopy(src.world['machines'][old])
            for edge in m['edges']:
                if edge.get('when'):edge['when'][0]=variables.get(edge['when'][0],edge['when'][0])
            for layer in m['states'].values():layer['target']=n
            if 'x' in m['base']:m['base']['x']+=offset
            doc.world['machines'][n]=m
        if old in src.world['bakes']:
            b=deepcopy(src.world['bakes'][old])
            for row in b['samples']:row[0]+=offset
            if 'origin' in b:b['origin'][0]+=offset
            for track in b.get('targets',{}).values():
                for point in track:point[0]+=offset
            doc.world['bakes'][n]=b


def check_machine(m,who,w,s):
    from logic import COMPARE
    from studio_model import bounded
    names=m['states']
    if who not in people(s) or m['first'] not in names or not .0<=m['start']<=600:raise ValueError('无效初始状态')
    fields=set()
    for name,l in names.items():
        if not isinstance(name,str) or not name or who!=l['target']:raise ValueError('无效状态名或角色')
        check_layer(l,s)
        fields.update(l['channels'])
    if fields!=m['base'].keys():raise ValueError('动画基准不完整')
    for k,v in m['base'].items():bounded(k,v)
    for e in m['edges']:
        if e['source'] not in names or e['dest'] not in names or not .05<=e['after']<=600 or not 0<=e['fade']<=e['after']:
            raise ValueError('转换的起点、终点、等待或混合时间无效')
        if e.get('when'):
            k,op,v=e['when']
            if k not in w['variables'] or op not in COMPARE or not number(v):raise ValueError('转换条件无效')


def check_director(w,s):
    names=people(s)
    seen=set()
    for l in w['duets']:
        index=(l['who'],l['limb'])
        if (l['who'] not in names or l['target'] not in names or type(l['limb'])!=int or type(l['joint'])!=int
            or l['limb'] not in range(4) or l['joint'] not in range(15) or len(l['offset'])!=3
            or not all(map(number,l['offset'])) or index in seen):raise ValueError('无效的多人约束')
        seen.add(index)
    constrained_order(w,names)
    for who,m in w['machines'].items():check_machine(m,who,w,s)
    for n,b in w['bakes'].items():
        if (n not in w['nodes'] or not 0<=b['start']<b['stop']<=600 or not 1<=b['rate']<=120
            or len(b['samples'])!=math.ceil((b['stop']-b['start'])*b['rate']-1e-8)+1
            or any(len(xs)!=4 or not all(map(number,xs)) for xs in b['samples'])):raise ValueError('物理烘焙数据损坏')
        if 'origin' in b and (len(b['origin'])!=4 or not all(map(number,b['origin']))):raise ValueError('烘焙原点无效')
        for name,track in b.get('targets',{}).items():
            if (n not in names or name not in TIP or len(track)!=len(b['samples']) or
                any(len(pt)!=3 or not all(map(number,pt)) for pt in track)):raise ValueError('烘焙关节数据损坏')


def preset(move):
    from studio_model import Document
    from clips import extract
    d=Document()
    d.movement(move,'A')
    return extract(d,'A')


def sample(m,seconds,variables):
    # Rebuild the currently traversed path from absolute time. Seeking, looping,
    # saving during a blend and resampling an identical time cannot accumulate drift.
    from logic import COMPARE
    from tracks import DISCRETE
    base=m['base']
    name=m['first']
    if seconds<0:return '',base
    prev=None
    blend=0
    root={k:0. for k in TRANSLATION}
    def at(layer,t):
        result=base.copy()
        for k,pairs in layer['channels'].items():
            j=bisect_right(pairs,t,key=lambda p:p[0])
            value=pairs[max(j-1,0)][1]
            if j and j<len(pairs) and k not in DISCRETE:
                a,b=pairs[j-1],pairs[j]
                value+=(b[1]-value)*(t-a[0])/(b[0]-a[0])
            result[k]=value if k not in root else value+base[k]
        for k in base.keys() & root.keys():result[k]+=root[k]
        return result
    while True:
        layer=m['states'][name]
        edge=None
        for e in m['edges']:
            if e['source']!=name or seconds+1.e-9<e['after']:continue
            if e.get('when'):
                k,op,v=e['when']
                if not COMPARE[op](variables[k],v):continue
            if not edge or e['after']<edge['after']:edge=e
        if not edge:break
        prev=at(layer,e['after'])
        for k in base.keys() & root.keys():root[k]=prev[k]-base[k]
        seconds=max(0,seconds-edge['after'])
        name=edge['dest']
        blend=edge['fade']
    values=at(layer,seconds)
    if blend and seconds<blend:
        u=seconds/blend
        w=u*u*(3.-2*u)
        for k,v in prev.items():
            if k in DISCRETE:
                if w<.5:values[k]=v
            elif k not in root:values[k]=v+(values[k]-v)*w
    return name,values


class Director:
    def link_pose(self,who,limb,other='',joint=5,offset=(0.,0.,0.)):
        self.guard(who)
        new=[l for l in self.world['duets'] if (l['who'],l['limb'])!=(who,limb)]
        if other:new.append(dict(who=who,limb=limb,target=other,joint=joint,offset=list(offset)))
        check_director(dict(self.world,duets=new),self.state)
        self.checkpoint()
        self.world['duets']=new

    def machine(self,who,states,edges,first=None,start=0.):
        self.guard(who)
        if not states:
            self.checkpoint()
            old=self.world['machines'].pop(who,None)
            if old:self.state[who].update(old['base'])
            return
        layers={}
        base={}
        old=self.world['machines'].get(who,{}).get('base',{})
        for name,clip in states.items():
            if isinstance(clip,str):clip=preset(clip)
            channels={}
            for at,row in sorted(clip['keys'].items(),key=lambda p:float(p[0])):
                for k,v in row.items():
                    if k not in self.state[who]:raise ValueError('源动作与人物不匹配')
                    channels.setdefault(k,[]).append([float(at),v])
                    base[k]=old.get(k,self.state[who][k])
            layers[name]=dict(name=name,target=who,channels=channels,start=0.,span=clip['duration'],speed=1.,
                              weight=1.,fade=0.,origin={k:base[k] for k in channels})
        m=dict(start=start,first=first or next(iter(states)),states=layers,edges=deepcopy(edges),base=base)
        check_machine(m,who,self.world,self.state)
        self.checkpoint()
        self.state[who].update(old)
        self.world['machines'][who]=m
        self.data['duration']=max(self.data['duration'],min(600,start+sum(l['span'] for l in layers.values())))

    def sample_machines(self,t,muted):
        from tracks import track_for
        for n,m in self.world['machines'].items():
            name,values=sample(m,t-m['start'],self.world['variables'])
            for k,v in values.items():
                if (n,k) in self._compiled or track_for(n,k) in muted or is_locked(self.world,n,k):continue
                self.state[n][k]=v

    def bake(self,rate=30,start=None,stop=None,progress=None):
        from interaction import Interaction
        start=self.interval()[0] if start is None else start
        stop=self.interval()[1] if stop is None else stop
        if not 0<=start<stop<=self.data['duration'] or rate not in (12,15,24,30,48,60,120):raise ValueError('烘焙区间或采样率无效')
        d=type(self)()
        d.data=deepcopy(self.data)
        d.clear_bakes(False)
        d.evaluate(start)
        sim=Interaction()
        sim.play=True
        visible=resolve(d.state)
        actors=[n for n in people(visible) if visible[n]['visible'] and visible[n]['interaction']]
        ids=[n for n in d.nodes if not locked(d.nodes,n) and (n in actors or visible[n].get('dynamic'))]
        if not ids:raise ValueError('请选择可交互人物或动态物体')
        out={}
        offsets={}
        for n in ids:
            goals=set(d.world['bindings'].get(n,{})).intersection(TIP)
            goals.update(TIP[l['limb']] for l in d.world['duets'] if l['who']==n)
            out[n]=dict(rate=rate,start=start,stop=stop,samples=[],targets={k:[] for k in sorted(goals)},
                        origin=[float(d.state[n][k]) for k in TRANSLATION])
            offsets[n]=dict.fromkeys(TRANSLATION,0.)
        # Physics advances at 120 Hz regardless of export cadence. Preserve the
        # animation's absolute displacement plus accumulated contact correction.
        duration=stop-start
        total=math.ceil(duration*rate-1.e-8)
        previous=start
        for i in range(total+1):
            if progress:progress(i,total)
            t=min(stop,start+i/rate)
            if i:
                while previous<t-1.e-9:
                    at=min(previous+1./120,t)
                    for n in ids:
                        for k,v in offsets[n].items():d.state[n][k]-=v
                    d.evaluate(at)
                    authored={n:{k:d.state[n][k] for k in TRANSLATION} for n in ids}
                    for n in ids:
                        for k,v in offsets[n].items():d.state[n][k]+=v
                    s=resolve(d.state)
                    sim.advance(d,at-previous,{n:pose(d.world,n,s) for n in actors})
                    for n in ids:
                        for k in TRANSLATION:offsets[n][k]=d.state[n][k]-authored[n][k]
                    previous=at
            from manipulators import target
            resolved=resolve(d.state)
            for n in ids:
                out[n]['samples'].append([float(d.state[n][k]) for k in TRANSLATION])
                for name,rows in out[n]['targets'].items():rows.append(list(map(float,target(resolved[n],TIP.index(name)))))
        check_director(dict(self.world,bakes=out),self.state)
        self.checkpoint()
        self.world['bakes']=out
        return sim.steps

    def clear_bakes(self,record=True):
        if record:self.checkpoint()
        for n,b in self.world['bakes'].items():
            if 'origin' in b:self.state[n].update(zip(TRANSLATION,b['origin']))
        self.world['bakes']={}
        self.world.pop('pose_cache',None)
        self.state.cache_frame={}
        self.state.baked={}

    def sample_bakes(self,t,muted):
        self.state.cursor=t
        if 'pose_cache' in self.world:
            from pose_cache import evaluate
            evaluate(self,t)
        else:self.state.cache_frame={}
        from tracks import track_for
        self.state.baked={}
        for n,b in self.world['bakes'].items():
            if t<b['start'] or t>b['stop']:
                for k,val in zip(TRANSLATION,b.get('origin',())):
                    if (n,k) not in self._compiled and k not in self.world['machines'].get(n,{}).get('base',{}):
                        self.state[n][k]=val
                continue
            rows=b['samples']
            x=(t-b['start'])*b['rate']
            j=min(len(rows)-2,int(x))
            u=min(1.,(x-j)/min(1.,(b['stop']-b['start'])*b['rate']-j))
            self.state.baked[n]={}
            if n+'.body' not in muted:
                for name,track in b.get('targets',{}).items():
                    self.state.baked[n][name]=[a+(z-a)*u for a,z in zip(track[j],track[j+1])]
            for k,a,z in zip(TRANSLATION,rows[j],rows[j+1]):
                if track_for(n,k) not in muted:self.state[n][k]=a+(z-a)*u
