"""Cross-project roundtrip with an original procedural articulated mannequin. No source mesh required."""
from pathlib import Path
import sys
import os
import tempfile
from copy import deepcopy
import numpy as np
from capture9 import LAB,REPORT,Document,Runtime,atomic,preflight,install
from pose_cache import TRACKS,replace,status
from rig_asset import prepare,publish
from portrait import configure
from portable import receive,bundle
import speech

folder=LAB/'transfer'
folder.mkdir(exist_ok=True)
result=REPORT/'delivery'
result.mkdir(exist_ok=True)
project=folder/'Actors.vstudio'
pack=folder/'Actors.vswork'


def mannequin():
    bones=[]
    parts=[]
    def bone(name,parent,x,y,z):
        m=np.eye(4)
        m[:3,3]=[x,y,z]
        bones.append(dict(name=name,parent=parent,bind=m.tolist()))
    bone('hip','',0,0,.96)
    bone('abdomen','hip',0,0,1.08)
    bone('chest','abdomen',0,0,1.29)
    bone('neck','chest',0,0,1.48)
    bone('head','neck',0,0,1.55)
    for s,k in [(-1,'r'),(1,'l')]:
        bone(k+'Shldr','chest',s*.18,0,1.41)
        bone(k+'ForeArm',k+'Shldr',s*.45,0,1.41)
        bone(k+'Hand',k+'ForeArm',s*.71,0,1.41)
        bone(k+'Thigh','hip',s*.092,0,.94)
        bone(k+'Shin',k+'Thigh',s*.092,0,.53)
        bone(k+'Foot',k+'Shin',s*.092,0,.10)
    def part(name,role,joint,xyz,size,color):
        # Independently authored UV spheres with a single joint per piece.
        u,v=np.meshgrid(np.linspace(0,2*np.pi,21),np.linspace(-np.pi/2+.001,np.pi/2-.001,16))
        n=np.stack([np.cos(v)*np.cos(u),np.cos(v)*np.sin(u),np.sin(v)],-1).reshape(-1,3)
        coords=n*size+xyz
        i=np.arange(len(n)).reshape(u.shape)[:-1,:-1].ravel()
        triangles=np.vstack([np.array([i,i+1,i+21]).T,np.array([i+21,i+1,i+22]).T]).astype('i')
        uv=np.column_stack([u.ravel()/6.2831853,v.ravel()/np.pi+.5])
        w=np.column_stack([np.arange(len(n)),np.full(len(n),[b['name']for b in bones].index(joint)),np.ones(len(n))])
        streams=dict(xyz=coords.astype('f'),normal=(n/size).astype('f'),uv=uv[triangles].astype('f'),tri=triangles,
                     mat=np.zeros(len(triangles),'i'),weights=w.astype('f'))
        parts.append(dict(name=name,materials=[dict(name=role,color=color,image='')],morph=[],streams=streams))
    jade=[.035,.26,.29]
    brass=[.73,.34,.08]
    ink=[.03,.04,.053]
    part('core','shell','chest',(0,0,1.18),(.156,.10,.26),ink)
    part('shirt','cotton','chest',(0,0,1.18),(.18,.125,.29),jade)
    part('jacket','leather','chest',(0,0,1.18),(.184,.127,.292),brass)
    part('face','face','head',(0,0,1.62),(.122,.112,.147),[.48,.42,.23])
    part('mouth','lip','head',(0,-.109,1.58),(.038,.005,.006),ink)
    part('hair','hair','head',(0,.074,1.635),(.13,.088,.18),ink)
    for s,k in [(-1,'r'),(1,'l')]:
        for j,x,y,z,size in [('Shldr',.31,0,1.41,(.155,.062,.062)),('ForeArm',.58,0,1.41,(.155,.051,.052)),
                             ('Hand',.733,0,1.41,(.065,.045,.041)),('Thigh',.092,0,.747,(.081,.08,.238)),
                             ('Shin',.092,0,.315,(.059,.061,.23)),('Foot',.092,-.054,.067,(.066,.123,.067))]:
            part(k+j,'shell',k+j,(s*x,y,z),size,jade if j in ('Thigh','Shldr') else ink)
    return publish(prepare(dict(parts=parts,bones=bones),{}))


def create():
    d=Document()
    s=d.state
    s['A']['visible']=s['B']['visible']=0
    info=mannequin()
    a,b=[install(d,info,label)for label in ('East','West')]
    for i,n in enumerate((a,b)):
        configure(d,n)
        s[n].update(x=(i-.5)*.50)
        s[n]['mat/2/visible']=0
    d.movement('wave',a)
    prop=d.add('ball','Handle',x=.1,y=-.36,z=1.15,scale=.085,collision=0)
    d.bind(a,0,prop)
    d.link_pose(b,0,a,8)
    d.set_event(.25,b,'mat/1/visible',0)
    d.set_event(.25,b,'mat/2/visible',1)
    d.data['keys'].setdefault('0.000',{}).setdefault(a,{}).update(headYaw=-8,step=0.)
    d.data['keys'].setdefault('0.500',{}).setdefault(a,{}).update(headYaw=17,step=.75)
    speech.insert(d,a,0.,[(0.,.13,'AA',1.),(.13,.28,'IY',1.),(.28,.46,'M',1.)])
    d.set_interval(0.,.5)
    replace(d,24,TRACKS)
    old=deepcopy(d.world['pose_cache'])
    def cancel(j,total):
        if j>6800:raise InterruptedError
    try:replace(d,24,TRACKS,cancel)
    except InterruptedError:pass
    else:raise AssertionError('cancel not honored')
    assert d.world['pose_cache']==old
    changed=deepcopy(d)
    changed.data['keys']['0.500'][a]['headYaw']=0
    assert status(changed)
    replace(d,24,['bones','hair'])
    d.undo()
    assert d.world['pose_cache']==old and not status(d)
    preflight(d.data)
    d.save(project)
    if pack.exists():pack.unlink()
    bundle(d,pack)
    print('bundle',pack.stat().st_size,old['groups'],flush=True)


def test(clean):
    path=project
    if clean:
        import zipfile
        from rig_asset import DEST
        import uuid
        dest=Path(os.environ['VS9_PROJECT'])
        path=dest/(uuid.uuid4().hex+'.vstudio')
        broken=dest/'bad.vswork'
        with zipfile.ZipFile(pack)as z,zipfile.ZipFile(broken,'w')as q:
            for member in z.namelist():
                raw=z.read(member)
                q.writestr(member,raw[:-6]if member.endswith('.v9c')else raw)
        try:receive(broken,path)
        except ValueError:pass
        else:raise AssertionError('bad cache accepted')
        assert not path.exists()
        print('installed',receive(pack,path),flush=True)
        check=Document()
        check.load(path,check=preflight)
        current=check.data
        file=DEST/(next(iter(check.world['pose_cache']['cast'].values()))['sha']+'.v9c')
        temp=file.with_suffix('.backup')
        file.rename(temp)
        try:
            try:check.load(path,check=preflight)
            except ValueError:pass
            else:raise AssertionError('missing cache accepted')
            assert check.data is current
            receive(pack,dest/(uuid.uuid4().hex+'.vstudio'))
            assert file.read_bytes()==temp.read_bytes()
        finally:
            if not file.exists():temp.rename(file)
            elif temp.exists():temp.unlink()
    d=Document()
    d.load(path,check=preflight)
    cast=list(d.world['pose_cache']['cast'])
    assert not status(d)
    assert len(cast)==2
    d.world['pose_cache']['play']=bool(clean)
    if clean:
        import live_pose
        from portrait_rig import Dynamics
        def reject(*args,**kwargs):raise AssertionError('live solver was called during offline playback')
        live_pose.solve=reject
        Dynamics.values=reject
    d.evaluate(0.)
    rt=Runtime(d.state,test=True,fixed=True,skin_capture=True)
    err=np.zeros(2)
    order=list(range(13))+([12,5,9,1,0]if clean else [])
    try:
        rt.wait(168,timeout=90)
        for i in order:
            d.evaluate(i/24.)
            if clean:assert len(d.state.cache_frame)==2,d.state.cache_warning
            rt.image+=1
            rt.send(d.state)
            rt.wait(22,True)
            for j,n in enumerate(cast):
                file=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(n)}.bin'
                raw=np.fromfile(file,'<f4').reshape(-1,6)[:,:3]
                file.unlink()
                for k,data in enumerate([np.asarray(rt.joints(n)),raw]):
                    saved=folder/f'{i}-{j}-{k}.npy'
                    if clean:err[k]=max(err[k],np.max(np.linalg.norm(data-np.load(saved),axis=1))*1000.)
                    else:np.save(saved,data)
        print('max errors mm',err,flush=True)
        assert max(err)<.1
    finally:
        if rt.proc.poll() is None:rt.send(d.state,quit=True)
        rt.proc.wait(25)
    if clean:
        from export_video import render
        movie=result/'Replay.mp4'
        if movie.exists():movie.unlink()
        render(path,movie,24)
        assert movie.stat().st_size>1000
        atomic(result/'validation.json',dict(frames=len(order),order=order,joint_mm=err[0],vertex_mm=err[1],video_bytes=movie.stat().st_size))


if __name__=='__main__':
    if 'create' in sys.argv:create()
    if 'baseline' in sys.argv:test(False)
    if 'replay' in sys.argv:test(True)
