"""Sparse, bind-space guides. Indices are resolved from semantic groups, never from asset IDs."""
import struct
import math
from functools import lru_cache
import numpy as np
from character import VISEMES,FACE_ACTIONS
from rig_asset import DEST,load_asset
from portrait import slots,digest

# Mouth opening, width, rounding and upper lip. Only directly authored inputs are consumed.
MOUTH={'AA':(1,.14,.03,.15),'EH':(.55,.58,0,.15),'ER':(.35,-.15,.34,.12),'F':(.08,.18,0,.5),
       'IH':(.22,.45,0,.12),'IY':(.18,.83,0,.15),'K':(.58,.05,.06,.21),'L':(.44,.12,.04,.1),
       'OW':(.67,-.49,.78,.1),'S':(.11,.53,.04,.24),'T':(.13,.29,0,.27),'TH':(.21,.26,0,.4),
       'UW':(.27,-.61,1,.06),'W':(.19,-.56,.87,.09),'M':(-.05,0,.1,-.05),'SH':(.16,-.17,.49,.28)}
ZONES=['额头','肩背','领口','腰部','腿部']
DRIVES=['soft','garment','hair']

# Bind authored facial targets first; generate guides for missing targets.
ACTION_ALIASES=(('browInnerUp','AU01'),('browOuterUp','AU02'),('browDown','AU04'),
                ('cheekSquint','AU06'),('eyeBlinkLeft','PHMEyesClosedL','AU43L'),
                ('eyeBlinkRight','PHMEyesClosedR','AU43R'),('mouthSmileLeft','PHMMouthSmileL','AU12L'),
                ('mouthSmileRight','PHMMouthSmileR','AU12R'),('mouthFrown','AU15'),
                ('mouthPucker','AU18'),('jawOpen','AU26'))


def face_actions(info,p,config=None):
    values=np.asarray([p.get(k,0.) for k in FACE_ACTIONS],dtype=float).clip(0.,1.)
    values[:2]*=1.-values[2]
    values[2]*=1.-max(values[:2])
    values[6:8]*=1.-values[8]
    values[8]*=1.-max(values[6:8])
    native={}
    names={''.join(c for c in name.casefold() if c.isalnum()):name for name in info['native']}
    explicit=(config or {}).get('actionMapping',{})
    for i,(key,aliases) in enumerate(zip(FACE_ACTIONS,ACTION_ALIASES,strict=True)):
        binding=explicit.get(key)
        if binding=='-':
            values[i]=0.
            continue
        match=binding if binding in info['native'] else next((names[a.casefold()] for a in aliases if a.casefold() in names),None)
        if match:
            native[match]=min(1.,native.get(match,0.)+values[i])
            values[i]=0.
    return values,native


def indices(info):
    return {b['name'].rsplit(':',1)[-1].casefold():i for i,b in enumerate(info['bones'])}


def mapping(info,conf):
    names=info['native']
    result={}
    for label,field in VISEMES.items():
        guess=next((n for n in names if n.casefold() in {field[6:].casefold(),'viseme_'+label.lower()}),'')
        result[label]=conf.get('mapping',{}).get(label,guess)
    return result


def prepare(info,cfg):
    groups=[kind for i,kind,data,maps in slots(info,cfg)]
    anchor=cfg.get('anchor',{})
    key=digest([info['id'],groups,anchor,'guides10.1'])
    cfg['guides']=key
    cfg['guideVersion']=10
    path=DEST/(key+'.v9g')
    cfg.setdefault('zones',[1.,1.,1.,1.,1.])
    cfg.setdefault('motion',dict(soft=1.,garment=1.,hair=1.))
    caps=inspect_rig(info['id'],tuple(groups),key,tuple(sorted(anchor.items())))
    cfg['support']=dict(caps)
    if not path.is_file():
        inspect_rig.cache_clear()
        inspect_rig(info['id'],tuple(groups),key,tuple(sorted(anchor.items())))


@lru_cache(32)
def inspect_rig(source,groups,key,settings):
    info=load_asset(source)
    n=info['vertices']
    types=np.full(n,'plain',dtype='U9')
    layer=np.zeros(n,bool)
    fabric=np.zeros(n,bool)
    pts=[]
    seam=[]
    adjacent=[]
    with np.load(DEST/(source+'.npz'),allow_pickle=False) as arrays:
        for j,part in enumerate(info['parts']):
            p=arrays[str(j)+'_xyz']
            pts.append(p)
            t=arrays[str(j)+'_tri']+part['start']
            m=arrays[str(j)+'_mat']
            for k,i in enumerate(part['slots']):
                ids=np.unique(t[m==k])
                types[ids]=groups[i]
                if part['kind']=='garment':
                    fabric[ids]=True
                    if np.ptp(p[:,2])>.15:layer[ids]=True
                if 'lining' in info['materials'][i]['name'].lower():
                    seam.extend(np.intersect1d(ids,t[m!=k]))
                    adjacent.append(t[m==k])
    x,y,z=np.vstack(pts).T
    def pivot(name):return info['bones'][info['mapping'][name]]['pivot'][2]
    hip,shoulder,head=pivot('hip'),pivot('lShldr'),pivot('head')
    side=np.sign(x)
    region=np.where(z>head,1,np.where(z>shoulder-.19,np.where(abs(x)<.087,3,2),np.where(z>hip-.085,4,5))).astype('u1')
    data=[]
    def add(channel,a=0.,b=0.,c=0.):
        v=np.column_stack(np.broadcast_arrays(a,b,c,np.zeros(n,dtype='f'))[:3])
        keep=np.flatnonzero((v*v).sum(1)>1.e-13)
        if len(keep):data.append(np.column_stack((keep,np.full(len(keep),channel),v[keep])).astype('<f4'))
    # Fit face fields to the imported mouth and eyes, keeping all hair and apparel out.
    mouth=types=='lip'
    face=np.isin(types,['face','skin','lip','lash']) & (z>head-.12)
    eye=np.isin(types,['iris','cornea'])
    eye_bones=all(k in indices(info) for k in ('leye','reye'))
    if mouth.any():
        near=mouth & (y<y[mouth].min()+.018)
        mid=np.median(z[near])
        offset=np.median(x[near])
        dx=x-offset
        w=face*np.exp(-((z-mid)/.024)**2-(dx/.039)**4)*np.clip((y[mouth].min()+.049-y)/.034,0,1)
        add(0,0,.002*w,-.010*w*np.clip((mid+.003-z)/.007,0,1))
        add(1,.235*dx*w)
        add(2,-dx*.13*w,-.006*w)
        add(3,0,0,.005*w*np.clip((z-mid+.002)/.005,0,1))
    if eye.any():
        mid=(np.max(z[eye])+np.min(z[eye]))*.5
        lr=np.median(abs(x[eye]))
        w=face*np.exp(-((z-mid)/.017)**2-((abs(x)-lr)/.024)**2)*np.clip((np.median(y[eye])+.022-y)/.025,0,1)
        add(4,0,0,.0035*w)
        if not eye_bones:
            # Small optical displacement only. A flat eye card cannot provide corneal rotation.
            add(5,.002*eye)
            add(6,0,0,.00145*eye)
            add(7,0,.002*eye,(mid-z)*eye*.85)
        # Separate lid fields based on each eye's geometry, tapered into skin.
        for j,sign in enumerate((1,-1)):
            selected=eye & (x*sign>0)
            if not selected.any():continue
            ex,ey,ez=np.median(np.column_stack((x,y,z))[selected],axis=0)
            dx=x-ex
            front=face*np.clip((ey+.026-y)/.029,0,1)
            lid=front*np.exp(-(dx/.018)**4-((z-ez)/.013)**4)
            add(20+j,0,-.0015*lid,(ez-z)*lid*.90)
            if j==0:
                inner=np.clip(1-abs(x)/max(abs(ex),.015),0,1)
                brow=face*np.clip((ey+.035-y)/.033,0,1)*np.exp(-((abs(x)-abs(ex))/.033)**2-((z-ez-.028)/.022)**2)
                cheek=face*np.clip((ey+.032-y)/.035,0,1)*np.exp(-((abs(x)-abs(ex))/.037)**2-((z-ez+.024)/.023)**2)
                wrinkles=np.cos((z-ez-.023)*720.)*brow*.00023
                add(16,0,wrinkles*inner,.0045*brow*inner)
                add(17,0,wrinkles*(1-inner),.005*brow*(1-inner))
                add(18,-np.sign(x)*.0017*brow,wrinkles,-.0045*brow)
                add(19,0,-.002*cheek,.004*cheek)
    if mouth.any():
        mx,my,mz=np.median(np.column_stack((x,y,z))[mouth],axis=0)
        width=max(.012,float(np.percentile(abs(x[mouth]-mx),90)))
        dx=x-mx
        front=face*np.clip((my+.037-y)/.037,0,1)
        for j,sign in enumerate((1,-1)):
            corner=front*np.exp(-((dx-sign*width)/.018)**2-((z-mz)/.023)**2)
            add(22+j,sign*.004*corner,0,.0065*corner)
        corners=front*np.exp(-((abs(dx)-width)/.018)**2-((z-mz)/.023)**2)
        lips=front*np.exp(-(dx/max(width,.018))**4-((z-mz)/.018)**2)
        jaw=face*np.clip((mz+.005-z)/.021,0,1)*np.exp(-(dx/.064)**4-((z-mz+.019)/.052)**2)
        add(24,0,0,-.005*corners)
        add(25,-.18*dx*lips,-.006*lips)
        add(26,0,.004*jaw,-.014*jaw)
    # Resolve inverted winding at a sewn centreline: snap split near-coincident
    # endpoints toward their connected lining panel. Keep shared indices intact.
    stitch=np.zeros(n,'f')
    if seam:
        ids=np.array(seam,dtype=int)
        faces=np.vstack(adjacent)
        for j in ids[(abs(x[ids])<.00008) & (abs(x[ids])>.000001)]:
            connected=faces[(faces==j).any(1)]
            direction=np.sign(np.mean(x[connected]))
            if direction!=side[j]:stitch[j]=direction*.00004-x[j]
    add(8,stitch)
    # Shoulder ease: feather over the back of both sleeves, including a replacement top.
    back=fabric*np.exp(-((abs(x)-.143)/.075)**2-((z-shoulder+.11)/.094)**2)*np.clip((y-.008)/.047,0,1)
    add(9,.0031*back*side,.0028*back)
    # Co-moving modes use the same support on the skin and overlying garments.
    anchor=dict(settings)
    soft=np.exp(-((z-hip-.21)/.121)**2)*np.exp(-(x/.195)**4)
    soft*=np.clip((z-hip-.045)/.09,0,1)
    add(10,.0028*soft,0,.0014*soft)
    pin=anchor.get('pin',.58)
    skirt=layer*np.clip((hip+pin*.3-z)/.35,0,1)**2*np.clip((abs(x)-.08)/.10,0,1)
    add(11,.0032*skirt,.001*skirt)
    hair=types=='hair'
    tips=hair*np.clip((head+anchor.get('root',.115)-z)/.23,0,1)**1.6
    add(12,.013*tips,0,-.001*tips)
    add(13,0,.006*tips)
    # Regional offsets act along the local, deformed normals after the contact solve.
    region[~(hair|fabric)]=0
    path=DEST/(key+'.v9g')
    if not path.exists():
        import tempfile
        with tempfile.NamedTemporaryFile(dir=DEST,delete=False) as f:
            f.write(struct.pack('<4sII',b'VSG9',n,sum(len(a)for a in data)))
            region.tofile(f)
            for chunk in data:chunk.tofile(f)
        from pathlib import Path
        Path(f.name).replace(path)
    return dict(card=bool(eye.any() and np.ptp(z[eye])<.017),eyes=int(eye.sum()),bones=bool(eye_bones),mouth=int(mouth.sum()),hair=int((tips>.01).sum()),
                cloth=int((skirt>.01).sum()),soft=int((soft>.05).sum()),sewn=int((stitch!=0).sum()),
                pins=int((layer & (skirt==0)).sum()),anchors=int(info.get('patches',0)))


def look(p,cfg):
    return p.get('_look',(p['eyeYaw'],p['eyePitch'],cfg.get('convergence',1.25)))


def direct_gaze(scene,n,cast,config):
    p=scene[n]
    k=int(p.get('lookAt',0))-1
    if 0<=k<len(cast) and n!=cast[k]:
        target=scene[cast[k]]
        dx=target['x']-p['x']
        dy=target['y']-p['y']
        length=max(.1,math.hypot(dx,dy))
        yaw=(math.degrees(math.atan2(dx,-dy))-p['angle']-p['headYaw']-p['turn']+180)%360-180
        z=target.get('z',0.)-p.get('z',0.)+1.6*(target['size']-p['size'])+.31*(p['crouch']-target['crouch'])
        p['_look']=(max(-30,min(30,yaw)),max(-22,min(22,math.degrees(math.atan2(z,length))-p['headTilt'])),
                    min(5.,math.degrees(math.atan(.031/length))))


def face_values(info,cfg,p):
    values=np.zeros(4)
    native={}
    for k,name in mapping(info,cfg).items():
        amount=p.get(VISEMES[k],0.)
        if name in info['native']:native[name]=native.get(name,0.)+amount
        elif name!='-' and cfg['support']['mouth']:values+=np.asarray(MOUTH[k])*amount
    return np.clip(values,-1.,1.),native


class Dynamics:
    """Three damped modes per instance. Integrate in at most 1/120 s steps, reset on seek."""
    def __init__(self):
        self.states={}

    def values(self,n,p,config,t):
        motion=config['motion']
        driver=np.array([p['step']*.66+p['crouch']*.27+p['breath']*.2,
                         p['step']*.73+p['windX']*.35,p['headYaw']/45.+p['turn']/75.+p['step']*.4+p['windX']*.3,
                         p['headTilt']/28.+p['crouch']*.6+p['windY']*.3])
        key=(n,config['guides'])
        old=self.states.get(key)
        if old is None or t<old[0] or t-old[0]>.21:
            x=np.zeros(4)
            v=x.copy()
        else:
            time,last,x,v=old
            dt=t-time
            if dt>1.e-7:
                count=math.ceil(dt*120)
                step=dt/count
                k=np.array([12+18*p['recovery'],9+17*p['clothStiffness'],6+19*p['hairStiffness'],8+14*p['hairStiffness']])
                drag=np.array([p['damping'],p['friction'],p['hairDrag'],p['hairDrag']])+.35
                v-=np.clip(driver-last,-.5,.5)*k
                for _ in range(count):
                    v-=(k*k*x+2*k*drag*v)*step
                    x+=v*step
        self.states[key]=(t,driver,x,v)
        amps=np.array([motion['soft']*p['tissue'],motion['garment']*p['cloth'],*[motion['hair']*p['hairGain']]*2])
        return np.clip(x*amps,-1.,1.)


def channels(info,cfg,p):
    a=np.zeros(40,'<f4')
    a[:4]=face_values(info,cfg,p)[0]
    yaw,pitch,_=look(p,cfg)
    a[4:8]=pitch/22.,yaw/30.,pitch/22.,p['blink']
    if not cfg['switch']['eye']:a[4:8]=0.
    a[8:10]=1.,abs(p['step'])
    a[10:14]=p.get('_modes',[0.]*4)
    if p['collisions']:
        a[16:21]=np.array(cfg['zones'])-1.
        for event in cfg.get('corrections',[]):
            strength=max(0.,1.-abs(p.get('_cursor',0.)-event['time'])/event['radius'])
            a[16+event['zone']]+=strength*event['mm']
    a[22]=float(cfg['switch']['sss'] and cfg['switch']['skin'])
    a[23]=float(cfg['switch']['contact'])
    a[24]=float(cfg['switch']['fill'])
    a[25:29]=cfg.get('contact',[1.]*4)
    a[29:40]=face_actions(info,p,cfg)[0]
    if 'lowerjaw' in indices(info):a[39]=0.
    if '_cached' in p:
        groups,_,_,values=p['_cached']
        for key,start,stop in [('expression',0,8),('soft',10,11),('cloth',11,12),('hair',12,14),('cloth',16,21)]:
            if key in groups:a[start:stop]=values[start:stop]
        if 'expression' in groups:a[29:40]=values[29:40]
        if 'cloth' in groups:a[8:10]=values[8:10]
    return a
