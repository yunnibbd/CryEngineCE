"""Desktop scene document and numeric shared-memory link to the local CryEngine launcher."""
import copy
import json
import math
from tracks import Timeline, EASING, track_for
import mmap
import os
from pathlib import Path
import secrets
import zlib
from rig import RIG,BONES,DIGITS
from world import (Scene,World,people,resolve,check_world,blank,check_object,OBJECT,
                   KINDS,xyz,rot,factors,SPLIT,ENV,SURFACE,NATIVE_VIEW,locked)
import struct
import subprocess
import time
from character import (CHOICES, CONTROLS, DEFAULTS, STYLE, SHAPES, CHANNEL, FACE_ACTIONS,
                       pack_actor, upgrade_actor, limit)

ROOT = Path(__file__).resolve().parents[3]
QA = Path(os.environ.get('VS9_PROJECT',ROOT / 'solutions_cmake/virtualstudio-qa')).resolve()
LIBRARY = Path(os.environ.get('VS9_LIBRARY',ROOT.parent / 'VirtualStudio-Local')).resolve()
BIN = Path(os.environ.get('VS9_BIN',ROOT / 'bin/virtualstudio_qa')).resolve()
SCENE = 'yaw distance x y z pitch fov chairX chairY chairYaw chairVisible chairZ carX carY carYaw carVisible carScale'.split()
LIGHT = 'x y z level red green blue enabled'.split()
PERSON = ('visible x y angle size jumper width smile blink face build raiseR raiseL crouch headYaw headTilt step lift '
          'follow handX handY handZ tintR tintG tintB skin grip hair leftX leftY leftZ leftPin footX footY footZ '
          'footPin leftFootX leftFootY leftFootZ leftFootPin').split()
POSE = ['bodyIK'] + PERSON[11:22] + ['grip'] + PERSON[28:] + CONTROLS + list(RIG)[1:]
LOOK = PERSON[5:11] + PERSON[22:26] + ['hair'] + STYLE + SHAPES + list(FACE_ACTIONS)


def scene():
    s = {'view': dict(zip(SCENE, [0, 3.55, 0, 0, .92, 4, 38, -1.20, -.418, 0, 0, 0, 0, 2.4, 72, 0, .69], strict=True))}
    s['view'].update(inertia=1.,cove=1,focus=0,**ENV,**NATIVE_VIEW)
    for i, x in enumerate([-.89, .89, -2.4, 2.4]):
        values = [int(i < 2), x, 0, 0, 1, i % 2, 0, 0, 0, 0, 0,
                  0, 0, 0, 0, 0, 0, 0, 0, -.286, -.044, .995, 1, 1, 1, 1, 0, 1,
                  .301, -.01, .994, 0, -.109, .027, .064, 0, .109, .027, .064, 0]
        s['ABCD'[i]] = upgrade_actor(dict(zip(PERSON, values, strict=True)))
    lights = [(-1.8,-2.2,2.4,3,1,.927,.85,1), (1.8,-2.2,1.8,2.75,.764,.855,1,1),
              (0,1.25,2.35,1.2,1,.917,.875,1), (0,-1.55,1.5,.82,1,.99,.976,1)]
    for i, values in enumerate(lights):
        s[str(i)] = dict(zip(LIGHT, values, strict=True))
    return Scene(s)


def camera_view(s):
    """Resolve the authored pivot once per frame. Keep offsets separate from world coordinates."""
    s=resolve(s)
    v=s['view'].copy()
    if v.get('focus') and 0<int(v['focus'])<=len(people(s)):
        p=s[people(s)[int(v['focus'])-1]]
        v['x']+=p['x']
        v['y']+=p['y']+p['size']*(.11*p['crouch']+p['balance'])
        v['z']=p.get('z',0)+p['size']*(v['z']-.31*p['crouch']+.012*p['breath'])
        v['distance']*=p['size']
    v['focus']=0
    return v


def bounded(k, x):
    if type(x) not in (int, float) or not math.isfinite(x) or abs(x)>10000:
        raise ValueError(f'Invalid {k}')
    if k.startswith('mat/'):
        if k.endswith('/visible') and x not in (0,1):raise ValueError('无效的材质可见性')
        if not 0<=x<=(50 if k.endswith('/glow') else 16 if k.endswith(('/red','/green','/blue')) else 1):
            raise ValueError('材质参数越界')
    if k in ENV:
        if k in ('grading','reflections','shadows','vignette','fogEnable') and x not in (0,1):raise ValueError('无效环境开关')
        if not (-6 if k=='exposure' else 0)<=x<=32:raise ValueError('环境参数越界')
    if k in ('bodyIK','solid','triangles','strands','collisions','separation','adaptive','compute','layered','hairLod','interaction','nativeRuntime','engineIK','nativePhysics','spatialVR') and x not in (0,1):
        raise ValueError(f'Invalid switch {k}')
    if k in ('focus','lookAt'):
        if not 0<=x<=SPLIT//1824 or x!=int(x):raise ValueError('无效角色引用')
        return x
    if k=='traceTextures' and x not in (128,256,512,1024):raise ValueError('无效光追纹理分辨率')
    if k in CHOICES and (int(x)!=x or not 0<=x<len(CHOICES[k])):
        raise ValueError(f'Invalid choice {k}')
    if k in CHANNEL or k in DEFAULTS or k=='size':
        lo,hi=limit(k)
        if not lo<=x<=hi:raise ValueError(f'Out of range {k}')
    return x


def validate(s,w=None):
    default = scene()
    if 'view' in s:
        s['view'].setdefault('inertia',1.)
        s['view'].setdefault('cove',1)
        s['view'].setdefault('focus',0)
        for k,v in ENV.items():s['view'].setdefault(k,v)
        for k,v in NATIVE_VIEW.items():s['view'].setdefault(k,v)
    if w:
        check_world(w,s)
        for name in w['nodes']:
            if name not in default:default[name]=default['A'].copy() if name.startswith('p') else OBJECT
            if name.startswith('o'):
                s[name].setdefault("castShadow",0)
                for k,v in SURFACE.items():s[name].setdefault(k,v)
            if 'skeleton' in w['nodes'][name]:
                from live_pose import defaults,load_asset,check_channels
                info=load_asset(w['nodes'][name]['skeleton'])
                default[name].update(defaults(info))
                check_channels(info,s[name])
    if s.keys() != default.keys():
        raise ValueError('Unexpected scene objects')
    for obj, fields in default.items():
        if obj in people(s): upgrade_actor(s[obj])
        if fields.keys() != s[obj].keys():
            raise ValueError(f'Bad fields for {obj}')
        for k,v in s[obj].items():
            (check_object if obj.startswith('o') else bounded)(k, v)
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


from director import Director


class Document(Timeline,World,Director):
    def __init__(self):
        self.data = {'schema':2, 'world':blank(), 'scene':scene(), 'keys':{}, 'duration':3., 'events':[], 'modes':{}, 'muted':[]}
        self.history, self.future = [], []

    @property
    def state(self):
        s=self.data['scene']
        if not isinstance(s,Scene):
            s=self.data['scene']=Scene(s)
        if 'world' not in self.data:self.data['world']=blank()
        s.world=self.data['world']
        return s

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
        state=validate(new['scene'],new.setdefault('world',blank()))
        count=len(people(state))
        for frame in [state,*new['keys'].values()]:
            for p in frame.values():
                for field in ('focus','lookAt'):
                    if p.get(field,0)>count:raise ValueError('角色引用不存在')
        tracks={'all'} | {track_for(g,k) for g in state for k in state[g]}
        from logic import validate as validate_rules
        validate_rules(new['world'],state)
        from blend import valid_shape,check_layer
        w=new['world']
        from director import check_director
        check_director(w,state)
        for layer in w['layers']:check_layer(layer,state)
        if any(line['who'] not in people(state) for line in new.get('lines',[])):raise ValueError('对白角色不存在')
        if any(track not in tracks or not valid_shape(v) for track,v in w['curves'].items()):raise ValueError('无效曲线')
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
                for k,v in fields.items():(check_object if obj.startswith('o') else bounded)(k,v)
        for t, obj, k, v in new['events']:
            if not 0 <= t <= new['duration'] or obj not in state or k not in state[obj]:
                raise ValueError('Bad event')
            (check_object if obj.startswith('o') else bounded)(k, v)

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
            for k in people(self.state):
                if row.get(k,{}).get('follow')==2:row[k]['follow']=0
        self.state['view']['chairVisible'] = 0
        for who in people(self.state):
            if self.state[who]['follow']==2:
                self.state[who]['follow']=0


class Runtime:
    def __init__(self, state, test=False, cpu=False, fixed=False, output_rate=None, skin_capture=False, collision_audit=False, joint_audit=False, contact_capture=False, cloth_audit=False):
        self.tag = 'Local\\VirtualStudio_'+secrets.token_hex(12)
        self.memory = mmap.mmap(-1, 2*SPLIT, tagname=self.tag)
        self.counter, self.image, self.reset = 0, 0, 0
        self.pose_history={}
        self.pose_history_reset=self.reset
        self.output_step=1./output_rate if output_rate else 0.
        from portrait_rig import Dynamics
        self.dynamics=Dynamics()
        self.live_trace=None
        self.live_trace_key=None
        self.live_trace_error=None
        self.native_pose_keys={}
        self.native_reset=self.reset
        self.native_enabled=False
        self.send(state)
        self.log = 'vs-desk-'+self.tag[-8:]+'.log'
        kw = {}
        if test:
            si = subprocess.STARTUPINFO()
            si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            si.wShowWindow = 0
            kw['startupinfo'] = si
        options = ['-studioTrace'] if test else []
        if os.environ.get('VS9_SET')=='atelier':
            if not (QA/'Assets/levels/atelier/level.pak').is_file():raise FileNotFoundError('请先运行 atelier.py 构建独立摄影棚')
            options.append('-studioAtelier')
        if test and (skin_capture or contact_capture):options.append('-studioSkinSnapshot')
        if test and contact_capture:options.append('-studioContactSnapshot')
        if test and collision_audit:options.append('-studioCollisionAudit')
        if test and cloth_audit:options.append('-studioClothCollisionAudit')
        if test and joint_audit:options.append('-studioJointCollisionAudit')
        if cpu:options.append('-studioCPU')
        if test and fixed:options.append('-studioFixedExposure')
        project=os.environ.get('VS9_PROJECT_FILE','Atelier.cryproject' if '-studioAtelier' in options else 'VirtualStudio.cryproject')
        if os.environ.get('VS9_LEVEL'):
            options.extend(['-studioLevel',os.environ['VS9_LEVEL']])
        if os.environ.get('VS9_OPENXR')=='1':
            if not (BIN/'CryOpenXR.dll').is_file():raise FileNotFoundError('请先编译 CryOpenXR 插件')
            vr=json.loads((QA/project).read_text(encoding='utf8'))
            vr['require']['plugins'].append(dict(guid='',type='EType::Native',path='CryOpenXR'))
            vr['console_variables'].update(sys_vr_support='1',hmd_device='Plugin_OpenXR',hmd_tracking_origin='1',r_Driver='DX11',r_StereoMode='1',r_StereoOutput='7')
            if test:
                # Unattended integration tests record every assertion and fail
                # on the log rather than leaving an interactive modal open.
                vr['console_variables'].update(sys_asserts='1',sys_log_asserts='1',sys_assert_dialogues='0')
            project=Path(project).stem+'OpenXR.cryproject'
            atomic(QA/project,vr)
        self.proc = subprocess.Popen([BIN/'GameLauncher.exe','-project',QA/project,'-devmode',
                                      '-windowed','-logfile',self.log]+options,
                                     cwd=ROOT,env=dict(os.environ,VIRTUALSTUDIO_LINK=self.tag),**kw)

    def send(self, s, quit=False, hold=False, trace=None):
        if trace is None and self.live_trace is not None and not quit:
            from trace_scene import prepare,prepare_native
            native=len(self.live_trace)==6 and self.live_trace[5]>=9
            key=tuple((who,s.world['nodes'][who].get('portrait',{}).get('surface'),s[who]['visible'])
                      for who in people(s))
            if not native:key+=(s['view'].get('chairVisible',0),s['view'].get('carVisible',0))
            if key!=self.live_trace_key:
                try:
                    if native:
                        prepare_native(s)
                        self.live_trace_key=tuple((who,s.world['nodes'][who].get('portrait',{}).get('surface'),s[who]['visible']) for who in people(s))
                    else:
                        prepare(s)
                        self.live_trace_key=key
                except ValueError as exc:
                    self.live_trace=None
                    self.live_trace_key=None
                    self.live_trace_error=str(exc)
            trace=self.live_trace
        elif trace is not None and len(trace)==6 and trace[5]>=9 and not quit:
            from trace_scene import prepare_native
            prepare_native(s)
        if self.pose_history_reset!=self.reset:
            self.pose_history.clear()
            self.pose_history_reset=self.reset
        locks=(getattr(s,'world',None) or {}).get('locks',{})
        handles=getattr(s,'handles',())
        local=getattr(s,'local',False)
        nodes=(getattr(s,'world',None) or {}).get('nodes',{})
        cached=getattr(s,'cache_frame',{})
        baked=getattr(s,'baked',None) or {}
        cursor=getattr(s,'cursor',None)
        running=bool(getattr(s,'runtime_running',False))
        grips=getattr(s,'runtime_grips',None) or {}
        vr_actor=getattr(s,'runtime_actor',None)
        native_mode=bool(s['view'].get('nativePhysics') or s['view'].get('spatialVR'))
        native_flags=int(native_mode)|2*int(running and native_mode)|4*int(bool(s['view'].get('spatialVR')))
        version=struct.unpack_from('<I',self.memory,2*SPLIT-12)[0]
        native_trace=trace is not None and len(trace)==6 and trace[5]>=9
        enhanced=version>=4 and bool(native_flags or self.native_enabled or native_trace)
        self.native_enabled=bool(native_flags) and enhanced
        if self.native_reset!=self.reset:
            self.native_pose_keys.clear();self.native_reset=self.reset
        s=resolve(s)
        camera=camera_view(s)
        # In sampled mode springs advance only when the capture counter changes.
        step=1./120 if hold else self.output_step
        params = [camera[k] for k in SCENE]+[self.image,int(quit),step]
        params += [s[str(j)][k] for j in range(4) for k in LIGHT]
        params += [s['view']['inertia'],self.reset,s['view']['cove']]
        actors=people(s)
        if enhanced and native_flags&4:
            feedback=self.native_feedback()
            if feedback and feedback['actor']<len(actors):
                from manipulators import pin
                who=actors[feedback['actor']]
                p=s[who]
                if p['visible']:
                    for side,hand in enumerate(feedback['hands']):
                        if not hand['flags']&1:continue
                        limb=1-side
                        pin(p,limb,hand['position'],True)
                        prefix='l' if side==0 else 'r'
                        p['mix/'+prefix+'Hand']=1.
                        p['gripL' if side==0 else 'grip']=hand['grip']
                        for finger,curl in zip(('Thumb','Index','Mid','Ring','Pinky'),hand['curl']):
                            p['curl/'+prefix+finger]=curl
                        p['engineIK']=1
        from live_pose import packet
        payload=bytearray(struct.pack('<73f',*params,*(camera.get(k,v) for k,v in ENV.items())))
        ids=set()
        def ident(name):
            uid=zlib.crc32(name.encode('ascii'))
            if not uid or uid in ids:raise ValueError('场景编号冲突')
            ids.add(uid)
            return uid
        for who in actors:
            p=s[who]
            node=nodes.get(who,{})
            flags=sum(int(p.get(k,0))<<shift for k,shift in zip(
                ('solid','triangles','strands','material','adaptive','compute','layered','hairLod','interaction'),
                (0,1,2,3,5,6,7,8,9)))
            if node.get('skeleton'):
                flags|=int(p.get('nativeRuntime',1))<<10
                flags|=int(p.get('engineIK',0))<<11
                driver=node.get('retargetFrom')
                if driver in actors and driver!=who and nodes.get(driver,{}).get('skeleton'):
                    flags|=(actors.index(driver)+1)<<12
            bits=sum(1<<i for i,k in enumerate(BONES) if k in locks.get(who,()))
            payload.extend(struct.pack('<I455f',ident(who),flags,p['kit']+32*p['form'],
                                       *(p[k] for k in PERSON),*pack_actor(p),*(p[k] for k in RIG),bits&2047,bits>>11))
            cfg=node.get('portrait')
            if cfg and cfg['enabled']:
                from portrait_rig import direct_gaze,prepare
                if cfg.get('guideVersion')!=10:
                    from rig_asset import load_asset
                    prepare(load_asset(cfg['source']),cfg)
                direct_gaze(s,who,actors,cfg)
                p['_cursor']=cursor or 0.
                if who in cached:p['_cached']=cached[who]
                if who not in cached or not {'soft','cloth','hair'}<=cached[who][0]:
                    p['_modes']=self.dynamics.values(who,p,cfg,cursor if cursor is not None else time.monotonic())
            if p['visible']:history=self.pose_history.setdefault(who,{})
            else:
                self.pose_history.pop(who,None)
                history=None
            payload.extend(packet(node.get('skeleton'),p,camera,cfg,history,step if step>0. else 1./60))
        self.pose_history={who:self.pose_history[who] for who in actors if who in self.pose_history}
        count=0
        object_data=bytearray()
        body_data=bytearray()
        current_poses={}
        for k,node in nodes.items():
            p=s[k]
            kind=KINDS.index(node['kind'])
            if kind==7:
                if k not in handles:continue
                kind=0
            flags=int(p['visible']) | (2+4*int(local) if k in handles else 0) | (8 if p.get('collision') else 0)
            if node.get('animated'):flags|=16
            if kind==6 and p.get('castShadow'):flags|=32
            # Point lights carry colour, power and radius. Geometry uses the same
            # five channels for its local bounds and normalized animation cursor.
            if kind==6:extra=[p[k] for k in ('red','green','blue','level','radius')]
            else:extra=[*node.get('bounds',{1:(.5,.51,1.1),2:(1.98,4.44,1.3)}.get(kind,(1,1,1))),p.get('phase',0),0]
            object_data.extend(struct.pack('<III32s21f',ident('g'+k),kind,flags,node.get('asset','').encode('ascii'),
                                       *xyz(p),*rot(p),*factors(p),*extra,*(p.get(k,v) for k,v in SURFACE.items())))
            if enhanced:
                pose=tuple(round(v,5) for v in (*xyz(p),*rot(p),*factors(p)))
                current_poses[k]=pose
                dynamic=bool(p.get('dynamic') and not locked(nodes,k) and kind not in (0,6) and k not in baked)
                grip=grips.get(k) if dynamic else None
                target,yaw=grip or (xyz(p),p.get('angle',0.))
                body_flags=int(dynamic)+2*int(grip is not None)+4*int(self.native_pose_keys.get(k)!=pose)
                body_data.extend(struct.pack('<I11f',body_flags,*(p.get(name,OBJECT[name]) for name in
                    ('mass','friction','bounce','stiffness','drag','spin','angularDrag')),*target,yaw))
            count+=1
        if enhanced:
            if count>512:raise ValueError('原生物理场景最多支持 512 个对象')
            actor_index=actors.index(vr_actor) if vr_actor in actors else 0
            payload.extend(struct.pack('<4I',native_flags,actor_index,self.reset,int(s['view'].get('traceTextures',128))))
            payload.extend(body_data)
        payload.extend(object_data)
        self.native_pose_keys=current_poses if enhanced else {}
        if trace is not None:
            if len(trace) not in (5,6):raise ValueError('无效的路径追踪请求')
            if (len(trace)==5 or trace[5]<9) and os.environ.get('VS9_SET')!='atelier':
                raise ValueError('摄影棚离线渲染请从独立摄影棚启动')
            payload.extend(struct.pack('<4If',*trace[:5]))
            if len(trace)==6:
                if trace[5] not in (1,2,6,7,8,9,10,11,12,13):raise ValueError('不支持的路径追踪模式')
                version=struct.unpack_from('<I',self.memory,2*SPLIT-12)[0]
                if version<(3 if trace[5]>=9 else 2 if trace[5] in (7,8) else 1):
                    raise ValueError('请更新 VirtualStudio 插件后再选择渲染设备')
                payload.extend(struct.pack('<I',trace[5]))
        if len(payload)+160>SPLIT:raise ValueError('场景过大')
        self.actors=actors
        struct.pack_into('<i',self.memory,0,self.counter+1)
        struct.pack_into('<4I',self.memory,128,10 if enhanced else 9,len(actors),count,len(payload))
        self.memory[160:160+len(payload)] = payload
        self.counter += 2
        struct.pack_into('<i',self.memory,0,self.counter)

    def capture_file(self, number=None):
        return QA/f'desktop_{self.proc.pid}_{self.image if number is None else number}.jpg'

    def offset(self,actor):
        return SPLIT+1208*self.actors.index(actor)

    def objects(self):
        return dict(zip(['people','props','lights','meshes'],struct.unpack_from('<4I',self.memory,144)))

    def rig(self,actor):
        off=self.offset(actor)
        return dict(extra=list(struct.iter_unpack('<3f',self.memory[off+564:off+696])),
                    bones=dict(zip(BONES,struct.iter_unpack('<4f',self.memory[off+696:off+1048]))),
                    digits=dict(zip(DIGITS,struct.iter_unpack('<4f',self.memory[off+1048:off+1208]))))

    def joints(self, actor):
        start=self.offset(actor)
        return list(struct.iter_unpack('<3f',self.memory[start:start+180]))

    def physics(self, actor):
        names = ('soft_mm cloth_mm hair_mm volume_residual_mm cloth_before_mm cloth_after_mm '
                 'hair_before_mm hair_after_mm contacts steps solve_us reset layer_before_mm '
                 'layer_after_mm self_contacts radius_mm').split()
        return dict(zip(names,struct.unpack_from('<16f',self.memory,self.offset(actor)+180),strict=True))

    def mesh_stats(self,actor):
        names='seq kind vertices triangles elements contacts pairs before after peak us inverted finite written steps epoch'.split()
        return {key:dict(zip(names,struct.unpack_from('<16f',self.memory,self.offset(actor)+244+64*i),strict=True))
                for i,key in enumerate(('body','top','pants','hair'))}

    def counters(self,actor):
        return {key:dict(zip(('backend','bytes','contacts','swept'),struct.unpack_from('<4f',self.memory,self.offset(actor)+500+16*i),strict=True))
                for i,key in enumerate(('body','top','pants','hair'))}

    def contacts(self,actor):
        """Current-pose exact surface contact results; older plugins have no sideband."""
        index=self.actors.index(actor)
        base=SPLIT+1208*((SPLIT-160-292)//1868)+208*index
        keys='version seq expected resolved crossings_before crossings_after points swept self_before self_after before_mm after_mm correction_mm'.split()
        return {key:dict(zip(keys,struct.unpack_from('<10I3f',self.memory,base+52*i),strict=True))
                for i,key in enumerate(('body','top','pants','hair'))}

    def joint_contacts(self,actor):
        """Joint proxy feedback, with stable offsets for the existing result data."""
        base=SPLIT+(1208+208)*((SPLIT-160-292)//1868)+44*self.actors.index(actor)
        keys='version seq proxies pairs before after before_mm after_mm rotation_deg error_before error_after'.split()
        return dict(zip(keys,struct.unpack_from('<6I5f',self.memory,base),strict=True))

    def native_pose(self,actor):
        base=SPLIT+(1208+208+44)*((SPLIT-160-292)//1868)+40*self.actors.index(actor)
        keys='version requested completed surface_seq mesh_request body_samples refinements missed joint_delta_mm joint_delta_deg'.split()
        return dict(zip(keys,struct.unpack_from('<8I2f',self.memory,base),strict=True))

    def status(self):
        seq,ack,tick,err,shot,fps,*pos = struct.unpack_from('<5if24f',self.memory)
        version,serial,mode=struct.unpack_from('<3I',self.memory,2*SPLIT-12)
        return dict(ack=ack,frames=tick,error=err,shot=shot,fps=fps,motion=struct.unpack_from('<2f',self.memory,120),
                    trace_device=mode if version>=1 and serial==ack else 0,
                    hands=[pos[i:i+3] for i in range(0,12,3)],feet=[pos[i:i+3] for i in range(12,24,3)])

    def native_feedback(self):
        base=2*SPLIT-12-30872
        stamp,version,serial,count,actor,contacts=struct.unpack_from('<i5I',self.memory,base)
        if stamp&1 or version!=1 or count>512 or contacts>512:return None
        data=bytes(self.memory[base:base+30872])
        if stamp!=struct.unpack_from('<i',self.memory,base)[0]:return None
        hands=[]
        for i in range(2):
            values=struct.unpack_from('<2I14f',data,24+64*i)
            hands.append(dict(flags=values[0],object=values[1],position=values[2:5],rotation=values[5:9],
                              curl=values[9:14],trigger=values[14],grip=values[15]))
        bodies={}
        for i in range(count):
            values=struct.unpack_from('<3I10f',data,152+52*i)
            bodies[values[0]]=dict(flags=values[1],contacts=values[2],position=values[3:6],rotation=values[6:10],velocity=values[10:])
        pairs=[struct.unpack_from('<2I',data,152+52*512+8*i) for i in range(contacts)]
        return dict(stamp=stamp,serial=serial,actor=actor,hands=hands,bodies=bodies,contacts=pairs)

    def sync_native_bodies(self,doc,feedback):
        from interaction import localize
        s=doc.state;resolved=resolve(s)
        changed=False
        for k,node in doc.nodes.items():
            body=feedback['bodies'].get(zlib.crc32(('g'+k).encode('ascii')))
            if not body or not body['flags']&1 or not s[k].get('dynamic') or locked(doc.nodes,k):continue
            if k not in resolved:continue
            parent=resolved.get(node['parent'])
            w,x,y,z=body['rotation']
            pitch=math.degrees(math.atan2(2*(w*x+y*z),1-2*(x*x+y*y)))
            roll=math.degrees(math.asin(max(-1.,min(1.,2*(w*y-z*x)))))
            yaw=math.degrees(math.atan2(2*(w*z+x*y),1-2*(y*y+z*z)))
            values=dict(zip('xyz',localize(body['position'],parent)))
            values.update(angle=yaw-(parent['angle'] if parent else 0.),pitch=pitch,roll=roll)
            changed|=any(abs(s[k][name]-value)>1.e-5 for name,value in values.items())
            s[k].update(values)
            pose=resolve(s)[k]
            self.native_pose_keys[k]=tuple(round(v,5) for v in (*xyz(pose),*rot(pose),*factors(pose)))
        return changed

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
