"""Render observations and facial resets with the real skin stream, including missing morph cases."""
from capture9 import (REPORT,Runtime,Document,Path,scene9,preflight,atomic,NAMES,load_asset)
from character import VISEMES
from portrait import configure
import numpy as np
import tempfile
import shutil

out=REPORT/'expressions'
out.mkdir(exist_ok=True,parents=True)
d,cast,ids=scene9('on')
s=d.state
s['view'].update(distance=.69,yaw=0,x=0,y=0)
for n in cast:s[n]['visible']=0
rt=Runtime(s,test=True,fixed=True,skin_capture=True)
summary={}
print(rt.log,rt.proc.pid,flush=True)
try:
    rt.wait(175,timeout=100)
    for n,label in zip(cast,NAMES):
        p=s[n]
        info=load_asset(d.nodes[n]['skeleton'])
        eye_height=info['bones'][info['mapping']['head']]['pivot'][2]
        s['view']['z']=eye_height+.015
        for k in cast:s[k]['visible']=int(n==k)
        p.update(x=0.,y=0.)
        initial=p.copy()
        def read(tag):
            rt.image+=1
            rt.send(s)
            rt.wait(23,True,timeout=70)
            path=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(n)}.bin'
            raw=np.fromfile(path,'<f4').reshape(-1,6)[:,:3]
            assert np.isfinite(raw).all()
            path.unlink()
            shutil.copyfile(rt.capture_file(),out/(label+'-'+tag+'.jpg'))
            return raw
        rest=read('base')
        region=rest[:,2]>eye_height-.078
        def measure(tag):
            v=read(tag)
            gap=np.linalg.norm((v-rest)[region],axis=1)
            return round(float(1000*np.max(gap)),5)
        stats=dict(native=info['native'],support=d.nodes[n]['portrait']['support'],tests={})
        test=stats['tests']
        for k in ['blink','smile',*VISEMES]:
            key=VISEMES.get(k,k)
            p[key]=1.
            test[k]=measure(k)
            p[key]=0.
        for k,x in enumerate([-.48,0.,.48]):
            s['A'].update(x=x,y=-1.6)
            p.update(lookAt=1,headYaw=0 if k<2 else 8)
            test['target'+str(k)]=measure('target'+str(k))
        p.update(initial)
        test['reset']=measure('reset')
        for sw in ['skin','sss','micro','eye','hair','cloth','contact','fill']:
            configure(d,n,switch={sw:sw=='fill'})
            read('toggle-'+sw)
            configure(d,n,switch={sw:sw!='fill'})
        d.data['keys']={'0.000':{n:{'smile':0.,'blink':0.}},'0.400':{n:{'smile':.65,'blink':.9}}}
        d.invalidate()
        d.evaluate(.4)
        a=read('hold')
        test['pause']=float(np.max(abs(a-read('pause'))))
        d.evaluate(0.)
        test['scrub']=measure('scrub')
        path=out/(label+'.vstudio')
        d.save(path)
        copy=Document()
        copy.load(path,check=preflight)
        copy.evaluate(0.)
        assert copy.state[n]==p
        assert all(test[k]>.02 for k in ['blink','smile',*VISEMES]) and all(test[k]<1.e-4 for k in ['reset','pause','scrub']),test
        print(label,test,flush=True)
        summary[label]=stats
        atomic(out/'expressions.json',summary)
finally:
    if rt.proc.poll() is None:rt.send(s,quit=True)
    print('exit',rt.proc.wait(20))
