"""End-to-end LOD0 worker measurements on the Windows desktop renderer."""
from pathlib import Path
import math,sys,time,copy,json,tempfile
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,Runtime,QA,atomic
from character import match_preset,CHOICES,ASSETS
from resources import verify,actor_files
from native_catalogue import FORMS
from scene_packs import preflight
from morph_sample import read_targets
out=QA/'verification'/('detail-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
doc=Document()
s=doc.state
s['B']['visible']=0
p=s['A']
p.update(x=0,jumper=5,pants=3,hair=4,solid=1,triangles=1,strands=1)
s['view'].update(x=0,z=1.06,distance=2.94,pitch=1)
catalog=json.loads((QA/'catalogue.json').read_text(encoding='utf-8'))
matched=[]
for row in catalog['presets']:
    fields,skipped,limited=match_preset(row)
    if row['kind']=='Appearance' or not ('form' in fields or 'kit' in fields):continue
    subject=dict(p,kit=0,form=0)
    subject.update(fields)
    verify(actor_files(subject))
    matched.append(dict(id=row['id'],kit=subject['kit'],form=subject['form'],skipped=skipped))
assert len(matched)==68
assert {row['kit'] for row in matched}==set(range(29))
assert {row['form'] for row in matched}==set(range(38))-{9}
targets=read_targets(ASSETS/'vs_body.skin')
assert all(targets['StudioForm%02d'%n]for n in range(1,38))
with tempfile.TemporaryDirectory() as tmp:
    test=Document()
    test.data['duration']=9
    for j,r in enumerate(matched):
        test.state['A']=dict(p,kit=r['kit'],form=r['form'])
        test.key(j*.125,'all')
    dfile=Path(tmp)/'reopen.vstudio'
    test.save(dfile)
    after=Document()
    after.load(dfile,check=preflight)
    for j,r in enumerate(matched):
        after.evaluate(j*.125)
        assert all(after.state['A'][k]==r[k] for k in ('kit','form'))
atomic(out/'compatibility.json',matched)
print('PASS original field checks and save/reopen',len(matched),flush=True)
if '--offline' in sys.argv:sys.exit(0)
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
def sample(label=None):
    rt.image+=1
    rt.send(s)
    rt.wait(26 if label else 4,shot=bool(label),timeout=65)
    stats=rt.mesh_stats('A')
    # Attachments finish streaming independently. Require a consistent epoch across workers.
    for attempt in range(80):
        states=[v for k,v in stats.items() if p[{'top':'triangles','body':'solid','pants':'triangles','hair':'strands'}[k]] and not (k=='pants' and p['kit'])]
        if not states or min(v['seq'] for v in states)>0 and len(set(v['seq'] for v in states))==1:break
        rt.wait(2)
        stats=rt.mesh_stats('A')
    else:raise AssertionError(('stalled post-skin job',stats))
    if label:(out/(label+'.jpg')).write_bytes(rt.capture_file().read_bytes())
    for key,bit in [('body','solid'),('top','triangles'),('pants','triangles'),('hair','strands')]:
        v=stats[key]
        active=bool(p[bit]) and not(key=='pants' and p['kit'])
        assert all(math.isfinite(x) for x in v.values())
        if active:assert v['finite']>0 and not v['inverted'] and v['elements']>0,(key,v)
        else:assert not v['kind'],(key,v)
    return stats
try:
    rt.wait(175)
    grouped=[]
    meta={row['mesh']:row for row in json.loads((ASSETS/'detail.json').read_text())}
    if '--motion' not in sys.argv:
        for i,case in enumerate(matched):
            p.update(form=case['form'],kit=case['kit'],hair=(i%15)+1)
            snap=sample('entry%02d'%i if case['kit'] in (2,3,10,11,17) or case['form'] in (2,5) else None)
            if case['kit']:
                item=meta['outfit%02d'%case['kit']]
                assert item['active_faces']==snap['top']['elements'],(case,item,snap)
            assert meta['fiber%02d'%p['hair']]['strands']==snap['hair']['elements']
            grouped.append(dict(id=case['id'],kit=case['kit'],form=case['form'],pose=snap))
            print('index',i,p['kit'],p['form'],snap['top']['elements'],snap['hair']['elements'],flush=True)
            atomic(out/'loaded.json',grouped)
        assert len({x['pose']['hair']['vertices'] for x in grouped})>1
        p.update(solid=0,strands=0,triangles=0,kit=0,form=0,hair=3)
        sample()
        p.update(solid=1,strands=1,triangles=1,kit=0,form=0,hair=12)
    else:p['hair']=12
    transitions=[]
    n=12 if '--quick' in sys.argv else 36
    for case in ('idle','walk','reach','crouch'):
        rt.reset+=1
        for i in range(n+1):
            t=i/n
            u=.5-.5*math.cos(math.tau*t)
            p.update(step=math.sin(math.tau*t) if case=='walk' else 0,
                     lift=math.cos(math.tau*t) if case=='walk' else 0,
                     y=-.35*t if case=='walk' else 0,
                     raiseL=u*.9 if case=='reach' else 0,
                     raiseR=u*.85 if case=='reach' else 0,
                     headYaw=31*u if case=='reach' else 0,
                     crouch=.85*u if case=='crouch' else 0,windX=.25,windY=.1)
            snap=sample(case if i==n//2 else None)
            if i==n//2:
                rt.wait(6)
                assert snap==rt.mesh_stats('A')
            if i:transitions.append(dict(case=case,frame=i,state=snap))
        atomic(out/'motion.json',transitions)
        print('motion',case,flush=True)
    report={}
    for key in transitions[0]['state']:
        rows=[x['state'][key]for x in transitions]
        report[key]={k:dict(zip(('median','p95','peak'),np.percentile([v[k]for v in rows],[50,95,100]).tolist()))
                     for k in ('vertices','elements','us','contacts','pairs','before','after','peak','written','inverted')}
    atomic(out/'peaks.json',report)
    assert all(v['written']['peak']>0 for v in report.values())
    assert report['body']['inverted']['peak']==0
    assert report['hair']['peak']['peak']<450
    p.update(solid=0,triangles=0,strands=0)
    sample('disabled')
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(25)==0
print('PASS per-element job outputs, finite state, held pose and return to baseline')
