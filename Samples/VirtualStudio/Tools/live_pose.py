"""Rest-space humanoid solve. Each source retains its pivots and complete parent graph."""
from functools import lru_cache
import math
import struct
import numpy as np
from rig import BONES,DIGITS,TIP
from rig_asset import load_asset,normalized,NAMES,FIELDS,prepare_collision_roles
from manipulators import LIMBS,WORLD,transform

I=np.identity(3)


def rotate(x=0,y=0,z=0):
    a,b,c=map(math.radians,(x,y,z))
    ca,cb,cc=math.cos(a),math.cos(b),math.cos(c)
    sa,sb,sc=math.sin(a),math.sin(b),math.sin(c)
    return np.array([[cc*cb,cc*sb*sa-sc*ca,cc*sb*ca+sc*sa],[sc*cb,sc*sb*sa+cc*ca,sc*sb*ca-cc*sa],[-sb,cb*sa,cb*ca]])


def quaternion(r):
    t=float(np.trace(r))
    if t>.0:
        d=2*math.sqrt(1+t)
        return np.array((d*.25,(r[2,1]-r[1,2])/d,(r[0,2]-r[2,0])/d,(r[1,0]-r[0,1])/d))
    i=int(np.argmax(np.diag(r)))
    j,k=(i+1)%3,(i+2)%3
    d=2*math.sqrt(max(1e-12,1+2*r[i,i]-t))
    q=np.zeros(4)
    q[0]=(r[k,j]-r[j,k])/d
    q[i+1],q[j+1],q[k+1]=.25*d,(r[i,j]+r[j,i])/d,(r[i,k]+r[k,i])/d
    return q


def between(a,b):
    a,b=normalized(a),normalized(b)
    cross=np.cross(a,b)
    if a@b<-.999999:
        n=normalized(np.cross(a,I[np.argmin(abs(a))]))
        return 2*np.outer(n,n)-I
    x,y,z=cross
    m=np.array([[0,-z,y],[z,0,-x],[-y,x,0]])
    return I+m+m@m/(1+a@b)


def mix(a,b,w):
    if w>=1:return b
    if w<=0:return a
    u,s,v=np.linalg.svd(a*(1-w)+b*w)
    if np.linalg.det(u@v)<0:u[:,-1]*=-1
    return u@v


def reach(a,b,c,goal,pole):
    ab,bc=b-a,c-b
    l,r=np.linalg.norm(ab),np.linalg.norm(bc)
    if min(l,r)<1e-6:return I,I
    vec=goal-a
    unit=normalized(vec) if vec@vec>1e-10 else np.array((0,0,-1.))
    d=max(math.sqrt(l*l+r*r-1.83*l*r),min(np.linalg.norm(vec),l+r-.00001))
    v=(d*d+l*l-r*r)/(2*d)
    bend=pole-unit*(unit@pole)
    if bend@bend<1e-9:bend=np.cross(unit,I[np.argmin(abs(unit))])
    first=unit*v+normalized(bend)*math.sqrt(max(0,l*l-v*v))
    return between(ab,first),between(bc,unit*d-first)


def defaults(info):
    p={}
    for i,b in enumerate(info['bones']):
        for k in 'XYZ':p[f'joint/{i}/{k}']=0.
    for i,m in enumerate(info['morphs']):p['morph/'+str(i)]=0.
    for i,m in enumerate(info['materials']):
        for k,v in zip(FIELDS,[int(not m.get("hidden")),*m['color'],.6,0.,0.]):p[f'mat/{i}/{k}']=v
    return p


def check_channels(info,p):
    for i,m in enumerate(info['morphs']):
        v=p.get('morph/'+str(i),0)
        if not min(0,m['min'])<=v<=max(m['max'],0):raise ValueError('形态超限 '+m['name'])


@lru_cache(maxsize=32)
def rig_info(key):
    info=load_asset(key)
    mapping=info['mapping']
    pivots=np.array([b['pivot'] for b in info['bones']])
    parent=[b['parent'] for b in info['bones']]
    if len(pivots)>2048 or not np.isfinite(pivots).all():raise ValueError('无效骨骼数据')
    order=[]
    visited=set()
    for k in range(len(parent)):
        chain=[]
        while k!=-1 and k not in visited:
            if k in chain or not 0<=k<len(parent):raise ValueError('骨架存在循环或无效父级')
            chain.append(k)
            k=parent[k]
        order.extend(reversed(chain))
        visited.update(chain)
    ids=[mapping.get(k,mapping['hip']) for k in NAMES+[d+'1' for d in DIGITS]]
    return info,pivots,parent,order,ids


def solve(key,p,view=None,config=None):
    info,bind,parents,order,ids=rig_info(key)
    mapped=info['mapping']
    n=len(bind)
    rot=np.tile(I,(n,1,1))
    absrot=rot.copy()
    points=bind.copy()
    for i in range(n):
        angles=[p.get(f'joint/{i}/{c}',0) for c in 'XYZ']
        if any(angles):rot[i]=rotate(*angles)
    def add(name,x=0,y=0,z=0):
        if name in mapped and (x or y or z):
            idx=mapped[name]
            rot[idx]=rotate(x,y,z)@rot[idx]
    for k in BONES:add(k,*(p['fk/'+k+c] for c in 'XYZ'))
    # Let the pelvis rotate with loaded hips during flexion, counter the
    # rotation in the first spine segment so authored upper-body FK is kept.
    if 'abdomen' in mapped:
        add('hip',-9.*p['crouch'])
        add('abdomen',9.*p['crouch'])
    add('abdomen2' if 'abdomen2' in mapped else 'chest',p['lean'],0,p['turn'])
    add('head',p['headTilt'],0,p['headYaw'])
    if config and config['enabled']:
        from portrait_rig import indices,look,face_values
        bones=indices(info)
        yaw,pitch,converge=look(p,config)
        if config['switch']['eye'] and config['support']['bones']:
            for eye,offset in [('leye',-converge),('reye',converge)]:
                j=bones[eye]
                rot[j]=rotate(-pitch,0.,yaw+offset)@rot[j]
        if 'lowerjaw' in bones:
            j=bones['lowerjaw']
            rot[j]=rotate(9.*face_values(info,config,p)[0][0])@rot[j]
    drop=np.array([0,.11*p['crouch']+p['balance'],-.31*p['crouch']+.012*p['breath']])
    for i,d in enumerate(DIGITS):
        side=-1 if i<5 else 1
        for j in range(1,4):
            grip=p['grip' if i<5 else 'gripL'] if i%5 else 0.
            add(d+str(j),0,side*45*(p['curl/'+d]+grip),side*p['spread/'+d] if j==1 else 0)
    # Distribute shoulder depression between clavicle and humerus in a T bind.
    # A rig authored with relaxed shoulders needs little or no correction.
    for i,side in enumerate((-1,1)):
        a,b=ids[3+3*i:5+3*i]
        arm=normalized(bind[b]-bind[a])
        straight=max(0.,min(1.,(arm[2]+.56)/.48))
        amount=p['mix/'+TIP[i]]*straight*(1.-p['raiseR' if i==0 else 'raiseL'])
        add('rCollar' if not i else 'lCollar',0,side*14*amount,-10*p['step']*amount)
    add('rHand',p['wristR'])
    add('lHand',p['wristL'])
    # Solve once for shoulder and hip positions. Then propagate IK changes
    # through the original hierarchy, including roll, twist and helper bones.
    overrides={}
    def propagate():
        for j in order:
            k=parents[j]
            points[j]=bind[j]+drop if k<0 else points[k]+absrot[k]@(bind[j]-bind[k])
            absolute=rot[j] if k<0 else absrot[k]@rot[j]
            if j in overrides:absolute=mix(absolute,*overrides[j])
            absrot[j]=absolute
    propagate()
    for i,(prefix,flag) in enumerate(LIMBS):
        w=p['mix/'+TIP[i]]
        if not w:continue
        side=-1 if i%2==0 else 1
        a,b,c=ids[(3+3*i):(6+3*i)]
        if p[flag]:
            goal=[p[prefix+x] for x in 'XYZ']
            if p[flag]==WORLD[i]:goal=transform(p,goal,False)
            elif i==0 and p[flag]==2 and view:
                goal=transform(p,(view['chairX'],view['chairY']+.196,view['chairZ']+1.11),False)
            goal=np.array(goal)
        elif i<2:
            raised=p['raiseR' if not i else 'raiseL']
            swing=abs(p['step'])
            angle=math.radians((65-9*swing)*(1.-raised)-66*raised)
            length=(np.linalg.norm(bind[b]-bind[a])+np.linalg.norm(bind[c]-bind[b]))*.91
            goal=points[a]+np.array([side*math.cos(angle)*length,-.117-side*.115*p['step'],-math.sin(angle)*length])
        else:
            # An authored walk advances 0.55 m per second. During the support
            # half-cycle compensate that displacement, swing the opposite arm.
            phase=math.asin(max(-1.,min(1.,p['step'])))
            goal=bind[c]+np.array([0.,side*.275*phase/math.pi,max(0.,-side*p['lift'])*.125])
        pole=np.array([p['pole/'+TIP[i]+s] for s in 'XYZ'])
        first,second=reach(points[a],points[a]+bind[b]-bind[a],points[a]+bind[c]-bind[a],goal,pole)
        overrides[a]=first,w
        overrides[b]=second,w
        if i>1:overrides[c]=rot[c],w
    propagate()
    frame=np.zeros((n,19),dtype='<f4')
    matrix=frame[:,:12].reshape(-1,3,4)
    matrix[:,:,:3]=absrot
    matrix[:,:,3]=points-np.einsum('nij,nj->ni',absrot,bind)
    frame[:,12:15]=points
    for j in ids:
        k=parents[j]
        frame[j,15:]=quaternion(absrot[k].T@absrot[j] if k>=0 else absrot[j])
    return frame


def morph_weights(info,p):
    aliases={'PBMWaistWidth':'width','FBMHeavy':'build','PHMMouthSmile':'smile','PHMEyesClosedL':'blink',
             'PHMEyesClosedR':'blink','PHMFaceSquareL':'face','PHMFaceSquareR':'face','Smile':'smile'}
    weights=[]
    for i,m in enumerate(info['morphs']):
        name=m['name']
        value=p.get('morph/'+str(i),0.)
        if name in aliases:value+=p[aliases[name]]
        if name=='fit/waistband' and p['layered'] and p['collisions'] and any(
            p[f'mat/{i}/visible'] for i in info.get('waist_slots',[])):
            value+=p['crouch']
        if name.startswith('edit/'):
            region=name.split('/')[1]
            if region=='waist' and 'PBMWaistWidth' not in info['native']:value+=p['width']
            if region=='hip' and 'FBMHeavy' not in info['native']:value+=p['build']
            if region=='jaw' and 'PHMFaceSquareL' not in info['native']:value+=p['face']
            if region=='blink' and 'PHMEyesClosedL' not in info['native']:value+=p['blink']
            if region=='smile' and 'PHMMouthSmile' not in info['native']:value+=p['smile']
        weights.append(max(min(m['min'],0.),min(max(0.,m['max']),value)))
    return np.asarray(weights,dtype='<f4')


def expressions(info,p,config):
    morph=morph_weights(info,p)
    if config and config['enabled']:
        from portrait_rig import face_values
        extra=face_values(info,config,p)[1]
        for j,m in enumerate(info['morphs']):
            if m['name'] in extra:morph[j]=np.clip(morph[j]+extra[m['name']],m['min'],m['max'])
    return morph


def packet(key,p,view,config=None):
    if not key:return struct.pack('<32sIII',b'',0,0,0)
    info,_,_,_,ids=rig_info(key)
    prepare_collision_roles(key)
    from joint_contacts import prepare_joint_contacts
    prepare_joint_contacts(key)
    groups,frame,morph,_=p.get('_cached',((),None,None,None))
    if 'bones' not in groups:frame=solve(key,p,view,config)
    if 'expression' not in groups:morph=expressions(info,p,config)
    mats=np.array([[p[f'mat/{i}/{k}'] for k in FIELDS]+[.028] for i in range(len(info['materials']))],dtype='<f4')
    extension=bytes(224)
    if config and config['enabled']:
        from portrait import extension_bytes
        extension=extension_bytes(info,config,p,mats)
    return b''.join([struct.pack('<32sIII32I',key.encode('ascii'),len(frame),len(morph),len(mats),*ids),
                     frame.tobytes(),morph.tobytes(),mats.tobytes(),extension])


def skeleton_points(key,p,view=None):
    ids=rig_info(key)[-1]
    cached=p.get('_cached')
    frame=cached[1] if cached and 'bones' in cached[0] else solve(key,p,view)
    return [transform(p,v,True) for v in frame[ids[:15],12:15].astype(float)]


def install(doc,info,name,who=None):
    from scene_packs import check_skeleton
    check_skeleton(info['id'])
    from world import volume
    volume({**doc.nodes,who or "new":dict(kind="person",skeleton=info["id"])})
    values=defaults(info)
    if who is None:who=doc.add('person',name,x=0.)
    else:
        doc.guard(who)
        old=load_asset(doc.nodes[who]['skeleton'])
        if old['bones']!=info['bones']:raise ValueError('不能直接替换不同的骨架')
        doc.checkpoint()
    doc.nodes[who]['skeleton']=info['id']
    p=doc.state[who]
    for k,v in values.items():p.setdefault(k,v)
    return who
