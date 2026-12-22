"""Sparse channel timeline. Editing one track never snapshots another track."""
import bisect
from blend import Layers,easing,is_locked
from world import people,remap_ref
import math
from character import EXPRESSION, SHAPES, STYLE, CHOICES, PHYSICS, VISEMES, FACE_ACTIONS

DISCRETE = set('castShadow vignette grading reflections shadows fogEnable bodyIK dynamic collision compute layered hairLod interaction solid triangles strands adaptive collisions separation visible leftPin footPin leftFootPin enabled chairVisible carVisible cove nativePhysics spatialVR traceTextures'.split()) | set(CHOICES)
ANGLES = {'yaw','angle','chairYaw','carYaw'}
EASING = {'smooth':'缓入缓出','linear':'线性','hold':'保持','in':'加速','out':'减速'}
TRACKS = {'all':'整场','body':'姿态','face':'表情','look':'外观','placement':'位置',
          'camera':'镜头','chair':'椅子','car':'车辆','object':'物体','lights':'灯光','speech':'口型','physics':'物理'}


def track_for(group, field):
    if group=='view':
        if field.startswith('chair'):return 'chair'
        if field.startswith('car'):return 'car'
        return 'camera'
    if group in ('0','1','2','3'):return 'lights'
    if group.startswith('o'):return group+'.object'
    if field in ('x','y','z','angle','visible','size'):return group+'.placement'
    if field.startswith(('mat/','morph/')):return group+'.look'
    if field in PHYSICS:return group+'.physics'
    if field in VISEMES.values():return group+'.speech'
    if field in ('smile','blink','lookAt','eyeYaw','eyePitch') or field in EXPRESSION or field in FACE_ACTIONS:return group+'.face'
    if field in SHAPES or field in STYLE or field in ('jumper','width','face','build','hair','skin','tintR','tintG','tintB'):
        return group+'.look'
    return group+'.body'


def track_id(key, actor):
    return actor+'.'+key if key in ('placement','face','look','body','speech','physics') else key


def amount(mode, u):
    if mode=='hold':return 0
    if mode=='linear':return u
    if mode=='in':return u*u
    if mode=='out':return 1-(1-u)**2
    return u*u*(3-2*u)


def stamp(t):
    return f'{max(0.,t):.3f}'


def paths(payload):
    for obj,fields in payload.items():
        for k,v in fields.items():
            yield obj,k,v


def subset(payload, selection, excluded=()):
    result={}
    for obj,k,v in paths(payload):
        if obj in excluded:continue
        if selection=='all' or track_for(obj,k)==selection:
            result.setdefault(obj,{})[k]=v
    return result


def combine(dest, values):
    for obj,fields in values.items():
        dest.setdefault(obj,{}).update(fields)


class Timeline(Layers):
    _compiled=None

    _by_track=None

    def invalidate(self):
        self._compiled=None
        self._by_track=None

    def interval(self):
        return tuple(self.data.get('range',(0.,self.data['duration'])))

    def set_interval(self,start=None,stop=None):
        if start is None and stop is None:
            if 'range' in self.data:
                self.checkpoint()
                del self.data['range']
            return
        a,b=self.interval()
        if start is not None:a=round(start,3)
        if stop is not None:b=round(stop,3)
        if not 0<=a<b<=self.data['duration']:raise ValueError('入点应在出点之前')
        self.checkpoint()
        self.data['range']=[a,b]

    def key(self,t,track='all',exclude=()):
        if not 0<=t<=self.data['duration']:raise ValueError('超出时间范围')
        fields=subset(self.state,track,exclude)
        if not fields:return
        combine(self.data['keys'].setdefault(stamp(t),{}),fields)
        self.invalidate()

    def selected_keys(self, track='all'):
        if self._by_track is None:
            self._by_track={'all':sorted(self.data['keys'],key=float)}
        if track not in self._by_track:
            self._by_track[track]=[t for t in self._by_track['all']
                                  if any(track_for(g,k)==track for g,k,_ in paths(self.data['keys'][t]))]
        return self._by_track[track]

    def _erase(self,when,track):
        keys=self.data['keys']
        if when not in keys:return
        fields=keys[when]
        if track=='all':del keys[when]
        else:
            keys[when]={}
            for obj,k,v in paths(fields):
                if track_for(obj,k)!=track:
                    keys[when].setdefault(obj,{})[k]=v
            if not keys[when]:del keys[when]
        self.invalidate()

    def clear(self, track='all'):
        self.checkpoint()
        for time in self.selected_keys(track):self._erase(time,track)
        if track=='all' or track.endswith('.speech'):
            if 'lines' in self.data:
                self.data['lines']=[row for row in self.data['lines'] if track!='all' and row['who']!=track.partition('.')[0]]
            for who in (people(self.state) if track=='all' else [track.partition('.')[0]]):
                for k in VISEMES.values():self.state[who][k]=0.
        self.data['events']=[e for e in self.data['events'] if track!='all' and track_for(e[1],e[2])!=track]
        self.invalidate()

    def nearest(self,t,track='all',tolerance=.055):
        keys=self.selected_keys(track)
        if not keys:return None
        i=min(keys,key=lambda k:abs(float(k)-t))
        return i if abs(float(i)-t)<=tolerance else None

    def copy_frame(self,t,track):
        when=self.nearest(t,track)
        if not when:raise ValueError('请先选中轨道上的关键帧')
        return subset(self.data['keys'][when],track)

    def paste(self,t,payload,src=None,dst=None,remove=None,track='all'):
        if not payload:raise ValueError('请先复制关键帧')
        if not 0<=t<=self.data['duration']:raise ValueError('超出时间范围')
        if src and dst and src!=dst:
            payload={dst if who==src else who:fields for who,fields in payload.items()}
        self.checkpoint()
        if remove is not None:self._erase(remove,track)
        combine(self.data['keys'].setdefault(stamp(t),{}),payload)
        self.invalidate()

    def compile(self):
        curves={}
        for t,values in sorted(self.data['keys'].items(),key=lambda item:float(item[0])):
            for obj,k,v in paths(values):
                times,values_at,track=curves.setdefault((obj,k),([],[],track_for(obj,k)))
                times.append(float(t))
                values_at.append(v)
        self._compiled=curves

    def evaluate(self,t):
        if self._compiled is None:self.compile()
        disabled=self.data.get('muted',[])
        modes=self.data.get('modes',{})
        for (obj,k),(ts,vs,track) in self._compiled.items():
            if track in disabled or is_locked(self.world,obj,k):continue
            i=bisect.bisect_right(ts,t)
            if not i:value=vs[0]
            elif i>=len(ts) or k in DISCRETE or k.endswith('/visible') or vs[i]==vs[i-1] or t==ts[i-1]:
                value=vs[i-1]
            else:
                u=(t-ts[i-1])/(ts[i]-ts[i-1])
                alpha=amount(modes.get(track,modes.get('all','smooth')),u)
                curve=self.world['curves'].get(track,self.world['curves'].get('all'))
                if curve:alpha=easing(curve,u)
                delta=vs[i]-vs[i-1]
                if k in ANGLES:delta=(delta+180)%360-180
                value=vs[i-1]+delta*alpha
                if k in ANGLES:value=(value+180)%360-180
            self.state[obj][k]=value
        self.sample_machines(t,disabled)
        self.sample_layers(t,disabled)
        for at,obj,k,value in sorted(self.data['events'],key=lambda row:row[0]):
            if at<=t and track_for(obj,k) not in disabled and not is_locked(self.world,obj,k):self.state[obj][k]=value

        self.sample_bakes(t,disabled)

    def set_event(self,t,obj,key,value):
        self.checkpoint()
        if not any(key in k.get(obj,{}) for k in self.data['keys'].values()):
            combine(self.data['keys'].setdefault('0.000',{}),{obj:{key:self.state[obj][key]}})
        self.data['events'].append([t,obj,key,value])
        self.invalidate()

    def movement(self, which, actor, start=0.):
        if which not in ('walk','wave','turn','squat','nod','shake','blink','breath'):raise ValueError('未知动作')
        if not 0<=start<=598:raise ValueError('时间轴长度不能超过 600 秒')
        self.checkpoint()
        initial=self.state[actor].copy()
        keys=self.data['keys']
        if not keys and not self.data['events'] and not self.world['layers'] and 'range' not in self.data:self.data['duration']=start+2
        else:self.data['duration']=max(self.data['duration'],start+2)
        # Only overwrite channels authored by this clip. Preserve unrelated animation even inside it.
        touched={'turn':('angle',),'blink':('blink',),'breath':('breath',),'nod':('headTilt',),'shake':('headYaw',),
                 'wave':('raiseR','follow','grip','smile','headYaw'),
                 'squat':('crouch','raiseR','raiseL','follow','leftPin','footPin','leftFootPin'),
                 'walk':('step','lift','crouch','y','footPin','leftFootPin')}[which]
        for t in list(keys):
            if not start<=float(t)<=start+2:continue
            p=keys[t].get(actor)
            if p is None:continue
            for k in touched:p.pop(k,None)
            if not p:keys[t].pop(actor)
            if not keys[t]:keys.pop(t)
        samples=[i/8 for i in range(17)]
        if which=='blink':samples=[0.,.75,.82,.85,.98,2.]
        for t in samples:
            f=.5-.5*math.cos(math.pi*t)
            if which=='turn':
                update=dict(angle=initial['angle']+90*t)
            elif which=='wave':
                update=dict(raiseR=f,follow=0,grip=.33*f,smile=f*.82,headYaw=15*f)
            elif which=='squat':
                update=dict(crouch=f,raiseR=.28*f,raiseL=.28*f,follow=0,leftPin=0,footPin=0,leftFootPin=0)
            elif which=='blink':
                update=dict(blink=1. if .82<=t<=.85 else initial['blink'])
            elif which=='breath':
                update=dict(breath=initial['breath']+(.82-initial['breath'])*f)
            elif which=='nod':
                update=dict(headTilt=initial['headTilt']+13*f*math.sin(t*math.tau))
            elif which=='shake':
                update=dict(headYaw=initial['headYaw']+22*f*math.sin(t*math.tau))
            else:
                phase=t*math.tau
                update=dict(step=math.sin(phase),lift=math.cos(phase),footPin=0,leftFootPin=0,
                            crouch=.086+.035*abs(math.sin(phase)),y=initial['y']-.55*t)
            combine(keys.setdefault(stamp(start+t),{}),{actor:update})
        self.invalidate()
        self.evaluate(start)

    def merge(self,other,source,target,shift=0.):
        if target not in people(self.state) or source not in people(other.state):raise ValueError('角色选择无效')
        if shift<0 or other.data['duration']+shift>600:raise ValueError('超出时间范围')
        self.checkpoint()
        px=self.state[target]['x']
        new=other.state[source].copy()
        def gaze(i):return remap_ref(i,people(other.state),people(self.state),{source:target})
        new['lookAt']=gaze(new['lookAt'])
        dx=px-new['x']
        new.update(x=px,visible=1)
        self.state[target]=new
        for t,frame in list(self.data['keys'].items()):
            frame.pop(target,None)
            if not frame:self.data['keys'].pop(t)
        self.data['events']=[evt for evt in self.data['events'] if evt[1]!=target]
        for t,values in other.data['keys'].items():
            if source in values:
                row=values[source].copy()
                if 'x' in row:row['x']+=dx
                if 'lookAt' in row:row['lookAt']=gaze(row['lookAt'])
                self.data['keys'].setdefault(stamp(float(t)+shift),{})[target]=row
        for t,who,k,v in other.data['events']:
            if k=='lookAt':v=gaze(v)
            if who==source:self.data['events'].append([t+shift,target,k,v+dx if k=='x' else v])
        if 'lines' in self.data or 'lines' in other.data:
            keep=[row for row in self.data.get('lines',[]) if row['who']!=target]
            self.data['lines']=keep+[dict(r,who=target,start=r['start']+shift,end=r['end']+shift)
                                     for r in other.data.get('lines',[]) if r['who']==source]
        self.data['duration']=max(self.data['duration'],shift+other.data['duration'])
        self.invalidate()
