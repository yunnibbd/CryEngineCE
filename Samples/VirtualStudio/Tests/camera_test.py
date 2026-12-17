"""Combined movement, authored expressions and a subject-relative camera."""
import json,math,sys,time
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,Runtime,QA,atomic,camera_view
from manipulators import pin,target,mirror_pose,transform

out=QA/'verification'/('follow-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
d=Document()
p=d.state['A']
p.update(x=-.4,y=.2,angle=45,size=1.12)
for index,local in enumerate([(-.28,-.1,1.12),(.31,-.1,1.19),(-.11,.02,.08),(.12,.08,.08)]):
    pin(p,index,transform(p,local,True),index%2==0)
before=p.copy()
p.update(mirror_pose(p))
assert p['leftPin']==2 and p['follow']==1
assert math.dist(transform(p,target(p,1),False),(.28,-.1,1.12))<.0001
p.update(mirror_pose(p))
assert all(math.isclose(p[k],v,abs_tol=1e-6)for k,v in before.items())
d=Document()
s=d.state
s['view'].update(focus=1,x=0,y=0,z=1.6,pitch=0,distance=1.15)
d.key(0,'camera')
for motion in ('walk','blink','breath','nod','shake'):
    d.movement(motion,'A')
d.evaluate(.82)
assert s['A']['blink']==1 and s['A']['breath']>.6
assert abs(s['A']['headYaw'])>5 and abs(s['A']['headTilt'])>4
assert abs(s['A']['y']+.55*.82)<.004
saved=out/'follow.vstudio'
d.save(saved)
d=Document()
d.load(saved)
d.evaluate(0)
s=d.state
rt=Runtime(s,test=True,fixed=True)
print(rt.log,rt.proc.pid,flush=True)
results=[]
def capture():
    rt.send(s)
    rt.wait(40)
    rt.image+=1
    rt.send(s)
    rt.wait(26,shot=True)
    with Image.open(rt.capture_file()) as im:
        return np.asarray(im,dtype=float)
try:
    rt.wait(180)
    for t in (0,.82,1.,2.,.82,0):
        d.evaluate(t)
        v=camera_view(s)
        assert s['view']['focus']==1
        rt.send(s)
        rt.wait(20)
        head=rt.joints('A')[2]
        offset=[head[i]-v[k] for i,k in enumerate('xyz')]
        results.append(dict(time=t,head=head,offset=offset,blink=s['A']['blink']))
    assert math.dist(results[0]['head'],results[3]['head'])>1.
    assert math.dist(results[0]['offset'],results[3]['offset'])<.0001
    assert math.dist(results[1]['head'],results[4]['head'])<.0001
    d.evaluate(1)
    tracked=capture()
    s['view']=camera_view(s)
    detached=capture()
    delta=float(np.abs(tracked-detached).mean())
    print('detach RGB MAE',delta,'head displacement',math.dist(results[0]['head'],results[3]['head']),flush=True)
    atomic(out/'results.json',dict(detach_mae=delta,steps=results))
    assert delta<.25
finally:
    rt.send(s,quit=True)
    print('exit',rt.proc.wait(20))
print('PASS rotated mirror, walk, blink, breathing, nod, head turn, follow, release, reverse and reopen')
