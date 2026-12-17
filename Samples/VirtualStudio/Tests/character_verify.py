"""Verify late morph slots, character isolation and wardrobe changes without opening the editor."""
import json
import sys
import shutil
import time
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import QA, Document, Runtime, atomic
from character import SHAPES, CHANNELS, match_preset

output=QA/'verification'/('character-'+time.strftime('%H%M%S'))
output.mkdir(parents=True)
print(output,flush=True)
catalog=json.loads((QA/'catalogue.json').read_text(encoding='utf-8'))
presets=[]
for item in catalog['presets']:
    values, skipped, clipped=match_preset(item)
    presets.append(dict(name=item['name'],kind=item['kind'],changes=len(values),unmatched=skipped,limited=clipped))
atomic(output/'mapping.json',presets)
images={}
for cpu in (False,True):
    d=Document()
    s=d.state
    s['view'].update(x=s['A']['x'],z=1.62,distance=.69,pitch=0)
    rt=Runtime(s,test=True,cpu=cpu,fixed=True)
    mode='cpu' if cpu else 'gpu'
    print(mode,rt.proc.pid,rt.log,flush=True)
    def sample(name):
        rt.send(s)
        rt.wait(55)
        rt.image+=1
        rt.send(s)
        rt.wait(30,shot=True)
        path = shutil.copyfile(rt.capture_file(),output/f'{mode}-{name}.jpg')
        with Image.open(path) as img:
            images[mode,name]=np.array(img.convert('RGB'),float)
    try:
        rt.wait(180)
        sample('base')
        sample('repeat')
        s['A'][SHAPES[140]]=1
        sample('mouth')
        s['A'][SHAPES[140]]=0
        sample('reset')
        s['A'][SHAPES[140]]=1
        sample('mouth_again')
        s['A'].update(jumper=2,hair=1,pants=2,shoes=1)
        sample('switched')
        sample('switched_again')
        s['A'][SHAPES[140]]=0
        sample('switched_reset')
        s['A'][SHAPES[140]]=1
        sample('switched_edit')
        s['A'].update(jumper=0,pants=0,shoes=0)
        sample('back')
        s['A'][SHAPES[140]]=0
        sample('back_reset')
        for item in catalog['presets']:
            if item['kind']=='Appearance' and item['name']=='Ren_Janie':
                vals=match_preset(item)[0]
                s['A'].update(vals)
                print('mapped',len(vals),flush=True)
                assert len(vals)>100
                sample('mix')
                sample('mix_repeat')
                break
    finally:
        rt.send(s,quit=True)
        print('exit',rt.proc.wait(15),flush=True)
def diff(a,b):
    return float(np.abs(images[a]-images[b])[214:448,515:766].mean())
report={k:diff(('cpu',k),('gpu',k)) for k in ('base','mouth','switched','reset','mix','mix_repeat')}
for mode in ('gpu','cpu'):
    report[mode+'_effect']=diff((mode,'base'),(mode,'mouth'))
    report[mode+'_return']=diff((mode,'base'),(mode,'reset'))
    for a,b in [('mix','mix_repeat'),('base','repeat'),('mouth','mouth_again'),('mouth','switched'),('mouth','back'),('base','back_reset'),('switched','switched_again'),('switched','switched_reset'),('switched','switched_edit')]:
        report[mode+'_'+a+'_'+b]=diff((mode,a),(mode,b))
    report[mode+'_swap']=diff((mode,'switched'),(mode,'switched_edit'))
print(report,flush=True)
atomic(output/'result.json',report)
assert report['gpu_effect']>.12 and report['cpu_effect']>.12
for mode in ('cpu','gpu'):
    for metric in ('return','swap','base_repeat','mix_mix_repeat','base_back_reset'):
        assert report[mode+'_'+metric]<.25,(mode,metric,report)
    assert report[mode+'_switched_switched_reset']>.12
assert all(report[k]<1.5 for k in ('base','mouth','switched','reset','mix','mix_repeat'))
