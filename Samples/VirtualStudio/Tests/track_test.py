import json
from pathlib import Path
import sys,tempfile,math,copy
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document, scene, LIBRARY, QA
from tracks import EASING
from character import CHANNEL, match_preset, SHAPES, PAIRS
from manipulators import move_objects,copy_state
from scene_packs import deps
import clips
d=Document()
s=d.state
s['view']['yaw']=170
d.key(0,'camera')
s['view']['yaw']=-170
d.key(2,'camera')
s['B'].update(jumper=2,hair=3,pants=1,shoes=1)
d.key(0,'B.look')
s['B'].update(jumper=3)
d.key(2,'B.look')
s['B']['smile']=0
d.key(0,'B.face')
s['B']['smile']=1
d.key(1,'B.face')
d.set_event(1,'0','enabled',0)
d.movement('squat','A')
d.evaluate(1)
assert abs(s['view']['yaw'])==180 and s['A']['crouch']==1 and s['B']['jumper']==2 and s['B']['smile']==1 and not s['0']['enabled']
d.evaluate(2)
assert s['B']['jumper']==3
d.evaluate(.25)
assert s['0']['enabled'] and s['B']['jumper']==2
for mode,result in [('smooth',.15625),('linear',.25),('hold',0),('in',.0625),('out',.4375)]:
    d.data['modes']['B.face']=mode
    d.evaluate(.25)
    assert abs(s['B']['smile']-result)<.00001
d.data['muted']=['B.face']
d.evaluate(.75)
assert abs(s['B']['smile']-.4375)<.00001
d.data['muted']=[]
d.paste(.5,d.copy_frame(1,'B.face'),'B','C')
d.evaluate(.5)
assert s['C']['smile']==1
assert 'look_3211.cdf' in deps(d.data) and 'look_3311.cdf' in deps(d.data)
d.key(.5,'A.body')
d.paste(.7,d.copy_frame(.5,'A.body'),remove='0.500',track='A.body')
assert d.nearest(.7,'A.body') and d.nearest(.5,'C.face')
d.undo()
assert d.nearest(.5,'A.body')
d.undo(True)
assert d.nearest(.7,'A.body')
d.clear('C.face')
assert not d.selected_keys('C.face') and d.selected_keys('B.face')
d.undo()
other=Document()
other.movement('walk','A')
before=copy.deepcopy(d.state['B'])
d.merge(other,'A','D')
d.evaluate(1)
assert d.state['D']['visible']==1 and d.state['D']['y']==-.55 and d.state['B']['jumper']==2
initial=copy_state(d.state)
move_objects(d.state,initial,{'A','D'},.2,.3,37)
def dist(s):
    return math.dist([s['A'][k] for k in 'xy'],[s['D'][k]for k in 'xy'])
assert abs(dist(initial)-dist(d.state))<.00002
with tempfile.TemporaryDirectory() as folder:
    p=Path(folder)/'saved.vstudio'
    d.save(p)
    doc2=Document()
    doc2.load(p)
    for t in [0,.1,.7,2.1,1,.5]:
        d.evaluate(t)
        doc2.evaluate(t)
        assert d.state==doc2.state
    old=LIBRARY/'Examples/Studio.vstudio'
    if old.exists():
        original=old.read_bytes()
        doc2.load(old)
        assert doc2.data['schema']==2 and original==old.read_bytes()
        doc2.evaluate(1)
        assert doc2.state['A']['material']==0 and doc2.state['A']['adaptive']==1 and set(doc2.state['A'])==set(scene()['A'])
        assert all(not doc2.state['A'][k] for k in ('solid','triangles','strands','kit','form'))
    doc2.state['A'].update(kit=3,form=10,material=2,solid=1,triangles=1,strands=0)
    doc2.key(0,'A.look')
    doc2.key(0,'A.physics')
    doc2.state['A'].update(kit=12,form=12,material=1,solid=0,triangles=0,strands=1)
    doc2.key(.25,'A.look')
    doc2.key(.25,'A.physics')
    doc2.save(p)
    doc2.load(p)
    for at,expected in ((.1,(3,10,1,1,0,2)),(.25,(12,12,0,0,1,1)),(.1,(3,10,1,1,0,2))):
        doc2.evaluate(at)
        assert tuple(doc2.state['A'][k]for k in ('kit','form','solid','triangles','strands','material'))==expected
a=Document()
a.movement('wave','B')
clip=clips.extract(a,'B')
q=Document()
q.state['A']['jumper']=3
q.state['A']['x']=1.2
clips.insert(q,'A',clip,.2,speed=2,reverse=True,mirrored=True)
q.evaluate(.7)
assert q.state['A']['raiseL']==1 and q.state['A']['raiseR']==0
assert q.state['A']['jumper']==3 and q.state['A']['x']==1.2
q.undo()
assert not q.data['keys']
a=Document()
a.movement('walk','A')
walking=clips.extract(a,'A')
q.state['A']['y']=2.3
clips.insert(q,'A',walking,0)
q.evaluate(2)
assert math.isclose(q.state['A']['y'],1.2)
assert len(SHAPES)==216 and len(PAIRS)>=38
listing=json.loads((QA/'catalogue.json').read_text())
presets=[match_preset(p) for p in listing['presets']]
assert all(set(fields)<=scene()['A'].keys() for fields,_,_ in presets)
print('PASS tracks, event reverse, clip overlay, copy, merge, legacy, package refs, presets',len(presets))
