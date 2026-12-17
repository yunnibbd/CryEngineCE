"""Multi-target reach pass. Solve root translation before the native limb solve."""
import math
from manipulators import transform,LIMBS,WORLD
from rig import TIP
from world import position


def reach(p,links,actors,locks):
    # Authored FK is the prior. Limit the pelvis displacement and keep pinned
    # ankles in reach as the hands move. Do not integrate on top of last frame.
    goals={}
    for i,(prefix,flag) in enumerate(LIMBS):
        if p[flag]==WORLD[i] and p['mix/'+TIP[i]]>0:
            goals[i]=transform(p,[p[prefix+k] for k in 'XYZ'],False)
    centers=[(-.14,.05,1.469),(.14,.05,1.469),(-.085,-.001,.98),(.085,-.001,.98)]
    d=[0.,p['balance']+.11*p['crouch'],-.31*p['crouch']]
    for joint,key,height in [('hip','hip',1.056),('chest','chest',1.28),('head','head',1.622)]:
        if key not in links or joint in locks:continue
        link=links[key]
        dst=actors[link['target']]
        if not dst['visible']:continue
        x,y,z=transform(p,position(dst,link['offset']),False)
        if key=='hip':
            d=[x,y,z-height]
            continue
        length=height-1.056
        pitch=math.degrees(math.atan2(d[1]-y,max(.07,z-d[2]-1.056)))
        roll=math.degrees(math.atan2(x-d[0],max(.07,z-d[2]-1.056)))
        p['lean']=max(-45,min(45,pitch))
        p['fk/abdomenY']=max(-32,min(32,roll))
        d[2]=z-1.056-length*math.cos(math.radians(p['lean']))*math.cos(math.radians(p['fk/abdomenY']))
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
