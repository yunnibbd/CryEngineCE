import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import *

out = QA/'verification'/('replay-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
d=Document()
d.chair('A')
d.state['view']['chairX'] -= .085
d.state['B'].update(headYaw=8,smile=.4)
d.state['view']['yaw']=6
d.data['duration']=2.
d.key(0.)
d.state['view'].update(chairX=-1.19,yaw=-8)
d.state['B'].update(raiseL=.88,smile=.96)
d.state['0']['level']=2.48
d.key(1.)
d.state['view'].update(chairX=-1.285,yaw=6)
d.state['B'].update(raiseL=0,smile=.4)
d.state['0']['level']=3
d.key(2.)
d.data['events']=[[1.,'B','jumper',0],[2.,'B','jumper',1]]
d.evaluate(0)
path=out/'replay.vstudio'
d.save(path)
original=copy.deepcopy(d.data)
for _ in range(100):
    d=Document()
    d.load(path)
    assert d.data==original
    d.save(path)
print('100 document round trips OK')
all_results=[]
for j in range(2):
    d=Document()
    d.load(path)
    rt=Runtime(d.state,test=True)
    print('launch',rt.proc.pid,rt.log,flush=True)
    try:
        rt.wait(90)
        row={}
        for step,t in enumerate([0,1,2,1,0]):
            d.evaluate(t)
            rt.reset+=1
            rt.image=100+j*10+step
            rt.send(d.state)
            s=rt.wait(32,True)
            row[step]=s
            (out/f'process{j}-frame{step}.jpg').write_bytes((rt.capture_file()).read_bytes())
            assert math.dist(s['hands'][0],[d.state['view']['chairX'],-.222,1.11])<.002
            if step>2:
                assert math.dist(s['hands'][0],row[4-step]['hands'][0])<.0001
            if j:
                assert math.dist(s['hands'][0],all_results[0][step]['hands'][0])<.0001
        d.state['A'].update(headYaw=40,crouch=.6)
        rt.send(d.state)
        transient=rt.wait(2)['motion']
        settled=rt.wait(98)['motion']
        assert min(transient)>.025 and max(settled)<.01,(transient,settled)
        row['transient'],row['settled']=transient,settled
        print('motion',transient,settled,flush=True)
        all_results.append(row)
        atomic(out/'status.json',all_results)
    finally:
        rt.send(d.state,quit=True)
        print('exit',rt.proc.wait(20),flush=True)
print('replay OK')
