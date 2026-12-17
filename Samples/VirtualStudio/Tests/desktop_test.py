"""Local integration run. Compare telemetry from the live character skeleton with the requested pose."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import *

report = QA/'verification'/('desktop-'+time.strftime('%H%M%S'))
report.mkdir(parents=True)
doc = Document()
log = {}
rt = Runtime(doc.state, test=True)
print(report, rt.proc.pid, rt.log, flush=True)
def take(label):
    rt.image += 1
    rt.send(doc.state)
    s=rt.wait(36,True)
    (report/(label+'.jpg')).write_bytes((rt.capture_file()).read_bytes())
    log[label]=s
    print(label, 'hand',*[round(x,4) for x in s['hands'][0]], 'foot',round(s['feet'][0][2],5),flush=True)
    atomic(report/'status.json',log)
    return s

try:
    rt.wait(110)
    start=take('start')
    doc.chair('A')
    chair=take('chair')
    doc.checkpoint()
    doc.state['view']['chairX']-=.085
    moved=take('moved')
    doc.remove_chair()
    gone=take('removed')
    doc.undo()
    restored=take('restored')
    doc.save(report/'chair.vstudio')
    doc.state['view'].update(carX=0,carY=1,carVisible=1,yaw=10,distance=6.0,pitch=9)
    doc.state['B']['visible']=0
    doc.state['A'].update(x=-1.3,follow=0)
    take('sedan')
    doc=Document()
    doc.state['A'].update(jumper=1,skin=.7,tintG=.36,tintB=.3,blink=1,smile=.9)
    doc.state['B'].update(jumper=0,tintR=.9,tintG=.65,headYaw=15)
    take('materials')
    doc.state['A'].update(hair=2,blink=0,skin=1)
    doc.state['B'].update(hair=3,headYaw=0)
    take('hair')
    doc.state['A'].update(jumper=0,hair=3)
    doc.state['B'].update(jumper=1,hair=2)
    take('swap-hair')
    doc=Document()
    for action in ('walk','wave','squat'):
        doc=Document()
        doc.movement(action,'A')
        doc.evaluate(1 if action!='walk' else .75)
        take(action)
    for n, l in enumerate(['LightFrontLeft','LightFrontRight','LightBack']):
        src=next(k for k in json.loads((QA/'catalogue.json').read_text())['lights'] if k['name']==l)
        doc.state[str(n)]=dict(zip(LIGHT,src['xyz']+[src['intensity']]+src['rgb']+[1]))
    doc.state['3']['enabled']=0
    take('lights')
    doc.save(report/'scene.vstudio')
    doc=Document()
    doc.load(report/'chair.vstudio')
    opened=take('reopen')
    def delta(a,b):return math.dist(a['hands'][0],b['hands'][0])
    print('error mm',1000*math.dist(chair['hands'][0],[-1.2,-.222,1.11]),'move',delta(moved,chair),'undo',delta(moved,restored),'reload',delta(moved,opened))
    assert math.dist(chair['hands'][0],[-1.2,-.222,1.11])<.002
    assert abs(delta(moved,chair)-.085)<.002
    assert delta(moved,gone)>.03 and delta(moved,restored)<.002 and delta(moved,opened)<.002
finally:
    rt.send(doc.state,quit=True)
    print('exit',rt.proc.wait(16))
