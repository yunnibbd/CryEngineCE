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
from studio_model import Document, QA, ROOT, Runtime, atomic, resolve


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


def run(folder,baseline=False,capture_input=False,poses=POSES,timeout=150,initial_capture=False,selected=('Joy','A01','Studio'),adaptive_preview=False):
    doc, cast, _ = scene9('on')
    state = doc.state
    labels=('Joy','A01','Studio')
    for actor,label in zip(cast,labels):
        if label not in selected:state[actor]['visible']=0
    cast=[actor for actor,label in zip(cast,labels) if label in selected]
    labels=[label for label in labels if label in selected]
    for actor in cast:
        state[actor]['adaptive']=int(adaptive_preview)
    capture_input |= adaptive_preview
    folder.mkdir(parents=True, exist_ok=True)
    if not baseline:
        # Local targets inside the chest need a feasible wrist and elbow
        # plane. The same authoring inputs in world space must remain exact.
        ik=[]
        for actor,label in zip(cast,labels):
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
    runtime_type=Runtime
    if initial_capture:
        assert len(poses)==1
        for actor in cast:state[actor].update(pose_for(doc.nodes[actor]['skeleton'],poses[0]))
        class InitialSnapshot(Runtime):
            def send(self,*args,**kwargs):
                if self.counter==0:self.image=1
                return super().send(*args,**kwargs)
        runtime_type=InitialSnapshot
    rt = runtime_type(state, test=True, fixed=not adaptive_preview, skin_capture=True,contact_capture=capture_input)
    print('launcher', rt.proc.pid, rt.log, flush=True)
    rows = []
    try:
        if not initial_capture:rt.wait(35, timeout=timeout)
        for i, name in enumerate(poses):
            for actor in cast:
                state[actor].update(pose_for(doc.nodes[actor]['skeleton'], name))
            start = time.perf_counter()
            if not initial_capture:
                if adaptive_preview:rt.reset+=1
                rt.image += 1
                rt.send(state)
            rt.wait(1, True, timeout=timeout)
            elapsed = time.perf_counter()-start
            for actor, label in zip(cast, labels):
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
                    proxies=Path(tempfile.gettempdir())/f'vs_cloth_colliders_{rt.proc.pid}_{rt.image}_{rt.actors.index(actor)}.bin'
                    if proxies.exists():
                        record['colliders']=f'{i:02}-{label}-colliders.bin'
                        (folder/record['colliders']).write_bytes(proxies.read_bytes());proxies.unlink()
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


def continuous_cloth_motion(folder,steps,hold_steps=0,preview=False,native_joints=False,selected=('Joy','A01','Studio'),live_cloth=False):
    """Capture actual intermediate skinning and rigid body collider inputs."""
    if steps<=0 or hold_steps<0:raise ValueError('Invalid motion sample count')
    doc,cast,_=scene9('on');state=doc.state
    labels=('Joy','A01','Studio')
    for actor,label in zip(cast,labels):
        if label not in selected:state[actor]['visible']=0
    cast=[actor for actor,label in zip(cast,labels) if label in selected]
    labels=[label for label in labels if label in selected]
    folder.mkdir(parents=True,exist_ok=True)
    paths={}
    for actor in cast:
        key=doc.nodes[actor]['skeleton'];p=state[actor]
        p['adaptive']=int(preview or (native_joints and not live_cloth));p.update(pose_for(key,'neutral'))
        frame=solve(key,p);info=rig_info(key)[0]
        end=pose_for(key,'folded_arms')
        # Enable local IK at the existing wrist positions, then move each
        # target continuously. Switching a pin directly to its final target
        # would test teleport handling, rather than cloth time stepping.
        for prefix,flag,joint in (('hand','follow','rHand'),('left','leftPin','lHand')):
            p[flag]=1.
            for c,value in zip('XYZ',frame[info['mapping'][joint],12:15]):p[prefix+c]=float(value)
        paths[actor]=(dict(p),end)
    # The original collision audit also disables joint correction. The
    # cloth-only audit retains the actual articulated correction and lets
    # the native cloth backend replay its captured inputs independently.
    rt=Runtime(state,test=True,fixed=not (live_cloth and preview),output_rate=60 if live_cloth and not preview else None,
               skin_capture=True,collision_audit=not native_joints and not live_cloth,
               cloth_audit=native_joints and not live_cloth,contact_capture=True)
    print('launcher',rt.proc.pid,rt.log,flush=True);rows=[];previous_proxy={}
    try:
        rt.wait(35,timeout=150)
        for tick in range(steps+hold_steps+1):
            alpha=min(1.,tick/steps)
            for actor in cast:
                start,end=paths[actor]
                for k,value in end.items():state[actor][k]=start.get(k,value)*(1-alpha)+value*alpha
            rt.image+=1;rt.send(state);rt.wait(1,True,timeout=150)
            resolved=resolve(state) if native_joints else None
            for actor,label in zip(cast,labels):
                index=rt.actors.index(actor);prefix=f'{tick:02}-{label}'
                skin=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{index}.bin'
                raw=Path(tempfile.gettempdir())/f'vs_contact_input_{rt.proc.pid}_{rt.image}_{index}.bin'
                proxies=Path(tempfile.gettempdir())/f'vs_cloth_colliders_{rt.proc.pid}_{rt.image}_{index}.bin'
                assert proxies.is_file(), (label,tick,'missing collision proxy capture')
                for path,suffix in ((skin,''),(raw,'-input')):
                    data=np.fromfile(path,'<f4').reshape(-1,6);path.unlink();assert np.isfinite(data).all()
                    np.save(folder/(prefix+suffix+'.npy'),data[:,:3])
                collider_data=proxies.read_bytes()
                _,vertices,_,_=np.frombuffer(collider_data,'<u4',count=4)
                current=np.frombuffer(collider_data,'<f4',offset=16+12*int(vertices),count=3*int(vertices)).reshape(-1,3).copy()
                movement=float(np.linalg.norm(current-previous_proxy[label],axis=1).max()) if label in previous_proxy else 0.
                previous_proxy[label]=current
                (folder/(prefix+'-colliders.bin')).write_bytes(collider_data);proxies.unlink()
                key=doc.nodes[actor]['skeleton'];mapping=rig_info(key)[0]['mapping']
                history=rt.pose_history.get(actor,{}).get('frame')
                wrists={} if history is None else {joint:history[mapping[joint],12:15].tolist() for joint in ('rHand','lHand')}
                targets={joint:[state[actor][prefix+axis] for axis in 'XYZ'] for joint,prefix in (('rHand','hand'),('lHand','left'))}
                row=dict(actor=label,name='neutral' if not tick else f'fold_{tick:02}',pose=tick,
                                 asset=key,path=prefix+'.npy',input=prefix+'-input.npy',
                                 colliders=prefix+'-colliders.bin',proxy_max_delta_m=movement,wrist_targets=targets,wrist_positions=wrists,
                                 native_joint_correction=native_joints)
                if native_joints:
                    joints=rt.joints(actor)
                    row['native_wrist_positions']={joint:list(transform(resolved[actor],joints[index],False))
                                                 for joint,index in (('rHand',5),('lHand',8))}
                    row['native_joint_contacts']=rt.joint_contacts(actor)
                if live_cloth:
                    row['live_surface_contacts']=rt.contacts(actor)
                rows.append(row)
            atomic(folder/'samples.json',rows)
            print('motion',tick,'/',steps+hold_steps,flush=True)
    finally:
        if rt.proc.poll() is None:rt.send(state,quit=True)
        assert rt.proc.wait(40)==0
    print('PASS',len(rows),'continuous physical collider inputs',flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, default=QA/'verification'/'articulated-contacts'/'current')
    parser.add_argument('--wardrobe',action='store_true')
    parser.add_argument('--preview',action='store_true')
    parser.add_argument('--continuous-cloth',type=int,help='Capture intermediate folded-arm animation and rigid cloth colliders.')
    parser.add_argument('--continuous-hold',type=int,default=0,help='Capture additional frames at the final editable wrist target.')
    parser.add_argument('--continuous-preview',action='store_true',help='Capture animation inputs in the interactive preview path for independent physical replay.')
    parser.add_argument('--continuous-native-joints',action='store_true',help='Capture native-corrected joint poses for independent cloth replay.')
    parser.add_argument('--continuous-live-cloth',action='store_true',help='Run the actual native surface and cloth correction during the motion capture.')
    parser.add_argument('--initial-capture',action='store_true',help='Capture a single requested pose during launcher initialisation.')
    parser.add_argument('--adaptive-poses',action='store_true',help='Capture the static pose suite through the actual adaptive preview and reset its continuous history between poses.')
    parser.add_argument('--actors',nargs='+',choices=('Joy','A01','Studio'),default=('Joy','A01','Studio'))
    parser.add_argument('--baseline',action='store_true',help='Use the prior plugin without the new joint feedback.')
    parser.add_argument('--capture-input',action='store_true',help='Capture the same articulated mesh immediately before fabric contact.')
    parser.add_argument('--poses',nargs='+',choices=POSES,default=POSES)
    parser.add_argument('--timeout',type=int,default=150,help='Maximum seconds for a fixed-quality pose capture.')
    args=parser.parse_args()
    if args.wardrobe:imported_wardrobe(args.out)
    elif args.preview:preview(args.out)
    elif args.continuous_cloth:
        continuous_cloth_motion(args.out,args.continuous_cloth,args.continuous_hold,args.continuous_preview,args.continuous_native_joints,args.actors,args.continuous_live_cloth)
    else:run(args.out,args.baseline,args.capture_input,args.poses,args.timeout,args.initial_capture,args.actors,args.adaptive_poses)
