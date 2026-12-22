"""Reusable motion clips. Store performer-local poses, expressions and relative placement."""
from tracks import EASING
from tracks import stamp, track_for, combine
from studio_model import bounded, POSE
from character import EXPRESSION, PAIRS, VISEMES, FACE_ACTIONS

MOTION = set(POSE+EXPRESSION+list(VISEMES.values())+list(FACE_ACTIONS)+['x','y','z','angle','smile','blink']) - {'lookAt'}
PAIRED = [('raiseL','raiseR'),('grip','gripL'),('wristL','wristR'),('footPin','leftFootPin'),
          ('follow','leftPin'),('au/43L','au/43R'),('au/12L','au/12R')] + [(a+k,b+k) for a,b in [('hand','left'),('foot','leftFoot')] for k in 'XYZ']
SWAP = {k:v for a,b in PAIRED for k,v in [(a,b),(b,a)]}
SWAP.update({k:v for k,v in PAIRS.items() if k in EXPRESSION})
FLIP = {'x','angle','turn','headYaw','eyeYaw','step','lift','wristR','wristL','handX','leftX','footX','leftFootX'}


from rig import RIG,opposite
for key in RIG:
    if key=='z':continue
    prefix,name=key.split('/')
    SWAP[key]=prefix+'/'+opposite(name)
    if prefix=='fk' and name[-1] in 'YZ' or prefix=='pole' and name[-1]=='X':FLIP.add(key)


def extract(doc, who):
    rows={}
    for at,frame in doc.data['keys'].items():
        data={k:v for k,v in frame.get(who,{}).items() if k in MOTION}
        if data:rows[at]=data
    if not rows:raise ValueError('当前角色没有动作关键帧')
    offset=min(map(float,rows))
    duration=max(map(float,rows))-offset
    if duration<.001:raise ValueError('请至少记录两个时间点')
    ordered=[(float(at),rows[at]) for at in sorted(rows,key=float)]
    origin={k:next((row[k] for _,row in ordered if k in row),0.)for k in ('x','y','z','angle')}
    curves={}
    for t,row in ordered:
        for k,v in list(row.items()):
            if k in origin:row[k]=v-origin[k]
            # A clip must never point at the other scene's chair or world anchor.
            if (k=='follow' or k.endswith('Pin')) and v>1:row[k]=0
            track=track_for(who,k)
            curves[track.split('.')[-1]]=doc.data['modes'].get(track,doc.data['modes'].get('all','smooth'))
    return dict(version=1, duration=round(duration,3), keys={stamp(t-offset):row for t,row in ordered},curves=curves)


def mirror(row):
    return {SWAP.get(k,k):(-v if k in FLIP else v) for k,v in row.items()}


def insert(doc, who, clip, start, speed=1., reverse=False, mirrored=False):
    if clip['version']!=1 or not .1<=speed<=8:raise ValueError('动作片段格式或速度不受支持')
    span=clip['duration']
    if not .001<=span<=600 or not 0<=start<=600-span/speed:raise ValueError('片段超出时间范围')
    stop=start+span/speed
    rows={}
    for raw,row in clip['keys'].items():
        t=float(raw)
        if not 0<=t<=span or not row or not row.keys()<=MOTION:raise ValueError('片段包含无效通道')
        row=mirror(row) if mirrored else dict(row)
        for k,v in row.items():
            bounded(k,v)
            if (k=='follow' or k.endswith('Pin')) and v not in (0,1):
                raise ValueError('不支持跨作品的约束引用')
        when=stamp(start+(span-t if reverse else t)/speed)
        rows.setdefault(when,{}).update(row)
    if len(rows)<2:raise ValueError('有效关键帧不足')
    channels=set().union(*(v.keys()for v in rows.values()))
    for k in channels & {'x','y','z','angle'}:
        origin=next(rows[t][k] for t in sorted(rows,key=float) if k in rows[t])
        for row in rows.values():
            if k in row:row[k]=doc.state[who][k]+row[k]-origin
    doc.checkpoint()
    keys=doc.data['keys']
    for t,f in list(keys.items()):
        if start<=float(t)<=stop and who in f:
            for k in channels:f[who].pop(k,None)
            if not f[who]:del f[who]
            if not f:del keys[t]
    for t,row in rows.items():combine(keys.setdefault(t,{}),{who:row})
    for suffix,mode in clip.get('curves',{}).items():
        if mode in EASING and suffix in ('placement','face','body','speech'):
            doc.data['modes'].setdefault(who+'.'+suffix,mode)
    doc.data['duration']=max(doc.data['duration'],round(stop,3))
    doc.invalidate()
    doc.evaluate(start)
