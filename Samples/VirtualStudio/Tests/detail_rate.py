"""Win64 interactive throughput from studio update ticks and a monotonic timer, not display FPS."""
import math,time,sys,statistics
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
import studio_model as studio
prev='--before' in sys.argv
out=studio.QA/'verification'/('ticks-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
if prev:
    base=studio.ROOT/'solutions_cmake/virtualstudio-content5'
    studio.QA=base/'previous'
    studio.BIN=base/'previous-bin'
s=studio.Document().state
s['B']['visible']=0
p=s['A']
p.update(jumper=5,pants=3,x=0,hair=12,solid=1,triangles=1,strands=1)
s['view'].update(x=0,z=1.06,distance=2.94,pitch=1)
rt=studio.Runtime(s,test=True,fixed=True)
print(rt.log,rt.proc.pid,flush=True)
def run(seconds):
    start=time.perf_counter()
    first=rt.status()['frames']
    observed={}
    while True:
        t=time.perf_counter()-start
        if t>=seconds:break
        w=math.sin(math.pi*t)**2
        p.update(y=-.32*w,crouch=.8*w,raiseL=.92*w,raiseR=.76*w,step=.3*math.sin(math.tau*t),
                 lean=7*w,headYaw=-28*w,windX=.32,windY=.2)
        rt.send(s)
        time.sleep(.008)
        st=rt.status()
        assert not st['error'] and rt.proc.poll() is None
        snap=rt.mesh_stats('A')
        observed[snap['top']['seq']]=snap
    last=rt.status()['frames']
    assert last>first and len(observed)>1 and all(row['top']['elements'] for row in observed.values())
    assert all(not r['body']['inverted'] and all(x['finite']==1 for x in r.values()) for r in observed.values())
    stats={slot:{'median_us':statistics.median(row[slot]['us'] for row in observed.values()),
                 'max_after':max(row[slot]['after'] for row in observed.values()),
                 'max_offset':max(row[slot]['peak'] for row in observed.values())}
            for slot in ('body','top','hair','pants')}
    return dict(ticks=last-first,seconds=t,ticks_per_sec=(last-first)/t,postskin_samples=len(observed),slots=stats,
                top_faces=snap['top']['elements'],strands=snap['hair']['elements'],tets=snap['body']['elements'])
try:
    rt.wait(112,timeout=240)
    report={}
    for name,kit in [('suit',0),('trim',11),('layers',5),('jacket',2),('urban',17)]:
        p['kit']=kit
        rt.reset+=1
        rt.send(s)
        rt.wait(26,timeout=95)
        run(1.)
        windows=[run(2.)for _ in range(3)]
        report[name]={'median':statistics.median(r['ticks_per_sec']for r in windows),'windows':windows}
        studio.atomic(out/'throughput.json',report)
        print(name,round(report[name]['median'],2),windows[-1]['strands'],windows[-1]['tets'],flush=True)
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(110)==0
print('PASS interactive update rate')
