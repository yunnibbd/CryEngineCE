"""Fit collision proxies to a humanoid rig's own bind mesh and hierarchy."""
from functools import lru_cache
from pathlib import Path
import struct
import tempfile

import numpy as np

from rig import DIGITS
from rig_asset import DEST, collision_roles, load_asset


def unit(v):
    length = np.linalg.norm(v)
    return v / length if length > 1e-8 else np.array([0., 0., 1.])


def build_proxies(info, key):
    mapping = info['mapping']
    bones = info['bones']
    pivots = np.asarray([b['pivot'] for b in bones], dtype=float)
    parents = [b['parent'] for b in bones]
    height = max(.2, pivots[mapping['head'], 2] - min(pivots[mapping[s+'Foot'], 2] for s in 'rl'))
    # All lengths are scaled from the character's own skeleton, and the
    # radius is fitted from vertices influenced by the corresponding bone.
    specs = []
    limits = np.zeros((len(bones), 2), dtype='<f4')

    def add(name, end, kind, start=None):
        i = mapping.get(name)
        if i is None or any(s[0] == i for s in specs):
            return
        a = pivots[i] if start is None else np.asarray(start)
        b = pivots[mapping[end]] if isinstance(end, str) else np.asarray(end)
        if np.linalg.norm(b-a) < height*.003:
            return
        specs.append((i, a, b, kind, name))

    def at(name):
        return pivots[mapping[name]]

    def set_limit(name, mobility, angle):
        if name in mapping:
            limits[mapping[name]] = mobility, angle

    hip = at('hip')
    add('hip', hip+[0.,0.,height*.025], 'pelvis', hip-[0.,0.,height*.055])
    trunk = [n for n in ('abdomen','abdomen2','chest','neck','head') if n in mapping]
    for name, end in zip(trunk, trunk[1:]):
        add(name,end,'neck' if name=='neck' else 'trunk')
        set_limit(name, .1 if name!='neck' else .25, .22 if name!='neck' else .38)
    head = at('head')
    add('head',head+[0.,0.,height*.095],'head',head+[0.,0.,height*.022])
    set_limit('head',.28,.45)
    for side in 'rl':
        for name, end, kind, mobility, angle in (
                ('Shldr','ForeArm','upper',1.,.95), ('ForeArm','Hand','lower',.7,.65),
                ('Thigh','Shin','thigh',1.,.85), ('Shin','Foot','calf',.65,.55),
                ('Foot','Toe','foot',.5,.48)):
            if side+name in mapping and side+end in mapping:
                add(side+name,side+end,kind)
            set_limit(side+name,mobility,angle)
        set_limit(side+'Collar',.25,.38)
        set_limit(side+'Hand',.65,.62)
        hand=at(side+'Hand')
        fingers=[at(d+'1') for d in DIGITS if d[0]==side and d+'1' in mapping and mapping[d+'1']!=mapping[side+'Hand']]
        palm=np.mean(fingers,axis=0) if fingers else hand+unit(hand-at(side+'ForeArm'))*height*.05
        if np.linalg.norm(palm-hand)<height*.015:palm=hand+unit(hand-at(side+'ForeArm'))*height*.04
        add(side+'Hand',palm,'palm')
        if side+'Toe' in mapping:
            toe=at(side+'Toe')
            add(side+'Toe',toe+unit(toe-at(side+'Foot'))*height*.025,'toe')
            set_limit(side+'Toe',.22,.3)
    for digit in DIGITS:
        names=[digit+str(i) for i in range(1,4) if digit+str(i) in mapping]
        for name,end in zip(names,names[1:]):
            add(name,end,'finger');set_limit(name,.32,.48)
        if names:
            name=names[-1]
            root=at(names[-2]) if len(names)>1 else at(digit[0]+'Hand')
            direction=at(name)-root
            add(name,at(name)+unit(direction)*max(height*.007,np.linalg.norm(direction)*.72),'finger')
            set_limit(name,.25,.42)
    # The pelvis/root can move by the existing authoring controls, but it is
    # the fixed reference for self-contact so we never translate a character.
    limits[mapping['hip']]=0
    owners={s[0]:i for i,s in enumerate(specs)}
    by_joint=[]
    for i in range(len(bones)):
        j=i
        while j>=0 and j not in owners:j=parents[j]
        by_joint.append(owners.get(j,-1))
    calibrated=[[] for _ in specs]
    archive=DEST/(key+'.npz')
    if archive.is_file():
        roles=np.frombuffer(collision_roles(key),dtype='<u4',offset=8)>>16
        with np.load(archive,allow_pickle=False) as source:
            for j,part in enumerate(info['parts']):
                selected=roles[np.asarray(part['slots'],dtype=int)]==1
                if not selected.any():continue
                xyz=source[f'{j}_xyz']
                triangles=source[f'{j}_tri']
                use=np.unique(triangles[selected[source[f'{j}_mat']]])
                if not len(use):continue
                influence=source[f'{j}_weights']
                vertex=influence[:,0].astype(int)
                group=np.asarray(by_joint)[influence[:,1].astype(int)]
                weights=np.zeros((len(xyz),len(specs)),dtype='f4')
                valid=group>=0
                np.add.at(weights,(vertex[valid],group[valid]),influence[valid,2])
                group=weights[use].argmax(axis=1)
                amount=weights[use,group]
                for i in range(len(specs)):
                    calibrated[i].append(xyz[use[(group==i)&(amount>.43)]])
    ratios={
        'pelvis':(.055,.108,.076), 'trunk':(.045,.112,.070), 'head':(.035,.075,.053),
        'neck':(.018,.045,.027), 'upper':(.018,.055,.034), 'lower':(.014,.040,.026),
        'palm':(.010,.032,.021), 'thigh':(.032,.083,.055), 'calf':(.020,.056,.035),
        'foot':(.012,.047,.028), 'toe':(.007,.031,.018), 'finger':(.0025,.011,.0055)}
    capsules=[]
    for i,(joint,a,b,kind,name) in enumerate(specs):
        low,high,fallback=ratios[kind]
        axis=unit(b-a); length=np.linalg.norm(b-a)
        radius=height*fallback
        if calibrated[i]:
            cloud=np.concatenate(calibrated[i],axis=0)
            pos=(cloud-a)@axis
            radial=np.linalg.norm(cloud-a-pos[:,None]*axis,axis=1)
            sample=radial[(pos>=-length*.18)&(pos<=length*1.18)]
            if len(sample)>=6:radius=float(np.quantile(sample,.70))*.92
        radius=float(np.clip(radius,height*low,height*high))
        trim=min(radius*.54,length*.23)
        capsules.append((joint,*(a+axis*trim-pivots[joint]),*(b-axis*trim-pivots[joint]),radius))
    # Immediate connected segments meet at the same anatomical joint. The
    # deformed mesh pass still tests the actual region when a joint folds.
    chains=[['hip',*trunk]]
    for side in 'rl':
        chains.extend([[side+name for name in sequence] for sequence in
                       (('Shldr','ForeArm','Hand'),('Thigh','Shin','Foot','Toe'))])
    chains.extend([[digit+str(i) for i in range(1,4)] for digit in DIGITS])
    by_name={s[4]:i for i,s in enumerate(specs)}
    joined=set()
    for chain in chains:
        for a,b in zip(chain,chain[1:]):
            if a in by_name and b in by_name:joined.add(tuple(sorted((by_name[a],by_name[b]))))
    return parents,pivots,limits,capsules,sorted(joined)


@lru_cache(maxsize=64)
def joint_contact_rig(key):
    return build_proxies(load_asset(key),key)


@lru_cache(maxsize=64)
def joint_contact_pose_geometry(key):
    """Clearance radii and sampled torso and arm surfaces, grouped by visible material."""
    info=load_asset(key)
    parents,pivots,_,capsules,_=joint_contact_rig(key)
    owners={int(c[0]):i for i,c in enumerate(capsules)}
    mapping=info['mapping']
    trunk={mapping[n] for n in ('hip','abdomen','abdomen2','chest','neck','head') if n in mapping}
    arms={mapping[s+n] for s in 'rl' for n in ('Shldr','ForeArm','Hand') if s+n in mapping}
    by_joint=[]
    for j in range(len(parents)):
        while j>=0 and j not in owners:j=parents[j]
        by_joint.append(owners.get(j,-1))
    roles=np.frombuffer(collision_roles(key),dtype='<u4',offset=8)>>16
    result={};samples=[]
    archive=DEST/(key+'.npz')
    if not archive.is_file():return result,samples
    with np.load(archive,allow_pickle=False) as source:
        for part_index,part in enumerate(info['parts']):
            if not any(1<=roles[slot]<=4 for slot in part['slots']):continue
            xyz=source[f'{part_index}_xyz'];tri=source[f'{part_index}_tri'];materials=source[f'{part_index}_mat']
            influence=source[f'{part_index}_weights'];vertex=influence[:,0].astype(int)
            group=np.asarray(by_joint)[influence[:,1].astype(int)]
            weights=np.zeros((len(xyz),len(capsules)),dtype='f4');valid=group>=0
            np.add.at(weights,(vertex[valid],group[valid]),influence[valid,2])
            for local,slot in enumerate(part['slots']):
                if not 1<=roles[slot]<=4:continue
                ids=np.unique(tri[materials==local]);owner=weights[ids].argmax(axis=1)
                amount=weights[ids,owner]
                for joint in trunk|arms:
                    if joint not in owners:continue
                    index=owners[joint];cloud=xyz[ids[(owner==index)&(amount>.43)]]
                    if len(cloud)<6:continue
                    cap=capsules[index];a=pivots[joint]+cap[1:4];axis=unit(np.array(cap[4:7])-cap[1:4])
                    offset=cloud-a;radial=offset-(offset@axis)[:,None]*axis
                    if joint in trunk:
                        # Keep the clearance tied to torso depth, not the
                        # lateral span of a chest or an open coat.
                        front=np.array([0.,-1.,0.]);front=unit(front-axis*(front@axis))
                        extent=np.abs(radial@front)
                    else:extent=np.linalg.norm(radial,axis=1)
                    radius=float(np.quantile(extent,.92))
                    result.setdefault(joint,[]).append((slot,int(roles[slot]),radius))
                    # Retain the actual outer surface as well as the proxy.
                    # The hand needs the opposite sleeve during bilateral
                    # reach, and the torso beside the shoulder even when a
                    # circular capsule misses that region.
                    spacing=np.clip(radius/8.,.006,.012)
                    _,representative=np.unique(np.floor(cloud/spacing).astype('i4'),axis=0,return_index=True)
                    samples.append((joint,slot,int(roles[slot]),cloud[representative].copy()))
    return result,samples


def joint_contact_envelopes(key):
    return joint_contact_pose_geometry(key)[0]


@lru_cache(maxsize=64)
def joint_contact_bytes(key):
    parents,pivots,limits,capsules,excluded=joint_contact_rig(key)
    rows=[struct.pack('<4sIII',b'VSJ1',len(parents),len(capsules),len(excluded))]
    rows.extend(struct.pack('<i5f',p,*pivot,*limit) for p,pivot,limit in zip(parents,pivots,limits))
    rows.extend(struct.pack('<I7f',*row) for row in capsules)
    rows.extend(struct.pack('<II',*pair) for pair in excluded)
    return b''.join(rows)


def prepare_joint_contacts(key):
    path=DEST/(key+'.vsj')
    data=joint_contact_bytes(key)
    if path.is_file() and path.read_bytes()==data:return
    with tempfile.NamedTemporaryFile(dir=DEST,delete=False) as stream:
        stream.write(data)
    Path(stream.name).replace(path)
