"""Run deterministic mouse paths through the real viewport handler and Win64 skeletal stream."""
from pathlib import Path
from types import SimpleNamespace
import os,sys,tempfile,math,shutil,copy
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
import studio_model as st
from viewport import Viewport,Projection,obstacles
from manipulators import TIPS, pin

def noop(*args):pass
doc=st.Document()
s=doc.state
s['B']['visible']=0
p=s['A']
p.update(x=0,y=0,hair=12,jumper=5,pants=3,solid=1,triangles=1,strands=1,compute=1,interaction=1,hairLod=1)
s['view'].update(yaw=6,pitch=1,distance=3.1,z=1.06,fov=38)
fallback='--fallback' in sys.argv
if fallback:
    path=Path(os.environ['VS_HOME'])/'fallback-bin'
    assert path.resolve()!=st.BIN.resolve()
    shutil.copytree(st.BIN,path,dirs_exist_ok=True,ignore=shutil.ignore_patterns('StudioCompute.dll','*.pdb'))
    assert not (path/'StudioCompute.dll').exists()
    st.BIN=path
rt=st.Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
def tick(n=10):
    rt.image+=1
    rt.send(s)
    rt.wait(n,timeout=60)
try:
    rt.wait(130,timeout=90)
    p.update(y=.022,lean=1.5)
    tick()
    stats=rt.mesh_stats('A')
    counters=rt.counters('A')
    print('backend',counters,flush=True)
    for k,c in counters.items():
        assert c['backend']==(-1 if fallback else 1)
        assert stats[k]['elements']>0 and stats[k]['finite']==1 and stats[k]['written']>0,(k,stats)
    if fallback:
        for i in range(6):
            p.update(raiseL=i/7,crouch=i/8)
            tick(4)
            assert all(t['finite']==1 and not t['inverted'] for t in rt.mesh_stats('A').values())
        print('PASS CPU recovery with unavailable compute library')
    else:
        app=SimpleNamespace(s=s,active='A',runtime=rt,doc=doc,t=0.,record_key='all',locked=set(),recording=True,
                            pause=noop,refresh=noop,update_bars=noop,message=SimpleNamespace(set=noop))
        gesture=Viewport()
        def at(k):
            pt=Projection(s,1280,720).screen(rt.joints('A')[k])
            return pt[:2]
        app.locked.add('A')
        assert not gesture.begin(app,*at(5),1280,720)
        app.locked.clear()
        doc.key(0,'all')
        for i,k in enumerate((5,8,11,14,0,1,2)):
            app.t=(i+1)*.25
            x,y=at(k)
            before=rt.joints('A')[k]
            assert gesture.begin(app,x,y,1280,720) and gesture.drag[5]==k,(k,gesture.drag[5])
            for t in (1,2,3):
                gesture.move(app,x+3*t,y+(10 if k==0 else -9)*t,k==8)
                tick(4)
            gesture.end(app)
            difference=math.dist(before,rt.joints('A')[k])
            print('drag',k,round(1000*difference,2),flush=True)
            if k not in (1,2):assert difference>.003
        assert p['headYaw']!=0 and p['turn']!=0 and p['crouch']>.02
        with tempfile.TemporaryDirectory() as tmp:
            f=Path(tmp)/'gesture.vstudio'
            doc.save(f)
            saved=copy.deepcopy(doc.data)
            doc.undo()
            assert saved!=doc.data
            doc.undo(True)
            assert saved==doc.data
            for i in range(100):
                other=st.Document()
                other.load(f)
                other.evaluate(app.t)
                assert abs(other.state['A']['headYaw']-p['headYaw'])<.001
            print('PASS 7 projected gestures, lock, undo, redo and 100 file opens')
        s['view'].update(chairVisible=1,chairX=-.47,chairY=-.28,chairYaw=31)
        joints={a:rt.joints(a) for a in 'ABCD'}
        q=(-.47,-.28,.51)
        corrected=obstacles(s,'A',joints,q,.045)
        assert corrected[2]>.56
        pin(p,0,q,True)
        tick()
        active=rt.joints('A')[5]
        p['interaction']=0
        tick()
        free=rt.joints('A')[5]
        print('chair',active,free)
        assert math.dist(active,free)>.002
        s['view'].update(chairVisible=0)
        p['interaction']=1
        s['B'].update(visible=1,x=.63,y=0)
        tick()
        q=rt.joints('B')[1]
        joints={a:rt.joints(a) for a in 'ABCD'}
        assert math.dist(q,obstacles(s,'A',joints,q,.046))>.06
        s['B']['visible']=0
        for dist,want in ((3,True),(6.2,True),(7.5,False),(6.2,False),(5.2,True)):
            s['view'].update(distance=dist)
            tick(22)
            n=rt.mesh_stats('A')['hair']['elements']
            print('LOD',dist,n)
            assert (n>0)==want
        print('PASS contacts and strand/card hysteresis')
finally:
    rt.send(s,quit=True)
    assert rt.proc.wait(45)==0
