import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import *
from export_video import render
folder=LIBRARY/'Examples'
folder.mkdir(exist_ok=True,parents=True)
doc=Document()
doc.chair('A')
doc.state['B'].update(hair=2)
doc.state['A'].update(smile=.3,headYaw=6)
doc.state['view'].update(distance=3.55,yaw=-4,pitch=4,z=.96)
doc.data['duration']=4.
for i in range(9):
    t=i/2
    wave=math.sin(t*math.pi/4)**2
    doc.state['view'].update(chairX=-1.2-wave*.09,yaw=-4+8*wave)
    doc.state['A'].update(headYaw=6+20*wave,smile=.3+.4*wave)
    doc.state['B'].update(raiseL=.92*wave,smile=.2+.65*wave,headYaw=-24*wave,grip=.22*wave)
    doc.key(t)
doc.evaluate(0)
demo=folder/'Studio.vstudio'
doc.save(demo)
for action in ['walk','squat','wave']:
    sample=Document()
    sample.movement(action,'A')
    sample.save(folder/(action+'.vstudio'))
if '--video' in sys.argv:
    render(demo,folder/'Studio.mp4')
