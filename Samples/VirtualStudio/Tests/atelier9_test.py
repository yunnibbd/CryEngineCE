"""Render the independent gallery set with a fixed camera, then package its actual deformation buffers for the path tracer."""
from capture9 import scene9,Runtime,REPORT,LAB,shutil,os,Path
import tempfile
from rig_asset import load_asset

os.environ['VS9_SET']='atelier'
d,cast,ids=scene9('on')
s=d.state
s['view'].update(cove=0,distance=4.15,z=1.,pitch=3.,yaw=0.)
for i,v in enumerate([(-1.42,-1.67,2.66,4.15,1.,.882,.765),
                      (1.85,-1.37,1.97,2.43,.755,.885,1.),
                      (1.45,1.03,2.39,4.52,1.,.805,.57),
                      (.0,-1.84,1.85,.82,1.,.95,.93)]):
    s[str(i)].update(zip(['x','y','z','level','red','green','blue'],v))
    s[str(i)]['enabled']=1
target=REPORT/'Atelier'
target.mkdir(exist_ok=True)
d.save(target/'Ensemble.vstudio')
rt=Runtime(s,test=True,fixed=True,skin_capture=True)
print(rt.proc.pid,rt.log,flush=True)
try:
    rt.wait(210,timeout=110)
    for n in [None,*cast]:
        if n:
            for other in cast:s[other]['visible']=int(n==other)
            info=load_asset(d.nodes[n]['skeleton'])
            s[n].update(x=0.,y=0.,angle=0.)
            s['view'].update(distance=.78,z=info['bones'][info['mapping']['head']]['pivot'][2]+.012,pitch=1.,yaw=0.)
        label=d.nodes[n]['name'] if n else 'Ensemble'
        rt.image+=1
        rt.send(s)
        rt.wait(32,True,timeout=70)
        shutil.copy2(rt.capture_file(),target/(label+'.jpg'))
        if n:d.save(target/(label+'.vstudio'))
        for actor in cast:
            if s[actor]['visible']:
                path=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(actor)}.bin'
                shutil.copyfile(path,LAB/(label+'-'+actor+'.bin'))
                path.unlink()
        print(label,rt.status()['frames'],flush=True)
finally:
    if rt.proc.poll() is None:rt.send(s,quit=True)
    print('exit',rt.proc.wait(25))
