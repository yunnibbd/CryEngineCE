"""Run against the current desktop project without creating or touching any user work."""
import math
import json
from pathlib import Path
import sys
import time
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document, Runtime, QA, atomic
from manipulators import pin,transform,move_objects,copy_state,TIPS
from character import SHAPES

out = QA / 'verification' / ('constraints-'+time.strftime('%H%M%S'))
out.mkdir()
doc=Document()
p=doc.state['A']
p.update(crouch=.25,pants=1,jumper=2,hair=3,shoes=1)
p[SHAPES[38]]=.35
p[SHAPES[150]]=.42
goals=[(-.32,-.175,1.112),(.32,-.185,1.12),(-.11,.025,.064),(.11,.026,.064)]
for i,v in enumerate(goals):pin(p,i,transform(p,v,True),True)
ref=[transform(p,v,True) for v in goals]
saved=out/'limits.vstudio'
doc.save(saved)
print('out',out,flush=True)
evidence=[]
for iteration in range(2):
    doc.load(saved)
    rt=Runtime(doc.state,test=True)
    print(rt.log,rt.proc.pid,flush=True)
    try:
        rt.wait(85)
        readings=[]
        for step in [0,1,2,3]:
            d=doc.state
            p=d['A']
            if step==1:
                move_objects(d,copy_state(d),{'A'},.030,.008)
                p.update(angle=6)
            if step==2:
                p.update(jumper=3,shoes=0,lean=4,turn=5,eyeYaw=5)
            if step==3:
                p.update(jumper=0,hair=2,pants=2,x=-.9,angle=-3,turn=0,lean=0)
            rt.send(d)
            rt.wait(16)
            positions=rt.joints('A')
            errors=[round(math.dist(positions[joint],goal)*1000,5) for joint,goal in zip(TIPS,ref)]
            lengths=[math.dist(positions[start],positions[end]) for start,end in
                     [(3,4),(4,5),(6,7),(7,8),(9,10),(10,11),(12,13),(13,14)]]
            readings.append({'error_mm':errors,'lengths':lengths})
            print(step,errors,flush=True)
        p.update(handX=-3,handZ=1.8)
        rt.send(d);rt.wait(15)
        joints=rt.joints('A')
        reach=math.dist(joints[3],joints[5])
        assert reach<=sum(readings[0]['lengths'][:2])+.0001
        assert abs(reach-sum(readings[0]['lengths'][:2]))<.001
        assert max(abs(l-r) for row in readings for l,r in zip(row['lengths'],readings[0]['lengths']))<.0001
        evidence.append(readings)
        atomic(out/'results.json',evidence)
        assert max(max(row['error_mm'])for row in readings)<1
    finally:
        rt.send(doc.state,quit=True)
        print('exit',rt.proc.wait(18))
print('PASS four world targets, joint lengths, overshoot clamp, reopen')
