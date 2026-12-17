"""Strip a garment to OBJ, transfer weights, then read its actual skinned DX11 positions."""
import json
import os
from pathlib import Path
import tempfile
import numpy as np
from studio_model import ROOT,LIBRARY,Document,Runtime,atomic
from rig_asset import unpack,fit_item
from live_pose import install
from scene_packs import preflight

out=Path(os.environ.get('VS8',ROOT/'solutions_cmake/virtualstudio-content8'))
report=Path(os.environ.get('VS8_REPORT',LIBRARY/'Reports/Desktop-v8'))
key=json.loads((out/'imports.json').read_text())['Studio']['id']
data=unpack(key)
part=next(m for m in data['parts'] if m['name']=='shirt')
mesh=part['streams']
# Blender OBJ importer is Y-up. Keep the measured clothing dimensions, but
# remove the skeleton, morphs, vertex groups and material dependencies.
file=out/'loose.obj'
with file.open('w',encoding='ascii') as f:
    f.write('o overshirt\n')
    xyz=mesh['xyz']
    np.savetxt(f,np.column_stack((xyz[:,0],xyz[:,2],-xyz[:,1])),fmt='v %.7f %.7f %.7f')
    np.savetxt(f,mesh['tri']+1,fmt='f %d %d %d')
info=fit_item(key,file,align='auto',margin=.006)
last=unpack(info['id'])['parts'][-1]
w=last['streams']['weights']
weight_sum=np.bincount(w[:,0].astype(int),w[:,2],minlength=len(xyz))
assert len(weight_sum)==len(xyz) and np.max(abs(weight_sum-1))<1.e-5
assert 'PBMWaistWidth' in {m[0] for m in last['morph']}
doc=Document()
s=doc.state
s['A']['visible']=s['B']['visible']=0
n=install(doc,info,'外部衣物验证')
s['view'].update(distance=3.65,pitch=1,z=1.05)
for p in info['parts']:
    if p['name']=='shirt':
        for i in p['slots']:s[n][f'mat/{i}/visible']=0
for i in info['parts'][-1]['slots']:
    for k,v in zip(('red','green','blue'),(.1,.31,.65)):s[n][f'mat/{i}/'+k]=v
preflight(doc.data)
rt=Runtime(s,test=True,fixed=True,skin_capture=True)
print(rt.log,rt.proc.pid,flush=True)
def snapshot(name):
    rt.image+=1
    rt.send(s)
    rt.wait(26,True)
    f=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(n)}.bin'
    p=np.fromfile(f,'<f4').reshape(-1,6)[:,:3]
    f.unlink()
    (report/f'obj_{name}.jpg').write_bytes(rt.capture_file().read_bytes())
    assert np.isfinite(p).all()
    return p

try:
    rt.wait(145,timeout=65)
    start=snapshot('before')
    s[n].update(width=.62,build=.28)
    shaped=snapshot('after')
    doc.save(report/'Transferred.vstudio')
    s[n]['raiseR']=.88
    reach=snapshot('raised')
    def change(name,a,b):
        part=next(p for p in info['parts'] if p['name']==name)
        idx=slice(part['start'],part['start']+part['count'])
        return np.linalg.norm(a[idx]-b[idx],axis=1)*1000.
    result=dict(vertices=len(xyz),influences=len(w),joints=len(np.unique(w[:,1])),
        max_weight_error=float(abs(weight_sum-1).max()),source_shapes=[m[0] for m in last['morph']])
    for part in ('body',last['name']):
        diff=change(part,start,shaped)
        result[part]=dict(shape_max_mm=round(float(diff.max()),3),affected=int(sum(diff>1.)),
                          raised_max_mm=round(float(change(part,shaped,reach).max()),3))
        assert result[part]['affected']>1000 and result[part]['raised_max_mm']>400
    print('PASS',result,flush=True)
    atomic(report/'transfer.json',result)
finally:
    rt.send(s,quit=True)
    print('exit',rt.proc.wait(20))
