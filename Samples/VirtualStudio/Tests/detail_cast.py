"""Exercise all four post-skin owners and toggle three slots on a single actor."""
from pathlib import Path
import math,sys,time
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,Runtime,QA,atomic

out=QA/'verification'/('owners-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
s=Document().state
s['view'].update(x=0,z=1.1,distance=5.3,pitch=1)
for i,who in enumerate('ABCD'):
    s[who].update(x=(i-1.5)*.93,y=0,visible=1,kit=(3,3,11,17)[i],form=0,
                  hair=(5,5,6,14)[i],windX=(i-1.5)*.43,solid=1,triangles=1,strands=1)
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
rows=[]
delays=[]
def sample():
    rt.image+=1
    rt.send(s)
    first=rt.wait(6)['frames']
    # A newly requested skin can finish streaming after the command was acknowledged.
    # Keep the same fixed output frame and require all active owners to publish it.
    deadline=time.monotonic()+5
    while True:
        stats={a:rt.mesh_stats(a) for a in 'ABCD'}
        pending=[]
        for a,slots in stats.items():
            flags=s[a]
            if not flags['visible']:continue
            active=[k for k,flag in (('body','solid'),('top','triangles'),('pants','triangles'),('hair','strands'))
                    if flags[flag] and (k!='pants' or not flags['kit']) and (k!='hair' or flags['hair'])]
            if not active:continue
            for key in active:
                assert slots[key]['finite']==1 and not slots[key]['inverted'],(a,key,slots[key])
            last=max((v['seq'] for v in rows[-1][a].values()),default=0) if rows else 0
            stamps={(slots[k]['seq'],slots[k]['epoch']) for k in active}
            if len(stamps)!=1 or min(n for n,_ in stamps)<=last:pending.append((a,stamps))
        if not pending:break
        if time.monotonic()>deadline:raise AssertionError(('pending detail slots',j,pending))
        rt.wait(1,timeout=5)
    delays.append(rt.status()['frames']-first)
    atomic(out/'stream-wait-frames.json',delays)
    for a,slots in stats.items():
        flags=s[a]
        ids=[]
        for key,flag in [('body','solid'),('top','triangles'),('hair','strands'),('pants','triangles')]:
            slot=slots[key]
            on=flags['visible'] and flags[flag] and (key!='pants' or not flags['kit'])
            if not on:
                assert slot['kind']==0,(a,key,slot)
                continue
            assert slot['elements']>0 and slot['finite']==1 and not slot['inverted'],(a,key,slot)
            ids.append(slot['seq'])
        if ids:assert min(ids)>0 and min(ids)==max(ids),(a,ids)
    rows.append(stats)
    atomic(out/'actors.json',rows)
try:
    rt.wait(148,timeout=65)
    for j in range(16):
        if j==4:s['C']['visible']=0
        if j==6:s['B'].update(solid=0,triangles=0,strands=0)
        if j==8:s['C'].update(visible=1,hair=5,kit=2)
        if j==10:s['B'].update(solid=1,triangles=1,strands=1,hair=12,kit=0,jumper=5,pants=3)
        if j==12:s['D'].update(strands=0)
        if j==14:s['D'].update(strands=1,hair=12)
        s['A'].update(raiseL=.4-.4*math.cos(2*math.pi*j/16),crouch=.4*math.sin(math.pi*j/16))
        sample()
    assert max(abs(r['A']['body']['peak']-r['B']['body']['peak']) for r in rows[:6])>.01
    for slot in ('top','hair','body'):
        assert len({r['A'][slot]['epoch'] for r in rows})==1
        assert len({r['B'][slot]['epoch'] for r in rows if r['B'][slot]['epoch']})==2
    print('PASS hidden actor and slot reset, shared meshes, different inputs, switching to separate trousers',flush=True)
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(25)==0
print('PASS DX11 four actor detail isolation')
