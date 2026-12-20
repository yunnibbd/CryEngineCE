"""Paired Windows launcher captures of dressed imported characters in demanding poses."""
import argparse
import json
from pathlib import Path
import sys
import tempfile
import time

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Tools'))
from capture9 import scene9
from live_pose import rig_info, solve
from manipulators import WORLD, transform
from studio_model import Document, QA, ROOT, Runtime, atomic


POSES = ('neutral', 'stride', 'folded_arms', 'reach_across', 'deep_crouch',
         'crossed_legs', 'overhead', 'twisted_crouch', 'recovery')


def pose_for(key, name):
    info, bind, _, _, _ = rig_info(key)
    m = info['mapping']
    hip, chest, head = (bind[m[k]] for k in ('hip', 'chest', 'head'))
    shoulder = abs(bind[m['lShldr']][0] - bind[m['rShldr']][0])
    foot = bind[m['rFoot']]
    return pose_from_landmarks(name, hip, chest, head, shoulder, foot)


def pose_from_landmarks(name, hip, chest, head, shoulder, foot):
    leg = hip[2] - foot[2]
    height = head[2] - foot[2]
    p = dict(raiseL=0., raiseR=0., crouch=0., step=0., lift=0., headYaw=0., headTilt=0.,
             lean=0., turn=0., follow=0., leftPin=0., footPin=0., leftFootPin=0.,
             grip=0., gripL=0.)

    def hand(right, x, y, z):
        prefix = 'hand' if right else 'left'
        p['follow' if right else 'leftPin'] = 1.
        p.update({prefix+'X':float(x),prefix+'Y':float(y),prefix+'Z':float(z)})

    def feet(x, y, z):
        for prefix, sign in (('foot', -1), ('leftFoot', 1)):
            p[prefix+'Pin'] = 1.
            p.update({prefix+'X':float(sign*x),prefix+'Y':float(sign*y),prefix+'Z':float(z)})

    if name == 'stride':
        p.update(raiseL=.31, raiseR=.12, step=.82, lift=.58, headYaw=22., lean=5.)
    elif name == 'folded_arms':
        hand(True, shoulder*.27, chest[1]-.045, chest[2]-.025)
        hand(False, -shoulder*.27, chest[1]-.045, chest[2]-.075)
        p.update(grip=.45, gripL=.45)
    elif name == 'reach_across':
        hand(True, shoulder*.55, chest[1]-.035, chest[2]+.07)
        hand(False, -shoulder*.18, hip[1]-.025, hip[2]-.07)
        p.update(turn=29., lean=-10., headYaw=-38.)
    elif name == 'deep_crouch':
        p.update(crouch=.99, raiseL=.25, raiseR=.45, lean=22., headTilt=-18.)
        feet(shoulder*.16, .035, max(.065,foot[2]))
    elif name == 'crossed_legs':
        p.update(crouch=.72)
        feet(-shoulder*.13, leg*.15, max(.065,foot[2]))
        hand(True, 0., hip[1]-.1, hip[2]-.12)
    elif name == 'overhead':
        hand(True, -shoulder*.1, head[1]-.07, min(2.2,head[2]+height*.12))
        hand(False, shoulder*.08, head[1]-.06, min(2.2,head[2]+height*.10))
        p.update(headYaw=38., headTilt=18.)
    elif name == 'twisted_crouch':
        p.update(crouch=.94, lean=-24., turn=42., headYaw=-50.)
        hand(True, shoulder*.3, hip[1]-.02, hip[2]-.14)
        hand(False, -shoulder*.25, hip[1]-.03, hip[2]-.10)
        feet(shoulder*.11, -leg*.08, max(.065,foot[2]))
    return p


def run(folder,baseline=False,capture_input=False,poses=POSES,timeout=150):
    doc, cast, _ = scene9('on')
    state = doc.state
    for actor in cast:
        state[actor]['adaptive']=0
    folder.mkdir(parents=True, exist_ok=True)
    if not baseline:
        # Local targets inside the chest need a feasible wrist and elbow
        # plane. The same authoring inputs in world space must remain exact.
        ik=[]
        for actor,label in zip(cast,('Joy','A01','Studio')):
            key=doc.nodes[actor]['skeleton'];p=dict(state[actor]);p.update(pose_for(key,'folded_arms'))
            info,bind,_,_,_=rig_info(key);mapping=info['mapping']
            local=solve(key,p);chest=mapping['chest'];origin=local[chest,12:15]
            front=local[chest,:12].reshape(3,4)[:,:3]@np.array([0.,-1.,0.])
            wrists=[local[mapping[s+'Hand'],12:15]-origin for s in 'rl']
            assert wrists[0][0]>0 and wrists[1][0]<0
            assert all(wrist@front>0 for wrist in wrists)
            for side in 'rl':
                joints=[mapping[side+name] for name in ('Shldr','ForeArm','Hand')]
                np.testing.assert_allclose(np.linalg.norm(np.diff(local[joints,12:15],axis=0),axis=1),
                                           np.linalg.norm(np.diff(bind[joints],axis=0),axis=1),atol=1e-5)
            for prefix,flag,mode in (('hand','follow',WORLD[0]),('left','leftPin',WORLD[1])):
                goal=transform(p,[p[prefix+c] for c in 'XYZ'],True)
                p.update({flag:mode,**{prefix+c:float(v) for c,v in zip('XYZ',goal)}})
            with_contacts=solve(key,p);p['collisions']=0
            np.testing.assert_array_equal(with_contacts,solve(key,p))
            ik.append(dict(actor=label,front_wrist_m=[float(wrist@front) for wrist in wrists],world_pin_unchanged=True))
        atomic(folder/'ik-targets.json',ik)
    rt = Runtime(state, test=True, fixed=True, skin_capture=True,contact_capture=capture_input)
    print('launcher', rt.proc.pid, rt.log, flush=True)
    rows = []
    try:
        rt.wait(35, timeout=timeout)
        for i, name in enumerate(poses):
            for actor in cast:
                state[actor].update(pose_for(doc.nodes[actor]['skeleton'], name))
            rt.image += 1
            start = time.perf_counter()
            rt.send(state)
            rt.wait(1, True, timeout=timeout)
            elapsed = time.perf_counter()-start
            for actor, label in zip(cast, ('Joy', 'A01', 'Studio')):
                path = Path(tempfile.gettempdir()) / (
                    f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(actor)}.bin')
                data = np.fromfile(path, '<f4').reshape(-1, 6)
                path.unlink()
                assert np.isfinite(data).all(), (name, label)
                mesh = rt.mesh_stats(actor)['body']
                assert mesh['finite'] == 1
                filename = f'{i:02}-{label}.npy'
                np.save(folder / filename, data[:, :3])
                contacts = rt.contacts(actor)
                record = dict(actor=label, pose=i, name=name, asset=doc.nodes[actor]['skeleton'],
                              path=filename, joints=rt.joints(actor), rig=rt.rig(actor),
                              mesh=mesh, contacts=contacts, elapsed=elapsed)
                if capture_input:
                    raw=Path(tempfile.gettempdir())/f'vs_contact_input_{rt.proc.pid}_{rt.image}_{rt.actors.index(actor)}.bin'
                    source=np.fromfile(raw,'<f4').reshape(-1,6);raw.unlink()
                    assert source.shape==data.shape and np.isfinite(source).all()
                    record['input']=f'{i:02}-{label}-input.npy'
                    np.save(folder/record['input'],source[:,:3])
                if not baseline:
                    record['joint_contacts'] = rt.joint_contacts(actor)
                    j=record['joint_contacts']
                    assert j['version']==1 and j['proxies']>0 and j['seq']==mesh['seq']
                    assert j['after']<=j['before'] and j['error_after']<=j['error_before']+1.e-3
                    if label=='Studio' and name=='reach_across':
                        assert j['after_mm']<1., j  # Previously trapped at the shoulder correction limit.
                    assert all(c['self_after']<=c['self_before'] and
                               c['crossings_after']<=c['crossings_before'] for c in contacts.values())
                rows.append(record)
                print(label, name, {k:(v['crossings_before'],v['crossings_after'],
                                      v['self_before'],v['self_after']) for k,v in contacts.items()},
                      record.get('joint_contacts',{}), round(mesh['us']/1000,1), flush=True)
            atomic(folder/'samples.json', rows)
    finally:
        if rt.proc.poll() is None:
            rt.send(state, quit=True)
        assert rt.proc.wait(40) == 0, rt.log
    print('PASS', len(rows), 'geometry samples', flush=True)


def imported_wardrobe(folder):
    """An explicitly tagged OBJ garment must work regardless of its mesh name."""
    from live_pose import install
    from rig_asset import collision_roles, fit_item, unpack
    folder.mkdir(parents=True,exist_ok=True)
    keys=json.loads((ROOT/'solutions_cmake/virtualstudio-content8/imports.json').read_text())
    key=keys['Studio']['id']
    part=next(p for p in unpack(key)['parts'] if p['name']=='shirt')
    source=part['streams']
    obj=folder/'panel_43.obj'
    with obj.open('w',encoding='ascii') as file:
        file.write('o panel_43\n')
        xyz=source['xyz']
        np.savetxt(file,np.column_stack((xyz[:,0],xyz[:,2],-xyz[:,1])),fmt='v %.7f %.7f %.7f')
        np.savetxt(file,source['tri']+1,fmt='f %d %d %d')
    info=fit_item(key,obj,mode='garment',align='auto',margin=.006)
    garment=info['parts'][-1]
    assert garment['kind']=='garment'
    roles=np.frombuffer(collision_roles(info['id']),dtype='<u4',offset=8)
    assert all(2<=roles[i]>>16<=4 for i in garment['slots'])
    doc=Document();state=doc.state
    for name in 'ABCD':state[name]['visible']=0
    actor=install(doc,info,'OBJ garment contact fixture')
    p=state[actor];p['adaptive']=0
    for part in info['parts'][:-1]:
        if part['name']=='shirt':
            for v in part['slots']:p[f'mat/{v}/visible']=0
    p.update(pose_for(info['id'],'folded_arms'))
    rt=Runtime(state,test=True,fixed=True,skin_capture=True)
    rows=[]
    try:
        rt.wait(25,timeout=150)
        for label,visible,enabled in (('visible',1,1),('hidden',0,1),('restored',1,1),('disabled',1,0),('enabled',1,1),('morphed',1,1)):
            for v in garment['slots']:p[f'mat/{v}/visible']=visible
            p['collisions']=enabled
            if label=='morphed':p.update(width=.6,build=.4)
            rt.image+=1;rt.send(state);rt.wait(1,True,timeout=150)
            path=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(actor)}.bin'
            data=np.fromfile(path,'<f4').reshape(-1,6);path.unlink()
            assert np.isfinite(data).all()
            contacts=rt.contacts(actor);joint=rt.joint_contacts(actor)
            if visible and enabled:
                assert contacts['top']['seq']>0 and contacts['top']['self_after']<=contacts['top']['self_before']
                assert joint['proxies']>0 and joint['after']<=joint['before']
            else:
                assert not contacts['top']['self_before'] and not contacts['top']['self_after']
                if not enabled:assert not joint['proxies']
            rows.append(dict(state=label,contacts=contacts,joints=joint,mesh=rt.mesh_stats(actor)['body']))
            print(label,contacts['top'],joint,flush=True)
            atomic(folder/'wardrobe.json',dict(asset=info['id'],part=garment['name'],vertices=garment['count'],samples=rows))
    finally:
        if rt.proc.poll() is None:rt.send(state,quit=True)
        assert rt.proc.wait(40)==0
    print('PASS imported garment visibility and collision reset',flush=True)


def preview(folder):
    folder.mkdir(parents=True,exist_ok=True)
    doc,cast,_=scene9('on');state=doc.state
    for name in cast:state[name]['visible']=0
    actor=cast[-1];state[actor]['visible']=1;state[actor]['adaptive']=1
    rt=Runtime(state,test=True)
    rows=[]
    try:
        rt.wait(25,timeout=120)
        for name in ('neutral','folded_arms','recovery'):
            state[actor].update(pose_for(doc.nodes[actor]['skeleton'],name))
            start=time.perf_counter();rt.send(state);rt.wait(1,timeout=120)
            contacts=rt.contacts(actor);joints=rt.joint_contacts(actor)
            assert joints['proxies']>0 and joints['before']>=joints['after']
            assert all(c['self_after']<=c['self_before'] and c['crossings_after']<=c['crossings_before'] for c in contacts.values())
            rows.append(dict(name=name,elapsed=time.perf_counter()-start,mesh=rt.mesh_stats(actor)['body'],contacts=contacts,joints=joints))
            atomic(folder/'preview.json',rows)
            print(name,round(rows[-1]['mesh']['us']/1000,1),flush=True)
    finally:
        if rt.proc.poll() is None:rt.send(state,quit=True)
        assert rt.proc.wait(35)==0


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, default=QA/'verification'/'articulated-contacts'/'current')
    parser.add_argument('--wardrobe',action='store_true')
    parser.add_argument('--preview',action='store_true')
    parser.add_argument('--baseline',action='store_true',help='Use the prior plugin without the new joint feedback.')
    parser.add_argument('--capture-input',action='store_true',help='Capture the same articulated mesh immediately before fabric contact.')
    parser.add_argument('--poses',nargs='+',choices=POSES,default=POSES)
    parser.add_argument('--timeout',type=int,default=150,help='Maximum seconds for a fixed-quality pose capture.')
    args=parser.parse_args()
    if args.wardrobe:imported_wardrobe(args.out)
    elif args.preview:preview(args.out)
    else:run(args.out,args.baseline,args.capture_input,args.poses,args.timeout)
