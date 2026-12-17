"""Measure secondary motion after stopping and repeat the action across camera cuts."""
import sys, time, math
from pathlib import Path
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import QA, Document, Runtime, atomic

out=QA/'verification'/('settle-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
s=Document().state
p=s['A']
p.update(hair=12,jumper=5,pants=3,shoes=1)
s['B']['visible']=0
s['view'].update(focus=1,x=0,z=1.5,pitch=0,distance=1.)
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
def sample(hz,cuts):
    rt.output_step=1./hz
    rt.reset+=1
    track=[]
    for n in range(2*hz+1):
        t=n/hz
        u=max(0.,math.sin(math.pi*t)) if t<1 else 0.
        p.update(crouch=.72*u,y=-.40*u,raiseL=u*.81,raiseR=u*.58,headYaw=30.*u)
        s['view']['distance']=5.7 if cuts and .4<t<1.3 else 1.
        rt.image+=1
        rt.send(s)
        rt.wait(1)
        m=rt.physics('A')
        assert m['reset']==(n==0)
        track.append(dict(t=t,**m))
    return track

try:
    rt.wait(160)
    rows={hz:sample(hz,True) for hz in (30,60,90)}
    reference=sample(60,False)
    fields=('soft_mm','cloth_mm','hair_mm')
    diff=max(abs(a[k]-b[k]) for a,b in zip(reference,rows[60]) for k in fields)
    settled={}
    for hz,data in rows.items():
        tail=[v for v in data if v['t']>=1.75]
        settled[hz]=dict(tail_range_mm={k:float(np.ptp([r[k] for r in tail])) for k in fields},
                         remaining_soft_mm=tail[-1]['soft_mm'],
                         max_contact_residual_mm=max(max(r[k] for k in ('cloth_after_mm','layer_after_mm','hair_after_mm')) for r in data),
                         samples=len(data))
    metrics=dict(camera_difference_mm=diff,settled=settled)
    atomic(out/'settling.json',metrics)
    atomic(out/'series.json',rows)
    print(metrics,flush=True)
    assert diff<.01
    assert all(max(v['tail_range_mm'].values())<.1 and v['remaining_soft_mm']<.01 and
               v['max_contact_residual_mm']<.5 for v in settled.values())
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(20)==0
print('PASS stopping, near and far camera cuts, fixed sample rates')
