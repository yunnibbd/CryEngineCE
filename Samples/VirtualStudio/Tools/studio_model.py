"""Desktop scene document and numeric shared-memory link to the local CryEngine launcher."""
import copy
import json
import math
from tracks import Timeline, EASING, track_for, DISCRETE
import mmap
import os
from pathlib import Path
import secrets
import struct
import subprocess
import time
from character import (CHOICES, CONTROLS, DEFAULTS, STYLE, SHAPES, CHANNEL, EXPRESSION,
                       pack_actor, upgrade_actor, limit)

ROOT = Path(__file__).resolve().parents[3]
QA = ROOT / 'solutions_cmake/virtualstudio-qa'
LIBRARY = ROOT.parent / 'VirtualStudio-Local'
BIN = ROOT / 'bin/virtualstudio_qa'
SCENE = 'yaw distance x y z pitch fov chairX chairY chairYaw chairVisible chairZ carX carY carYaw carVisible carScale'.split()
LIGHT = 'x y z level red green blue enabled'.split()
PERSON = ('visible x y angle size jumper width smile blink face build raiseR raiseL crouch headYaw headTilt step lift '
          'follow handX handY handZ tintR tintG tintB skin grip hair leftX leftY leftZ leftPin footX footY footZ '
          'footPin leftFootX leftFootY leftFootZ leftFootPin').split()
POSE = PERSON[11:22] + ['grip'] + PERSON[28:] + CONTROLS
LOOK = PERSON[5:11] + PERSON[22:26] + ['hair'] + STYLE + SHAPES


def scene():
    s = {'view': dict(zip(SCENE, [0, 3.55, 0, 0, .92, 4, 38, -1.20, -.418, 0, 0, 0, 0, 2.4, 72, 0, .69], strict=True))}
    s['view'].update(inertia=1.,cove=1,focus=0)
    for i, x in enumerate([-.89, .89, -2.4, 2.4]):
        values = [int(i < 2), x, 0, 0, 1, i % 2, 0, 0, 0, 0, 0,
                  0, 0, 0, 0, 0, 0, 0, 0, -.286, -.044, .995, 1, 1, 1, 1, 0, 1,
                  .301, -.01, .994, 0, -.109, .027, .064, 0, .109, .027, .064, 0]
        s['ABCD'[i]] = upgrade_actor(dict(zip(PERSON, values, strict=True)))
    lights = [(-1.8,-2.2,2.4,3,1,.927,.85,1), (1.8,-2.2,1.8,2.75,.764,.855,1,1),
              (0,1.25,2.35,1.2,1,.917,.875,1), (0,-1.55,1.5,.82,1,.99,.976,1)]
    for i, values in enumerate(lights):
        s[str(i)] = dict(zip(LIGHT, values, strict=True))
    return s


def camera_view(s):
    """Resolve the authored pivot once per frame. Keep offsets separate from world coordinates."""
    v=s['view'].copy()
    if v.get('focus'):
        p=s['ABCD'[int(v['focus'])-1]]
        v['x']+=p['x']
        v['y']+=p['y']+p['size']*(.11*p['crouch']+p['balance'])
        v['z']=p['size']*(v['z']-.31*p['crouch']+.012*p['breath'])
        v['distance']*=p['size']
    v['focus']=0
    return v


def bounded(k, x):
    if type(x) not in (int, float) or not math.isfinite(x) or abs(x)>10000:
        raise ValueError(f'Invalid {k}')
    if k in ('solid','triangles','strands','collisions','separation','adaptive','compute','layered','hairLod','interaction') and x not in (0,1):
        raise ValueError(f'Invalid switch {k}')
    if k in CHOICES and (int(x)!=x or not 0<=x<len(CHOICES[k])):
        raise ValueError(f'Invalid choice {k}')
    if k in CHANNEL or k in DEFAULTS or k=='size':
        lo,hi=limit(k)
        if not lo<=x<=hi:raise ValueError(f'Out of range {k}')
    return x


def validate(s):
    default = scene()
    if 'view' in s:
        s['view'].setdefault('inertia',1.)
        s['view'].setdefault('cove',1)
        s['view'].setdefault('focus',0)
    if s.keys() != default.keys():
        raise ValueError('Unexpected scene objects')
    for obj, fields in default.items():
        if obj in 'ABCD': upgrade_actor(s[obj])
        if fields.keys() != s[obj].keys():
            raise ValueError(f'Bad fields for {obj}')
        for k,v in s[obj].items():
            bounded(k, v)
    return s


def atomic(path, data):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_suffix('.'+secrets.token_hex(5)+'.tmp')
    with temp.open('x', encoding='utf-8') as f:
        json.dump(data, f, ensure_ascii=False, allow_nan=False, indent=1)
        f.flush()
        os.fsync(f.fileno())
    os.replace(temp, path)


class Document(Timeline):
    def __init__(self):
        self.data = {'schema':2, 'scene':scene(), 'keys':{}, 'duration':3., 'events':[], 'modes':{}, 'muted':[]}
        self.history, self.future = [], []

    @property
    def state(self):
        return self.data['scene']

    def checkpoint(self):
        self.history.append(copy.deepcopy(self.data))
        self.history = self.history[-64:]
        self.future.clear()
        self.invalidate()

    def undo(self, redo=False):
        src, dst = (self.future,self.history) if redo else (self.history,self.future)
        if src:
            dst.append(self.data)
            self.data = src.pop()
            self.invalidate()

    def save(self, file):
        atomic(file, self.data)

    def validate_data(self, new):
        version = new.get('schema')
        if version not in (1,2) or not .1<=new['duration']<=600:
            raise ValueError('Unsupported format')
        if 'lines' in new:
            from speech import validate as validate_lines
            validate_lines(new['lines'],new['duration'])
        if 'range' in new:
            start,stop=new['range']
            if not 0<=start<stop<=new['duration']:raise ValueError('无效工作区间')
        state=validate(new['scene'])
        tracks={'all'} | {track_for(g,k) for g in state for k in state[g]}
        if any(k not in tracks or m not in EASING for k,m in new.setdefault('modes',{}).items()):
            raise ValueError('Unsupported curve')
        if not set(new.setdefault('muted',[])) <= tracks:
            raise ValueError('Unknown track')
        new['schema']=2
        for when, values in new['keys'].items():
            if not 0 <= float(when) <= new['duration']:
                raise ValueError('Invalid time')
            if version==1:validate(values)
            for obj,fields in values.items():
                if obj not in state or not fields.keys() <= state[obj].keys():
                    raise ValueError('Unknown channel')
                for k,v in fields.items():bounded(k,v)
        for t, obj, k, v in new['events']:
            if not 0 <= t <= new['duration'] or obj not in state or k not in state[obj]:
                raise ValueError('Bad event')
            bounded(k, v)

    def load(self, file, check=None):
        new = json.loads(Path(file).read_text(encoding='utf-8-sig'))
        self.validate_data(new)
        if check:check(new)
        self.checkpoint()
        self.data = new

    def chair(self, who):
        self.checkpoint()
        p = self.state[who]
        p.update(follow=2,angle=0,visible=1,size=1,crouch=0)
        self.state['view'].update(chairVisible=1,chairYaw=0,chairX=p['x']-.31,chairY=p['y']-.418,chairZ=0)

    def remove_chair(self):
        self.checkpoint()
        for row in self.data['keys'].values():
            if 'chairVisible' in row.get('view',{}):row['view']['chairVisible']=0
            for k in 'ABCD':
                if row.get(k,{}).get('follow')==2:row[k]['follow']=0
        self.state['view']['chairVisible'] = 0
        for who in 'ABCD':
            if self.state[who]['follow']==2:
                self.state[who]['follow']=0


class Runtime:
    def __init__(self, state, test=False, cpu=False, fixed=False, output_rate=None):
        self.tag = 'Local\\VirtualStudio_'+secrets.token_hex(12)
        self.memory = mmap.mmap(-1, 8192, tagname=self.tag)
        self.counter, self.image, self.reset = 0, 0, 0
        self.output_step=1./output_rate if output_rate else 0.
        self.send(state)
        self.log = 'vs-desk-'+self.tag[-8:]+'.log'
        kw = {}
        if test:
            si = subprocess.STARTUPINFO()
            si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            si.wShowWindow = 0
            kw['startupinfo'] = si
        options = ['-studioTrace'] if test else []
        if cpu:options.append('-studioCPU')
        if test and fixed:options.append('-studioFixedExposure')
        self.proc = subprocess.Popen([BIN/'GameLauncher.exe','-project',QA/'VirtualStudio.cryproject','-devmode',
                                      '-windowed','-logfile',self.log]+options,
                                     cwd=ROOT,env=dict(os.environ,VIRTUALSTUDIO_LINK=self.tag),**kw)

    def send(self, s, quit=False, hold=False):
        camera=camera_view(s)
        # In sampled mode springs advance only when the capture counter changes.
        step=1./120 if hold else self.output_step
        params = [camera[k] for k in SCENE]+[self.image,int(quit),step]
        params += [s[str(j)][k] for j in range(4) for k in LIGHT]
        params += [s['view']['inertia'],self.reset,s['view']['cove']]
        params += [(int(s[who].get('interaction',1))<<9) | (int(s[who].get('hairLod',1))<<8) | (int(s[who].get('compute',0))<<6) | (int(s[who].get('layered',1))<<7) | (int(s[who].get('adaptive',1))<<5) | (int(s[who].get('material',0))<<3) | sum((1<<i)*int(s[who].get(k,0)) for i,k in enumerate(('solid','triangles','strands'))) for who in 'ABCD']
        params += [s[a].get('kit',0)+32*s[a].get('form',0) for a in 'ABCD']+[5.]
        params += [s[who][k] for who in 'ABCD' for k in PERSON]
        for who in 'ABCD':
            params.extend(pack_actor(s[who]))
        payload = struct.pack('<1248f',*params)
        struct.pack_into('<i',self.memory,0,self.counter+1)
        self.memory[128:128+len(payload)] = payload
        self.counter += 2
        struct.pack_into('<i',self.memory,0,self.counter)

    def capture_file(self, number=None):
        return QA/f'desktop_{self.proc.pid}_{self.image if number is None else number}.jpg'

    def joints(self, actor):
        start=5120+180*'ABCD'.index(actor)
        return list(struct.iter_unpack('<3f',self.memory[start:start+180]))

    def physics(self, actor):
        names = ('soft_mm cloth_mm hair_mm volume_residual_mm cloth_before_mm cloth_after_mm '
                 'hair_before_mm hair_after_mm contacts steps solve_us reset layer_before_mm '
                 'layer_after_mm self_contacts radius_mm').split()
        return dict(zip(names,struct.unpack_from('<16f',self.memory,5840+64*'ABCD'.index(actor)),strict=True))

    def mesh_stats(self,actor):
        names='seq kind vertices triangles elements contacts pairs before after peak us inverted finite written steps epoch'.split()
        return {key:dict(zip(names,struct.unpack_from('<16f',self.memory,6096+256*'ABCD'.index(actor)+64*i),strict=True))
                for i,key in enumerate(('body','top','pants','hair'))}

    def counters(self,actor):
        return {key:dict(zip(('backend','bytes','contacts','swept'),struct.unpack_from('<4f',self.memory,7120+64*'ABCD'.index(actor)+16*i),strict=True))
                for i,key in enumerate(('body','top','pants','hair'))}

    def status(self):
        seq,ack,tick,err,shot,fps,*pos = struct.unpack_from('<5if24f',self.memory)
        return dict(ack=ack,frames=tick,error=err,shot=shot,fps=fps,motion=struct.unpack_from('<2f',self.memory,120),
                    hands=[pos[i:i+3] for i in range(0,12,3)],feet=[pos[i:i+3] for i in range(12,24,3)])

    def wait(self, frames=14, shot=False, timeout=35):
        deadline=time.monotonic()+timeout
        first=None
        while time.monotonic()<deadline:
            st=self.status()
            if self.proc.poll() is not None:
                raise RuntimeError('Launcher stopped, inspect '+self.log)
            if st['ack']==self.counter:
                if st['error']: raise RuntimeError(str(st))
                if first is None: first=st['frames']
                if st['frames']>=first+frames and (not shot or st['shot']==self.image): return st
            time.sleep(.015)
        raise TimeoutError(self.log+' '+str(self.status()))
