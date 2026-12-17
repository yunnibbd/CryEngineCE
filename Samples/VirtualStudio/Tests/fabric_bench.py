"""Fixed-input benchmark. One capture step per submitted pose, no presentation or GUI."""
from pathlib import Path
import math,sys,time,statistics
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
import os,studio_model
from studio_model import Document,Runtime,QA,atomic
if '--audit' in sys.argv:
    studio_model.BIN=Path(os.environ['VS_HOME'])/'record-bin'
    assert Path(os.environ['VS_BENCH_RECORD']).is_dir()
out=QA/'verification'/('fabric-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
s=Document().state
s['B']['visible']=0
s['view'].update(z=1.06,distance=2.94,x=0,pitch=1)
p=s['A']
p.update(x=0,hair=12,jumper=5,pants=3,triangles=1,solid=1,strands=1)
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
allrows={}
results={}
try:
    rt.wait(140,timeout=55)
    for name,k in [('suit',0),('jacket',2),('trim',11),('layers',5),('urban',17)]:
        p['kit']=k
        rt.reset+=1
        frames=[]
        for i in range(37):
            t=i/36
            w=math.sin(math.pi*t)**2
            p.update(y=-.32*t,crouch=.8*w,raiseL=.92*w,raiseR=.76*w,step=.3*math.sin(math.tau*t),
                     lean=7*w,headYaw=-28*w,windX=.32,windY=.2)
            if '--alternate' in sys.argv:
                # Different motions from the fitting pass. Asymmetric reaching
                # plus side travel, a staggered step and a reversal of the wind.
                p.update(y=.12*math.sin(math.tau*t),x=.28*w,crouch=.49*w*w,raiseL=.22*w,
                         raiseR=.5-.5*math.cos(2*math.tau*t),step=-.63*math.sin(math.tau*t),
                         lift=.61*math.cos(math.tau*t),lean=-5*w,headYaw=24*w,
                         windX=-.37,windY=.4*math.sin(math.tau*t))
            rt.image+=1
            rt.send(s)
            rt.wait(13 if not i else 3,timeout=55)
            sample=rt.mesh_stats('A')
            active=['body','top','hair']+([] if k else ['pants'])
            assert len({sample[q]['seq']for q in active})==1,sample
            assert all(sample[q]['elements'] and sample[q]['finite']==1 and not sample[q]['inverted'] for q in active)
            if '--audit' in sys.argv:
                counters=rt.counters('A')
                assert all(counters[q]['backend']==1 for q in active),counters
                sample['compute']=counters
            if i:
                assert all(sample[q]['steps']==2 for q in active)
                frames.append(sample)
        allrows[name]=frames
        atomic(out/'samples.json',allrows)
        def metrics(slot):
            rows=[r[slot] for r in frames]
            return dict(count=rows[0]['elements'],median_ms=statistics.median(x['us'] for x in rows)/1000,
                p95_ms=sorted(x['us'] for x in rows)[math.ceil(.95*len(rows))-1]/1000,
                median_residual=statistics.median(x['after']for x in rows),
                max_residual=max(x['after']for x in rows),max_motion=max(x['peak']for x in rows))
        results[name]={q:metrics(q)for q in active}
        print(name,results[name]['top'],flush=True)
        atomic(out/'bench.json',results)
finally:
    rt.send(s,quit=True)
    if rt.proc.wait(25):raise RuntimeError('Shutdown error')
print('PASS fixed input fabric benchmark')
