"""Private Win64 checks of released second-bank meshes, image response, material profiles and old saves."""
import itertools,json,math,sys,time
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,Runtime,QA,atomic
from character import match_preset,ASSETS
from morph_sample import read_targets
from mesh_detail import positions
from native_presets import read
out=QA/'verification'/('profiles-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
folder=Path('D:/BaiduNetdiskDownload/1.22.0.3/AddonPackages')
entries,missing=read(next(folder.glob('*PresetsPack.*var')))
assert not missing
ids={}
for row in entries:
    if row['kind']=='Morphs' and row['name'].startswith('Futa_'):
        ids[row['name']]=match_preset(row)[0]['form']
assert set(ids.values())=={10,11,12}
delta={}
for file in ('vs_body','vs_liner','vs_blazer','vs_suitpants','outfit11','fiber06'):
    src=ASSETS/(file+'.skin')
    verts=positions(src.read_bytes())
    data=read_targets(src)
    poses={}
    for i in ids.values():
        target=data['StudioForm%02d'%i]
        vec=np.zeros_like(verts)
        vec[list(target)]=list(target.values())
        assert np.all(np.isfinite(vec))
        poses[i]=vec
    areas={'full':np.arange(len(verts))}
    if file in ('vs_body','vs_liner'):
        areas={'face':(verts[:,2]>1.56)&(verts[:,1]<-.01),'torso':(verts[:,2]>1.)&(verts[:,2]<1.48)&(abs(verts[:,0])<.18)}
    delta[file]={}
    for a,b in itertools.combinations(poses,2):
        gap=np.linalg.norm(poses[a]-poses[b],axis=1)*1000.
        delta[file][f'{a}-{b}']={area:float(np.mean(gap[ix]))for area,ix in areas.items()}
        assert min(delta[file][f'{a}-{b}'].values())>.05
atomic(out/'differences-mm.json',delta)
print('PASS actual vertex differences',delta['vs_body'],flush=True)
s=Document().state
s['B']['visible']=0
p=s['A']
p.update(x=0,y=0,jumper=5,pants=3,hair=6,solid=1,triangles=0,strands=1)
s['view'].update(x=0,z=1.62,distance=.72,pitch=0)
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
def photo(form):
    p['form']=form
    rt.reset+=1
    rt.image+=1
    rt.send(s)
    rt.wait(42,shot=True)
    with Image.open(rt.capture_file())as f:
        return np.array(f,dtype=np.float32)[210:410,530:745]
try:
    rt.wait(172,timeout=55)
    visual={}
    for mode in (0,1):
        p.update(solid=mode,strands=mode)
        photos={k:photo(k) for k in (9,10,11,12)}
        repeat=photo(10)
        noise=float(np.mean(np.abs(photos[10]-repeat)))
        maes={f'{a}-{b}':float(np.mean(np.abs(photos[a]-photos[b])))for a,b in itertools.combinations(photos,2)}
        visual[str(mode)]={'repeat_mae':noise,'face_mae_8bit':maes}
        atomic(out/'face.json',visual)
        print('render',mode,visual[str(mode)],flush=True)
        assert min(maes.values())>max(.3,noise+.05),visual
    s['view'].update(z=1.,distance=3.25)
    p.update(form=0,strands=0)
    reports={}
    for mode in [0,1,2,3]:
        p.update(material=mode)
        rt.reset+=1
        samples=[]
        for j in range(61):
            w=math.sin(math.pi*min(1,j/36))**2
            p.update(crouch=.82*w,y=.36*w,raiseL=.73*w,raiseR=.67*w,lean=6*w)
            rt.image+=1
            rt.send(s)
            rt.wait(5 if j==0 else 3)
            row=rt.mesh_stats('A')['body']
            assert row['finite']==1 and row['inverted']==0 and row['elements']>=9000 and row['after']<5.,row
            if j:samples.append(row)
        assert sum(x['steps'] for x in samples)==120
        atomic(out/f'mode-{mode}.json',samples)
        reports[mode]=dict(elements=samples[0]['elements'],median_us=float(np.median([x['us']for x in samples])),
            peak_mm=max(r['peak']for r in samples),max_cell_error_percent=max(r['after']for r in samples),
            last_mm=samples[-1]['peak'],inverted=sum(r['inverted']for r in samples))
        print(mode,reports[mode],flush=True)
    atomic(out/'materials.json',reports)
    assert reports[1]['peak_mm']>reports[2]['peak_mm']
    assert reports[0]['max_cell_error_percent']<reports[3]['max_cell_error_percent']
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(25)==0
print('PASS material profiles and rendered form differences')
