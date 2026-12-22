"""Rest-space humanoid solve. Each source retains its pivots and complete parent graph."""
from functools import lru_cache
import math
import struct
import tempfile
from pathlib import Path
import numpy as np
from rig import BONES,DIGITS,TIP
from rig_asset import load_asset,normalized,NAMES,FIELDS,prepare_collision_roles,DEST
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


def proper_rotation(matrix):
    u,s,v=np.linalg.svd(matrix)
    if np.linalg.det(u@v)<0:u[:,-1]*=-1
    return u@v


def mix(a,b,w):
    if w>=1:return b
    if w<=0:return a
    return proper_rotation(a*(1-w)+b*w)


def angular_step(previous,target,maximum):
    q=quaternion(previous.T@target)
    if q[0]<0:q=-q
    length=np.linalg.norm(q[1:])
    angle=2.*math.atan2(length,max(0.,q[0]))
    if angle<=maximum or length<1.e-10:return target
    x,y,z=q[1:]/length
    cross=np.array([[0.,-z,y],[z,0.,-x],[-y,x,0.]])
    return previous@(I+math.sin(maximum)*cross+(1.-math.cos(maximum))*(cross@cross))


def reach(a,b,c,goal,pole,history=None):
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
    second=unit*d-first
    if history is not None:
        return between(history[0]@ab,first)@history[0],between(history[1]@bc,second)@history[1]
    return between(ab,first),between(bc,second)


def closest_on_segment(point,a,b):
    axis=b-a
    return a+axis*np.clip((point-a)@axis/max(axis@axis,1e-12),0.,1.)


def capsule_distance(a,b,c,d):
    # Check endpoint/segment contacts and an interior/interior closest pair.
    distances=[np.linalg.norm(p-closest_on_segment(p,x,y)) for p,x,y in
               ((a,c,d),(b,c,d),(c,a,b),(d,a,b))]
    u,v,w=b-a,d-c,a-c
    uu,vv,uv=u@u,v@v,u@v
    den=uu*vv-uv*uv
    if den>1e-12:
        s=(uv*(v@w)-vv*(u@w))/den
        t=(uu*(v@w)-uv*(u@w))/den
        if 0.<s<1. and 0.<t<1.:distances.append(np.linalg.norm(w+s*u-t*v))
    return min(distances)


def segment_distances(points,a,b):
    axis=b-a
    t=np.clip((points-a)@axis/max(axis@axis,1e-12),0.,1.)
    return np.linalg.norm(points-a-t[:,None]*axis,axis=1)


def local_arm_reach(key,mapping,bind,points,rotations,arm,goal,pole,parameters,opposite=(),prior=None,refine=True,history=None,maximum=None,blend=None,motion_state=None,partner_state=None):
    """Resolve an editable local target on the posed body and select a feasible elbow plane."""
    from joint_contacts import joint_contact_rig,joint_contact_pose_geometry
    a,b,c=arm
    authored_goal=goal.copy()
    start=points[a];upper_vector=bind[b]-bind[a];lower_vector=bind[c]-bind[b]
    middle=start+upper_vector;tip=middle+lower_vector
    previous_tip=start+history[0]@upper_vector+history[1]@lower_vector if history is not None else None
    # Collision-driven wrist corrections can otherwise jump to a distant
    # local minimum in one sample. Bound the correction by the rig's own
    # limb length; a reset or a static pose request has no such history.
    travel=.25*min(np.linalg.norm(upper_vector),np.linalg.norm(lower_vector))
    def limited(target):
        if previous_tip is None:return target
        delta=target-previous_tip;distance=np.linalg.norm(delta)
        return previous_tip+delta*(travel/distance) if distance>travel else target
    def bounded(candidate, fraction=1.):
        if maximum is None:return candidate
        first,second=candidate
        if blend is not None:
            upper,lower,w=blend
            first=mix(upper,first,w)
            second=mix(first@upper.T@lower,second,w)
        return angular_step(history[0],first,maximum*fraction),angular_step(history[1],second,maximum*fraction)
    def direct_reach():
        if motion_state is not None:motion_state.clear()
        return bounded(reach(start,middle,tip,limited(goal),pole,history))
    # Above-neck targets retain the established overhead IK and the engine's
    # head/shoulder constraints. This planner addresses torso and arm crossings.
    neck=mapping.get('neck',mapping['head'])
    up=rotations[mapping['chest']]@np.array((0.,0.,1.))
    if (goal-points[neck])@up>0.:
        return direct_reach()
    capsules={int(c[0]):(np.array(c[1:4]),np.array(c[4:7]),c[7]) for c in joint_contact_rig(key)[3]}
    if not all(j in capsules for j in arm):
        return direct_reach()
    envelopes,samples=joint_contact_pose_geometry(key)
    def visible(slot,role):
        return role==1 or parameters.get(f'mat/{slot}/visible',1.)>.5
    def radius(joint):
        return max([capsules[joint][2]]+[value for slot,role,value in envelopes.get(joint,())
                   if visible(slot,role)])
    trunk=[mapping[name] for name in ('hip','abdomen','abdomen2','chest','neck','head')
           if name in mapping and mapping[name] in capsules]
    torso=[]
    limits={}
    # Include the wrist/palm, as it often overlaps the opposite sleeve in a
    # folded-arm pose. Segment samples extend to the actual bone endpoints.
    segments={a:(np.zeros(3),bind[b]-bind[a]),b:(np.zeros(3),bind[c]-bind[b]),c:capsules[c][:2]}
    posed_cloud=[];rest_cloud=[];cloud_clearance=[]
    reconstruction_spacing=np.clip(np.ptp(bind,axis=0).max()/160.,.004,.016)
    for joint,slot,role,cloud in samples:
        if refine and (joint in trunk or joint in opposite) and visible(slot,role):
            posed_cloud.append((cloud-bind[joint])@rotations[joint].T+points[joint])
            rest_cloud.append(cloud)
            # The reconstructed material surface and the sampled source
            # envelope both have finite spatial support. Reserve that
            # clearance for the hand's small collision primitives.
            spacing=np.clip(radius(joint)/8.,.006,.012)
            cloth_spacing=reconstruction_spacing if role!=1 else 0.
            cloud_clearance.append(np.full(len(cloud),.001+.5*spacing+.65*cloth_spacing))
    sample_limits={}
    if posed_cloud:
        posed_cloud=np.concatenate(posed_cloud);rest_cloud=np.concatenate(rest_cloud)
        cloud_clearance=np.concatenate(cloud_clearance)
        for limb,(x,y) in segments.items():
            rest_distance=segment_distances(rest_cloud,bind[limb]+x,bind[limb]+y)
            # A sleeve is attached at the shoulder. Preserve acceptable rest
            # proximity there, but protect every other sampled surface point.
            sample_limits[limb]=np.minimum(radius(limb)+.001,np.maximum(0.,rest_distance-.0005))
    for joint in trunk:
        x,y,_=capsules[joint];r=radius(joint)
        torso.append((joint,points[joint]+rotations[joint]@x,points[joint]+rotations[joint]@y,r))
        for limb in ((a,b,c) if refine else (a,b)):
            p,q,_=capsules[limb]
            rest=capsule_distance(bind[limb]+p,bind[limb]+q,bind[joint]+x,bind[joint]+y)
            limits[limb,joint]=min(radius(limb)+r,max(0.,rest-.0005))
    opposing=[]
    for joint in opposite if refine else ():
        if joint not in capsules:continue
        x,y,_=capsules[joint]
        opposing.append((joint,points[joint]+rotations[joint]@x,points[joint]+rotations[joint]@y))
        for limb,(p,q) in segments.items():
            rest=capsule_distance(bind[limb]+p,bind[limb]+q,bind[joint]+x,bind[joint]+y)
            limits[limb,joint]=min(radius(limb)+radius(joint),max(0.,rest-.0005))
    # Keep the requested front/back side. A wrist inside a torso capsule has
    # no valid IK solution; project its local target onto that side first.
    hand_radius=radius(c)
    if not torso:
        return direct_reach()
    joint,x,y,_=min(torso,key=lambda item:np.linalg.norm(goal-closest_on_segment(goal,item[1],item[2])))
    front=rotations[joint]@np.array((0.,-1.,0.))
    direction=front if (goal-closest_on_segment(goal,x,y))@front>=0. else -front
    goal=goal.copy()
    for _ in range(4):
        moved=False
        for _,x,y,r in torso:
            offset=goal-closest_on_segment(goal,x,y)
            required=r+hand_radius+.002
            if offset@offset>=required*required:continue
            along=offset@direction
            goal+=direction*(math.sqrt(max(0.,along*along+required*required-offset@offset))-along)
            moved=True
        if not moved:break
    projected_goal=goal.copy()
    goal=limited(goal)

    hand_local=rotations[b].T@rotations[c]

    # A moving wrist and palm can clear the torso while the fingers hook
    # a garment below them. Carry the actual posed digit capsules as a
    # compound part of the IK hand, including curl and grip controls.
    side='r' if c==mapping.get('rHand') else 'l'
    finger_joints=[mapping[name] for digit in DIGITS if digit[0]==side for name in
                  (digit+'1',digit+'2',digit+'3') if name in mapping and mapping[name] in capsules]
    fingers=[];finger_limits=None;hand_extent=0.
    if refine and len(posed_cloud) and finger_joints:
        for joint in dict.fromkeys(finger_joints):
            x,y,r=capsules[joint]
            local_a=rotations[c].T@(points[joint]+rotations[joint]@x-points[c])
            local_b=rotations[c].T@(points[joint]+rotations[joint]@y-points[c])
            rest_a,rest_b=bind[joint]+x,bind[joint]+y
            fingers.append((local_a,local_b,r,rest_a,rest_b))
            hand_extent=max(hand_extent,np.linalg.norm(local_a)+r,np.linalg.norm(local_b)+r)
        # A bounded interactive step cannot reach distant samples. Keep the
        # original source positions alongside the posed points for the
        # anatomical rest-proximity allowance.
        finger_cloud=posed_cloud
        finger_rest=rest_cloud
        finger_clearance=cloud_clearance
        if previous_tip is not None:
            close=np.linalg.norm(posed_cloud-previous_tip,axis=1)<hand_extent+travel+cloud_clearance.max()+.025
            finger_cloud=posed_cloud[close];finger_rest=rest_cloud[close];finger_clearance=cloud_clearance[close]
        if len(finger_cloud):
            finger_limits=np.array([np.minimum(r+finger_clearance,
                np.maximum(0.,segment_distances(finger_rest,rest_a,rest_b)-.0005))
                for _,_,r,rest_a,rest_b in fingers])
            finger_a=np.array([segment[0] for segment in fingers]);finger_b=np.array([segment[1] for segment in fingers])

    def capsule_cloud_depth(x,y,cloud,clearance):
        axes=y-x
        delta=cloud[None,:,:]-x[:,None,:]
        t=np.clip(np.einsum('ksi,ki->ks',delta,axes)/np.maximum(1.e-12,np.einsum('ki,ki->k',axes,axes))[:,None],0.,1.)
        distance=np.linalg.norm(delta-t[:,:,None]*axes[:,None,:],axis=2)
        return float((clearance-distance).max(initial=-np.inf))

    # The bilateral case has a second direction of contact. The current
    # arm's moving sleeve can enter an already positioned opposite hand
    # even when its own fingers avoid the opposite sleeve. Evaluate the
    # moving source clothing against the other hand at the same candidate.
    reverse=[]
    if refine and opposite:
        other_joints=[mapping[name] for digit in DIGITS if digit[0]!=side for name in
                      (digit+'1',digit+'2',digit+'3') if name in mapping and mapping[name] in capsules]
        other=[]
        for joint in dict.fromkeys(other_joints):
            x,y,r=capsules[joint]
            other.append((points[joint]+rotations[joint]@x,points[joint]+rotations[joint]@y,r,bind[joint]+x,bind[joint]+y))
        if other:
            other_a=np.array([segment[0] for segment in other]);other_b=np.array([segment[1] for segment in other])
            margin=travel+max(segment[2] for segment in other)+.02
            lo=np.minimum(other_a.min(axis=0),other_b.min(axis=0))-margin
            hi=np.maximum(other_a.max(axis=0),other_b.max(axis=0))+margin
            for joint,slot,role,cloud in samples:
                if joint not in arm or not visible(slot,role):continue
                if previous_tip is not None:
                    world=(cloud-bind[joint])@rotations[joint].T+points[joint]
                    cloud=cloud[np.all((world>=lo)&(world<=hi),axis=1)]
                if not len(cloud):continue
                spacing=np.clip(radius(joint)/8.,.006,.012)
                cloth_spacing=reconstruction_spacing if role!=1 else 0.
                padding=.001+.5*spacing+.65*cloth_spacing
                clearances=np.array([np.minimum(r+padding,np.maximum(0.,segment_distances(cloud,rest_a,rest_b)-.0005))
                                     for _,_,r,rest_a,rest_b in other])
                reverse.append((joint,cloud-bind[joint],clearances))

    def digit_deficit(first,second):
        middle=start+first@upper_vector;wrist=middle+second@lower_vector
        rotation=second@hand_local
        depth=-np.inf
        if finger_limits is not None:
            x=finger_a@rotation.T+wrist;y=finger_b@rotation.T+wrist
            depth=capsule_cloud_depth(x,y,finger_cloud,finger_limits)
        if reverse:
            surface_pose={a:(start,first),b:(middle,second),c:(wrist,rotation)}
            for joint,cloud,clearance in reverse:
                origin,orientation=surface_pose[joint]
                depth=max(depth,capsule_cloud_depth(other_a,other_b,cloud@orientation.T+origin,clearance))
        return depth

    def digit_clearance(first,second):
        return max(0.,digit_deficit(first,second))

    def score(first,second,digit_depth=None):
        middle=points[a]+first@(bind[b]-bind[a]);wrist=middle+second@(bind[c]-bind[b]);error=0.
        parts=((a,points[a],first),(b,middle,second),(c,wrist,second@hand_local))
        for limb,origin,rotation in (parts if refine else parts[:2]):
            # Fit against both the proxy and the actual rest-space surface
            # samples, using the full segment for the latter. This covers
            # lateral chest fabric and the near-elbow part of a sleeve.
            x,y,_=capsules[limb];x=origin+rotation@x;y=origin+rotation@y
            for joint,p,q,_ in torso:
                penetration=max(0.,limits[limb,joint]-capsule_distance(x,y,p,q))
                error+=penetration*penetration
            sx,sy=segments[limb];sx=origin+rotation@sx;sy=origin+rotation@sy
            if limb in sample_limits:
                depth=np.maximum(0.,sample_limits[limb]-segment_distances(posed_cloud,sx,sy))
                error+=float(depth.max(initial=0.)**2+np.sum(depth*depth)/max(1,np.count_nonzero(depth)))
            for joint,p,q in opposing:
                penetration=max(0.,limits[limb,joint]-capsule_distance(sx,sy,p,q))
                error+=penetration*penetration
        error+=(digit_clearance(first,second) if digit_depth is None else digit_depth)**2
        return error

    if maximum is not None:
        # Evaluate the actual bounded rotations against the collision
        # geometry of the other arm. A merit-decreasing step also makes a
        # fixed editable wrist target converge instead of alternating
        # between two collision corrections every frame.
        # Retain the tangential components of the editable target while
        # permitting clearance along its original approach normal. When
        # the arms cross, that clearance permits the wrist to move around
        # the opposite sleeve before returning towards the torso.
        def merit(candidate,digit_depth):
            first,second=candidate
            wrist=start+first@upper_vector+second@lower_vector
            difference=wrist-projected_goal
            normal=float(difference@direction)
            tangent=difference-normal*direction
            return 3.*score(first,second,digit_depth)+4.*float(tangent@tangent)+.15*normal*normal
        # A local target may be delayed briefly to keep its entire hand
        # clear of the material. Prefer a collision-free candidate, then
        # minimize target error within that feasible set.
        def ranking(candidate):
            endpoint_depth=digit_clearance(*candidate)
            depth=endpoint_depth
            if (finger_limits is not None or reverse) and depth<.001:
                depth=max(depth,digit_clearance(mix(history[0],candidate[0],.5),mix(history[1],candidate[1],.5)))
            return max(0.,depth-.0005),merit(candidate,endpoint_depth)
        best=history;best_rank=ranking(history)
        available=max(radius(b)+hand_radius,hand_extent)
        for offset in (0.,.5*available,available,1.5*available):
            target=limited(projected_goal+direction*offset)
            axis=normalized(target-start)
            bend=history[0]@upper_vector
            bend-=axis*(bend@axis)
            if np.linalg.norm(bend)<1e-8:bend=pole-axis*(pole@axis)
            if np.linalg.norm(bend)<1e-8:bend=np.cross(axis,I[np.argmin(abs(axis))])
            bend=normalized(bend);perpendicular=np.cross(axis,bend)
            for angle in (0.,10.,-10.,30.,-30.,60.,-60.,90.,-90.):
                rad=math.radians(angle)
                solution=reach(start,middle,tip,target,bend*math.cos(rad)+perpendicular*math.sin(rad),history)
                for fraction in (1.,.5,.25):
                    candidate=bounded(solution,fraction)
                    rank=ranking(candidate)
                    if rank[0]<best_rank[0]-1.e-5 or (abs(rank[0]-best_rank[0])<=1.e-5 and rank[1]<best_rank[1]-1.e-8):
                        best,best_rank=candidate,rank
        # A locally clear hand can be trapped in front of an opposing
        # sleeve: every direct step towards its target crosses the sleeve,
        # while retreating has a temporary Cartesian cost. Find a bounded
        # clearance-increasing waypoint before resuming direct tracking.
        def tangent_error(candidate):
            wrist=start+candidate[0]@upper_vector+candidate[1]@lower_vector
            error=wrist-projected_goal
            return np.linalg.norm(error-direction*(error@direction))
        remaining=tangent_error(history)
        original_deficit=digit_deficit(*history)
        stalled=(remaining>.5*hand_radius and remaining-tangent_error(best)<.1*travel and
                 math.isfinite(original_deficit) and digit_deficit(*best)>=original_deficit-.001)
        elbow_motion=np.linalg.norm((best[0]-history[0])@upper_vector)
        wrist_motion=np.linalg.norm((best[0]-history[0])@upper_vector+(best[1]-history[1])@lower_vector)
        hand_motion=hand_extent*np.linalg.norm(best[1]-history[1])
        stationary=max(elbow_motion,wrist_motion,hand_motion)<max(.001,.04*travel)
        if motion_state is not None:
            # A single frame of low tangential progress is normal when
            # another limb moves. Require persistent obstruction before
            # opening a detour, and keep an active detour until direct
            # tracking makes progress again.
            motion_state['stagnant']=min(2,motion_state.get('stagnant',0)+1) if stalled and stationary else 0
            if not stalled:motion_state['detour']=False
            last_goal=motion_state.get('goal')
            fixed_goal=last_goal is not None and np.linalg.norm(authored_goal-np.asarray(last_goal))<.0005
            motion_state['goal']=authored_goal.tolist()
            # The collision-adjusted depth is free along the approach
            # normal. Once the tangential hand target is satisfied within
            # the articulated contact tolerance, retain a clear pose at a
            # fixed target instead of alternating depth corrections.
            tolerance=.07*(np.linalg.norm(upper_vector)+np.linalg.norm(lower_vector))
            normal_offset=abs((previous_tip-projected_goal)@direction)
            if (fixed_goal and remaining<=tolerance and normal_offset>.5*hand_radius and original_deficit<=.0005 and
                    tangent_error(best)<=tolerance and score(*history,0.)<=score(*best,0.)+1.e-6):
                motion_state['stagnant']=0;motion_state['detour']=False
                return history
        # When both hands have local targets, let the other arm finish an
        # advancing move before taking a detour. Only one arm owns a new
        # waypoint when the pair is mutually obstructed.
        partner_stalled=partner_state is None or (partner_state.get('stagnant',0)>=2 and not partner_state.get('detour'))
        if stalled and motion_state is not None and (motion_state.get('detour') or (motion_state['stagnant']>=2 and partner_stalled)):
            side_axis=rotations[mapping['chest']]@np.array((1.,0.,0.))
            outward=side_axis if (start-points[mapping['chest']])@side_axis>=0. else -side_axis
            original_arm=score(*history,0.)
            waypoint=None;best_deficit=original_deficit
            for heading in (direction,up,-up,outward,normalized(direction+up),
                            normalized(direction-up),normalized(direction+outward),np.zeros(3)):
                target=previous_tip+heading*travel
                axis=normalized(target-start)
                bend=history[0]@upper_vector
                bend-=axis*(bend@axis)
                bend=normalized(bend) if np.linalg.norm(bend)>1.e-8 else normalized(np.cross(axis,I[np.argmin(abs(axis))]))
                perpendicular=np.cross(axis,bend)
                for angle in (0.,30.,-30.,60.,-60.,90.,-90.):
                    rad=math.radians(angle)
                    candidate=bounded(reach(start,middle,tip,target,bend*math.cos(rad)+perpendicular*math.sin(rad),history))
                    deficit=digit_deficit(*candidate)
                    if deficit>=best_deficit-.0005:continue
                    if score(*candidate,0.)>original_arm+1.e-6:continue
                    middle_deficit=digit_deficit(mix(history[0],candidate[0],.5),mix(history[1],candidate[1],.5))
                    if middle_deficit>max(.0005,original_deficit)+1.e-5:continue
                    waypoint,best_deficit=candidate,deficit
            if waypoint is not None:
                best=waypoint
                motion_state['detour']=True
        return best

    def search(target):
        first,second=reach(start,middle,tip,target,pole)
        best=first,second;best_error=score(first,second)
        if best_error<=1e-10:return best,best_error
        axis=normalized(target-start)
        bend=pole-axis*(pole@axis)
        if np.linalg.norm(bend)<1e-8:bend=np.cross(axis,I[np.argmin(abs(axis))])
        bend=normalized(bend);perpendicular=np.cross(axis,bend)
        # Try the same wrist target with nearby elbow planes, in preference order.
        for angle in (30,-30,60,-60,90,-90,120,-120,150,-150,180):
            radians=math.radians(angle)
            first,second=reach(start,middle,tip,target,bend*math.cos(radians)+perpendicular*math.sin(radians))
            error=score(first,second)
            if error<best_error:
                best=first,second;best_error=error
                if error<=1e-10:break
        return best,best_error

    prior_error=score(*prior) if prior is not None else float('inf')
    if prior_error<=1.e-6:return prior
    best,error=search(goal)
    # If every elbow plane still intersects the clothed torso, slide an
    # editable local wrist along its original approach side by the measured
    # penetration, bounded by the hand and forearm's own thickness.
    available=radius(b)+hand_radius
    for _ in range(2):
        if error<=1e-10 or available<=0.:break
        advance=min(available,math.sqrt(error));available-=advance
        candidate=goal+direction*advance
        solution,residual=search(candidate)
        if residual>=error:break
        goal=candidate;best,error=solution,residual
    if prior is not None:
        # The editable target has a physical meaning too. Do not trade a
        # substantial wrist movement for a negligible clearance improvement.
        def wrist(candidate):
            return start+candidate[0]@(bind[b]-bind[a])+candidate[1]@(bind[c]-bind[b])
        shift=wrist(best)-wrist(prior)
        if prior_error<=error+.5*float(shift@shift)+1.e-8:
            return prior
    return best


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


def solve(key,p,view=None,config=None,previous=None,time_step=1./60,motion_state=None):
    info,bind,parents,order,ids=rig_info(key)
    mapped=info['mapping']
    n=len(bind)
    continuous=previous is not None and previous.shape==(n,19) and time_step>0. and math.isfinite(time_step)
    if motion_state is not None and not continuous:motion_state.clear()
    previous_rot=previous[:,:12].reshape(-1,3,4)[:,:,:3].astype(float) if continuous else None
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
        from portrait_rig import indices,look,face_values,face_actions
        bones=indices(info)
        yaw,pitch,converge=look(p,config)
        if config['switch']['eye'] and config['support']['bones']:
            for eye,offset in [('leye',-converge),('reye',converge)]:
                j=bones[eye]
                rot[j]=rotate(-pitch,0.,yaw+offset)@rot[j]
        if 'lowerjaw' in bones:
            j=bones['lowerjaw']
            rot[j]=rotate(9.*face_values(info,config,p)[0][0]+18.*face_actions(info,p,config)[0][10])@rot[j]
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
    reference=absrot.copy()
    def arm_history(a,b):
        if previous_rot is None:return None
        chest=mapped['chest']
        transport=absrot[chest]@previous_rot[chest].T
        return proper_rotation(transport@previous_rot[a]),proper_rotation(transport@previous_rot[b])
    local_arms=[]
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
        if i<2 and p[flag]==1 and p['collisions']:
            local_arms.append((i,(a,b,c),goal,pole,w))
            if continuous:
                # Start with both actual previous limb poses. Resolve each
                # bounded step against the other arm's committed pose.
                first,second=arm_history(a,b)
                overrides[a]=first,1.;overrides[b]=second,1.
                continue
            first,second=local_arm_reach(key,mapped,bind,points,absrot,(a,b,c),goal,pole,p,refine=False)
        else:
            first,second=reach(points[a],points[a]+bind[b]-bind[a],points[a]+bind[c]-bind[a],goal,pole)
        overrides[a]=first,w
        overrides[b]=second,w
        if i>1:overrides[c]=rot[c],w
    propagate()
    # Local hands share the same torso and the opposite arm. Solve the world
    # and prop constraints first, then revisit both local arms against the
    # actual solution of the other limb. Preserve a better previous candidate.
    for iteration in range(1 if continuous else (2 if len(local_arms)>1 else 1)):
        for i,arm,goal,pole,w in local_arms:
            a,b,c=arm;other=ids[3+3*(1-i):6+3*(1-i)]
            prior=(overrides[a][0],overrides[b][0])
            if continuous:
                maximum=min(math.pi,math.radians(360.)*time_step)
                first,second=local_arm_reach(key,mapped,bind,points,absrot,arm,goal,pole,p,other,prior,
                     history=arm_history(a,b),maximum=maximum,blend=(reference[a],reference[b],w),
                     motion_state=motion_state.setdefault(TIP[i],{}) if motion_state is not None else None,
                     partner_state=motion_state.setdefault(TIP[1-i],{}) if motion_state is not None and len(local_arms)>1 else None)
                overrides[a]=first,1.;overrides[b]=second,1.
            else:
                first,second=local_arm_reach(key,mapped,bind,points,absrot,arm,goal,pole,p,other,prior)
                overrides[a]=first,w;overrides[b]=second,w
            propagate()
    if motion_state is not None:
        active={TIP[i] for i,_,_,_,_ in local_arms}
        for limb in tuple(motion_state):
            if limb not in active:motion_state.pop(limb)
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
        from portrait_rig import face_values,face_actions
        extra=face_values(info,config,p)[1]
        for name,value in face_actions(info,p,config)[1].items():extra[name]=extra.get(name,0.)+value
        for j,m in enumerate(info['morphs']):
            if m['name'] in extra:morph[j]=np.clip(morph[j]+extra[m['name']],m['min'],m['max'])
    return morph


@lru_cache(maxsize=64)
def publish_native_skeleton(key):
    """Publish the bind data required by CryAnimation's in-memory importer."""
    info,_,_,_,_=rig_info(key)
    bones=info['bones']
    morphs=info['morphs']
    data=bytearray(struct.pack('<4sII',b'VSN1',len(bones),len(morphs)))
    def name(value):
        encoded=value.encode('utf8')
        if not 0<len(encoded)<=512 or b'\0' in encoded:
            raise ValueError('Invalid runtime joint or morph name')
        data.extend(struct.pack('<H',len(encoded)))
        data.extend(encoded)
    for bone in bones:
        name(bone['name'])
        data.extend(struct.pack('<i3f',bone['parent'],*bone['pivot']))
    for morph in morphs:
        name(morph['name'])
    path=DEST/(key+'.vsn')
    if not path.exists() or path.read_bytes()!=data:
        with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as output:
            output.write(data)
        Path(output.name).replace(path)
    return path


def packet(key,p,view,config=None,history=None,time_step=1./60):
    if not key:
        if history is not None:history.clear()
        return struct.pack('<32sIII',b'',0,0,0)
    info,_,_,_,ids=rig_info(key)
    publish_native_skeleton(key)
    prepare_collision_roles(key)
    from joint_contacts import prepare_joint_contacts
    prepare_joint_contacts(key)
    groups,frame,morph,_=p.get('_cached',((),None,None,None))
    previous=history.get('frame') if history is not None and history.get('key')==key else None
    motion_state=history.setdefault('motion_state',{}) if history is not None else None
    if 'bones' not in groups:frame=solve(key,p,view,config,previous,time_step,motion_state)
    elif motion_state is not None:motion_state.clear()
    if history is not None:history.update(key=key,frame=frame.copy())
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
