"""Deterministic retarget layers and normalized cubic Bézier timing."""
from bisect import bisect_right
from world import number,people
from rig import limb,TIP


def easing(points,u):
    if u<=0 or u>=1:return u
    def cubic(a,b,t):return 3*t*(1-t)*((1-t)*a+t*b)+t**3
    x,y,a,b=points
    lo,hi=0.,1.
    for _ in range(22):
        t=(lo+hi)*.5
        if cubic(x,a,t)<u:lo=t
        else:hi=t
    return cubic(y,b,(lo+hi)*.5)


def valid_shape(v):
    return len(v)==4 and all(number(c) and 0<=c<=1 for c in v) and v[0]<=v[2]


def check_layer(layer,s):
    from studio_model import bounded
    from tracks import track_for
    who=layer['target']
    if who not in people(s) or not isinstance(layer['name'],str):raise ValueError('无效动作层')
    start,span,speed,weight,fade=(layer[k] for k in ('start','span','speed','weight','fade'))
    if not all(map(number,(start,span,speed,weight,fade))) or not (0<=start and .001<=span<=600 and
        .05<=speed<=8 and start+span/speed<=600 and 0<=weight<=1 and 0<=fade<=span/speed/2+.00001):
        raise ValueError('动作层参数或入出点无效')
    for k,rows in layer['channels'].items():
        if k not in s[who] or not rows or track_for(who,k).endswith('.physics'):raise ValueError('无效动作通道')
        bounded(k,layer['origin'][k])
        last=-1
        for t,v in rows:
            if not number(t) or not last<t<=span or t<0:raise ValueError('片段时间无效')
            bounded(k,v)
            last=t


def is_locked(w,who,k):
    if who not in w['locks']:return False
    locked=w['locks'][who]
    if k.startswith('fk/'):return k[3:-1] in locked
    if k in ('headYaw','headTilt','lookAt'):return 'head' in locked
    if k in ('turn','lean'):return 'abdomen2' in locked
    if k in ('crouch','balance'):return 'hip' in locked
    from manipulators import LIMBS
    for i,(prefix,flag) in enumerate(LIMBS):
        if k==flag or k.startswith(prefix) or k=='mix/'+TIP[i]:
            return any(limb(b)==i for b in locked)
    return False


class Layers:
    def curve(self,track,points):
        if not valid_shape(points):raise ValueError('曲线控制点超出范围')
        self.checkpoint()
        self.world['curves'][track]=list(points)

    def layer(self,clip,targets,start=0.,weight=1.,speed=1.,fade=0.,mask='all',name='片段',additive=False):
        from tracks import track_for
        rows=sorted((float(t),row) for t,row in clip['keys'].items())
        if len(rows)<2:raise ValueError('动作至少需要两帧')
        additions=[]
        for who in dict.fromkeys(targets):
            self.guard(who)
            data={}
            for t,row in rows:
                for k,v in row.items():
                    if k not in self.state[who]:raise ValueError('不支持的动作通道 '+k)
                    if mask in ('upper','lower'):
                        lower=k in ('step','lift','crouch','balance','x','y','z','angle','fk/hipX','fk/hipY','fk/hipZ') or any(
                            v in k for v in ('Thigh','Shin','Foot','Toe','foot'))
                        if lower!=(mask=='lower'):continue
                    elif mask!='all' and track_for(who,k)!=who+'.'+mask:continue
                    data.setdefault(k,[]).append([t,v])
            if not data:raise ValueError('这条轨道没有可用通道')
            base={k:self.state[who][k] for k in data}
            for other in self.world['layers']:
                if other['target']==who:
                    for k in base.keys() & other['origin'].keys():base[k]=other['origin'][k]
            for k in data.keys() & {'x','y','z','angle'}:
                for pair in data[k]:pair[1]+=base[k]
            l=dict(name=name,target=who,start=start,span=clip['duration'],speed=speed,weight=weight,
                   fade=fade,channels=data,origin=base,enabled=True,additive=additive,mask=mask)
            check_layer(l,self.state)
            additions.append(l)
        if not additions:raise ValueError('请选择至少一个角色')
        self.checkpoint()
        self.world['layers'].extend(additions)
        self.data['duration']=max(self.data['duration'],start+clip['duration']/speed)

    def sample_layers(self,t,muted):
        from tracks import track_for,DISCRETE,ANGLES
        s=self.state
        restored=set()
        for l in self.world['layers']:
            who=l['target']
            seconds=t-l['start']
            length=l['span']/l['speed']
            for k,pairs in l['channels'].items():
                prop=who,k
                if is_locked(self.world,who,k):continue
                if prop not in self._compiled and prop not in restored and k not in self.world['machines'].get(who,{}).get('base',{}):
                    s[who][k]=l['origin'][k]
                    restored.add(prop)
                if not l['enabled'] or seconds<0 or seconds>length or track_for(who,k) in muted:continue
                pos=seconds*l['speed']
                idx=bisect_right(pairs,pos,key=lambda a:a[0])
                v=pairs[max(0,idx-1)][1]
                if 0<idx<len(pairs) and k not in DISCRETE:
                    left,right=pairs[idx-1],pairs[idx]
                    v+=(right[1]-v)*(pos-left[0])/(right[0]-left[0])
                w=l['weight']
                if l['fade']:w*=min(1.,seconds/l['fade'],(length-seconds)/l['fade'])
                initial=s[who][k]
                delta=v-(pairs[0][1] if l.get('additive') else initial)
                if k in ANGLES:delta=(delta+180)%360-180
                if k in DISCRETE:
                    if w>=.5:s[who][k]=v
                else:
                    result=initial+w*delta
                    if l.get('additive'):
                        from character import DEFAULTS,CHANNEL,limit
                        if k in CHANNEL or k in DEFAULTS:
                            lo,hi=limit(k)
                            result=max(lo,min(hi,result))
                        elif k in ('raiseR','raiseL','blink','smile','crouch'):result=max(0,min(1,result))
                        elif k in ('step','lift'):result=max(-1,min(1,result))
                    s[who][k]=result

    def remove_layer(self,index,t):
        self.checkpoint()
        l=self.world['layers'].pop(index)
        self.state[l['target']].update(l['origin'])
        self.evaluate(t)
