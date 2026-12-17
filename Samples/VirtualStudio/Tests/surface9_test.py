"""Four import variants in DX11, pose-dependent handedness, missing texture and per-instance repair."""
from capture9 import LAB,REPORT,Document,Runtime,load_asset,install,preflight,atomic
from portrait import configure,DEST
from live_pose import packet
from copy import deepcopy
import json
import shutil

rows=json.loads((LAB/'formats.json').read_text())
out=REPORT/'formats'
out.mkdir(exist_ok=True,parents=True)
d=Document()
s=d.state
s['A']['visible']=s['B']['visible']=0
who=[install(d,load_asset(r['key']),ext) for ext,r in rows.items()]
for n in who:configure(d,n)
s['view'].update(distance=2.9,z=1.02)
for n in who:s[n]['visible']=0
a,b=who[-2:]
m=load_asset(d.nodes[a]['skeleton'])['materials']
slot=next(i for i,v in enumerate(m) if v['name']=='shirt')
# Private test-only copy of this channel with unique pixels.
from PIL import Image
tmp=LAB/'patch9.png'
Image.new('RGB',(11,9),(129,127,255)).save(tmp)
replace=dict(maps={'normal':dict(file=str(tmp),channel='RGB',space='Non-Color')})
other=deepcopy(d.nodes[b])
s[a]['raiseR']=.66
before=packet(d.nodes[a]['skeleton'],s[a],{})
pr=configure(d,a,True,slot,replace)
name=pr['slots'][m[slot]['identity']]['maps']['normal']['file']
file=DEST/name
preflight(d.data)
saved=file.read_bytes()
try:
    file.unlink()
    try:preflight(d.data)
    except ValueError as ex:assert name in str(ex)
    else:raise AssertionError('accepted missing texture')
    configure(d,a,True,slot,dict(**replace,role='denim'))
    preflight(d.data)
    assert file.read_bytes()==saved
finally:
    if not file.exists():file.write_bytes(saved)
assert d.nodes[b]==other and before==packet(d.nodes[a]['skeleton'],s[a],{})
rt=Runtime(s,test=True,fixed=True)
try:
    print(rt.log,flush=True)
    rt.wait(170,timeout=95)
    for n,(ext,r) in zip(who,rows.items()):
        for t in who:s[t]['visible']=int(t==n)
        for pose in [0,1]:
            s[n].update(raiseR=.85*pose,turn=20.*pose,headYaw=12.*pose,step=.48*pose)
            rt.image+=1
            rt.send(s)
            rt.wait(25,True,timeout=80)
            shutil.copyfile(rt.capture_file(),out/(ext+str(pose)+'.jpg'))
            stat=rt.mesh_stats(n)['top']
            result={k:stat[k] for k in ['inverted','contacts','pairs','peak']}
            r['frame'+str(pose)]=result
            print(ext,result,flush=True)
            assert result['inverted']>1 and result['pairs']>0 and result['peak']<.01
    atomic(out/'formats.json',rows)
finally:
    if rt.proc.poll() is None:rt.send(s,quit=True)
    print('exit',rt.proc.wait(20))
