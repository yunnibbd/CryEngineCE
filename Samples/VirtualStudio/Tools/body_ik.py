"""Multi-target reach pass. Solve root translation before the native limb solve."""
import math
from manipulators import transform,pin,LIMBS,WORLD
from rig import TIP
from world import position


def reach(p,links,actors,locks,rig_key=None):
    # Authored FK is the prior. Limit the pelvis displacement and keep pinned
    # ankles in reach as the hands move. Do not integrate on top of last frame.
    goals={}
    for i,(prefix,flag) in enumerate(LIMBS):
        if p[flag]==WORLD[i] and p['mix/'+TIP[i]]>0:
            goals[i]=transform(p,[p[prefix+k] for k in 'XYZ'],False)
    centers=[(-.14,.05,1.469),(.14,.05,1.469),(-.085,-.001,.98),(.085,-.001,.98)]
    pivots={'hip':(0.,0.,1.056),'chest':(0.,0.,1.28),'head':(0.,0.,1.622),
            'rFoot':(-.109,.027,.064),'lFoot':(.109,.027,.064)}
    if rig_key:
        from rig_asset import load_asset
        info=load_asset(rig_key)
        for name in pivots:
            if name in info['mapping']:pivots[name]=info['bones'][info['mapping'][name]]['pivot']
        for i,name in enumerate(('rShldr','lShldr','rThigh','lThigh')):
            if name in info['mapping']:centers[i]=info['bones'][info['mapping'][name]]['pivot']
    d=[0.,p['balance']+.11*p['crouch'],-.31*p['crouch']]
    hip_target=None
    for joint,key in [('hip','hip'),('chest','chest'),('head','head')]:
        if key not in links or joint in locks:continue
        link=links[key]
        dst=actors[link['target']]
        if not dst['visible']:continue
        x,y,z=transform(p,position(dst,link['offset']),False)
        if key=='hip':
            pivot=pivots['hip']
            d=[x-pivot[0],y-pivot[1],z-pivot[2]]
            hip_target=d[:]
            # A low seat needs root displacement as well as flexed knees.
            # Preserve authored foot anchors and pin neutral feet for a newly
            # seated character so the additional root motion bends the legs.
            if d[2]<-.31:
                for i,name in enumerate(('rFoot','lFoot'),2):
                    if not p[LIMBS[i][1]] and p['mix/'+name]>0:
                        pin(p,i,transform(p,pivots[name],True),True)
            continue
        hip=pivots['hip'][2]
        length=pivots[key][2]-hip
        pitch=math.degrees(math.atan2(d[1]-y,max(.07,z-d[2]-hip)))
        roll=math.degrees(math.atan2(x-d[0],max(.07,z-d[2]-hip)))
        p['lean']=max(-45,min(45,pitch))
        p['fk/abdomenY']=max(-32,min(32,roll))
        d[2]=z-hip-length*math.cos(math.radians(p['lean']))*math.cos(math.radians(p['fk/abdomenY']))
    if 'hip' in locks:return
    for _ in range(6):
        for i,goal in goals.items():
            vec=[a-b-h for a,b,h in zip(goal,centers[i],d)]
            length=math.hypot(*vec)
            excess=length-(.570 if i<2 else .923)
            if excess>0:
                weight=p['mix/'+TIP[i]]*(.7 if i<2 else 1.)
                d=[a+weight*b*excess/length for a,b in zip(d,vec)]
            d=[max(-.21,min(.21,d[0])),max(-.2,min(.28,d[1])),max(-.31,min(.01,d[2]))]
    p['x'],p['y'],_=transform(p,(d[0],0,0),True)
    p['crouch']=max(0,min(1,-d[2]/.31))
    p['balance']=max(-.2,min(.2,d[1]-.11*p['crouch']))
    if hip_target is not None:
        p['z']+=(hip_target[2]+.31*p['crouch']-.012*p['breath'])*p['size']
