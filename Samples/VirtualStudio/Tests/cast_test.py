"""Windows integration. Replay four independent clothed actors using the same output clock."""
import math
from pathlib import Path
import sys
import tempfile
import time
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
import speech, native_presets
from character import VISEMES, match_preset
from studio_model import Document, Runtime, QA, atomic
from scene_packs import preflight

out=QA/'verification'/('cast-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
folder=Path(sys.argv[1] if len(sys.argv)>1 else 'D:/BaiduNetdiskDownload/1.22.0.3')/'AddonPackages'
def component(pkg,key):
    records,missing=native_presets.read(next(folder.glob(pkg+'*.var')))
    assert not missing
    entry=next(v for v in records if v['id'].endswith(key))
    return match_preset(entry)[0]

d=Document()
for i,who in enumerate('ABCD'):
    p=d.state[who]
    p.update(visible=1,x=(i-1.5)*1.37,y=0,jumper=[5,6,4,1][i],pants=3,hair=[4,5,12,1][i],
             windX=.46 if i%2 else -.3,windY=.13,shoes=1)
    if who=='A':p.update(component('Jackaroo.SmartSuit','JaRSuitJacket.vaj'))
    if who=='B':p.update(component('NoStage3.Hair','Preset_Blonde.vap'))
    if who=='D':p.update(hairGain=0.,tissue=0.,cloth=0.)
    speech.insert(d,who,0,speech.timed([dict(start=.12+.20*i,end=.28+.20*i,value=('AA','M','UW','F')[i])]))
    for t,crouch,lift,yaw in [(0,0,0,0),(.55,.75,.58,28),(.9,.28,.9,-25),(1.4,0,0,0)]:
        p.update(crouch=crouch,raiseR=lift,raiseL=lift*.89,headYaw=yaw*(-1 if i%2 else 1))
        d.key(t,who+'.body')
d.state['view'].update(distance=5.4,z=1.,pitch=0)
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'assembled.vstudio'
    d.save(path)
    loaded=Document()
    loaded.load(path,check=preflight)
    assert loaded.data==d.data
    d=loaded
d.evaluate(0.)
s=d.state
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
runs=[]
try:
    rt.wait(175)
    for cycle in range(2):
        rows=[]
        rt.reset+=1
        for j in range(85):
            d.evaluate(j/60)
            rt.image+=1
            rt.send(s)
            rt.wait(2)
            m={who:rt.physics(who) for who in 'ABCD'}
            assert all(all(math.isfinite(v) for v in x.values()) for x in m.values())
            assert all(x['reset']==(j==0) for x in m.values())
            assert max(m['D'][k]for k in ('hair_mm','soft_mm','cloth_mm'))==0.
            if j in (12,24,36,48):
                expected='ABCD'[j//12-1]
                assert [a for a in 'ABCD' if any(s[a][v]>.5 for v in VISEMES.values())]==[expected]
            rows.append(m)
        runs.append(rows)
    fields=('hair_mm','soft_mm','cloth_mm','hair_after_mm','layer_after_mm','cloth_after_mm')
    diff=max(abs(a[who][k]-b[who][k]) for a,b in zip(*runs) for who in 'ABCD' for k in fields)
    peaks={who:{k:max(row[who][k] for row in runs[0]) for k in fields} for who in 'ABCD'}
    times=[sum(row[who]['solve_us'] for who in 'ABCD') for run in runs for row in run[1:]]
    results=dict(actors=4,samples=len(runs[0]),replays=len(runs),peaks=peaks,replay_max_diff_mm=diff,
                 solve_us=dict(zip(('median','p95','max'),np.percentile(times,[50,95,100]).tolist())))
    atomic(out/'cast.json',results)
    print(results,flush=True)
    assert diff<.01
    for who in 'ABC':
        assert min(peaks[who][key] for key in fields[:3])>0
        assert max(peaks[who][key] for key in fields[3:])<.5
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(20)==0
print('PASS two fixed-step replays, independent clothing, physics, articulation and disabled actor')
