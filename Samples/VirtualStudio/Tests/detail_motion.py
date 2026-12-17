"""Windows DX11. Probe fixed clock repeatability and convergence of the full mesh jobs."""
from pathlib import Path
import time,sys,math,numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,QA,Runtime,atomic
out=QA/'verification'/('dense-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
s=Document().state
p=s['A']
p.update(x=0,kit=3,form=0,hair=6,solid=1,triangles=1,strands=1)
s['B']['visible']=0
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
def step():
    previous=rt.mesh_stats('A')['body']['seq']
    rt.image+=1
    rt.send(s)
    rt.wait(3,timeout=40)
    # A render tick is not the worker fence. Never attribute a stale
    # telemetry row to the next pose or silently accept a skipped sample.
    for attempt in range(40):
        v=rt.mesh_stats('A')
        a={k:v[k] for k in ('body','top','hair')}
        if all(row['seq']==previous+1 for row in a.values()):break
        rt.wait(1)
    else:raise AssertionError((previous,a))
    assert all(r['finite']==1 and r['inverted']==0 and r['elements']>0 for r in a.values())
    assert len(set(r['seq'] for r in a.values()))==1
    return a
def replay(hz):
    rt.output_step=1/hz
    rt.reset+=1
    rows=[]
    for j in range(hz*2+1):
        t=j/hz
        u=math.sin(math.pi*t)**2 if t<1 else 0.
        p.update(y=-.33*u,crouch=.75*u,raiseL=.87*u,raiseR=.53*u,headYaw=35*u,
                 lean=6*u,windX=.36*u,windY=.54*u)
        rows.append(step())
    atomic(out/f'replay-{int(rows[0]["top"]["seq"])}.json',rows)
    totals={k:sum(r[k]['steps']for r in rows[1:]) for k in rows[0]}
    assert all(n==240 for n in totals.values()),(hz,totals)
    return rows
try:
    rt.wait(180)
    rows={}
    for tag,hz in [('30',30),('60',60),('90',90),('repeat',60)]:
        rows[tag]=replay(hz)
        atomic(out/'samples.json',rows)
        print(tag,len(rows[tag]),flush=True)
    error=max(abs(a[k][metric]-b[k][metric]) for a,b in zip(rows['60'],rows['repeat'])
              for k in a for metric in ('peak','before','after','written'))
    metrics={'max_repeat_error':error,'rates':{}}
    for key in ('30','60','90'):
        runs=rows[key]
        metrics['rates'][key]={label:dict(peak=max(r[label]['peak']for r in runs),
            residual=max(r[label]['after']for r in runs),tail_range_mm=float(np.ptp([r[label]['peak']for r in runs[-int(key)//4:]])),
            median_us=float(np.median([r[label]['us'] for r in runs[1:]])))for label in runs[0]}
    atomic(out/'results.json',metrics)
    print(metrics,flush=True)
    assert error<.01,error
    for report in metrics['rates'].values():
        assert report['body']['tail_range_mm']<.05 and report['body']['residual']<5.
        assert report['hair']['residual']<1.
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(25)==0
print('PASS deterministic pose replay at 30/60/90 Hz')
