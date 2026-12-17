"""Non-interactive resource, appearance and instance regression run on the desktop renderer."""
from pathlib import Path
import itertools, sys, time, json, re
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from character import CHANNEL, ASSETS, SHAPES, look_name, HAIR, PANTS, TOPS, SHOES
from studio_model import Runtime, Document, QA, ROOT
from morph_sample import read_targets

out = QA / 'verification' / ('wardrobe-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
targets=read_targets(ASSETS/'vs_body.skin')
assert len(targets)==len(SHAPES)+7+24+37+1 and targets['StudioCrease'] and all(targets[c['code']] for c in CHANNEL.values())
assert all(targets['StudioForm%02d'%i] for i in range(1,38))
for part in ['shirt','jumper','newport','denimtop','jeans','slacks','knitpants','dressshirt','blazer','waistcoat','suitpants']:
    channels=read_targets(ASSETS/f'vs_{part}.skin')
    assert len(channels)>4 and 'PBMWaistWidth' in channels and 'FBMHeavy' in channels

doc=Document()
s=doc.state
rt=Runtime(s,test=True)
print('test',out,rt.log,rt.proc.pid,flush=True)
def sample(label):
    rt.image+=1
    rt.send(s)
    rt.wait(26,True)
    shot=out/(label+'.jpg')
    shot.write_bytes((rt.capture_file()).read_bytes())
    with Image.open(shot) as im:
        return np.array(im.convert('RGB'),float)

try:
    rt.wait(95)
    base=sample('initial')
    s['A'].update(pants=1,jumper=2,shoes=1,hair=2)
    first=sample('outfit')
    s['A'].update(hairR=.35,hairG=.55,pantsR=.3,shoesG=.23)
    dyed=sample('tint')
    s['A'].update(hairR=1,hairG=1,pantsR=1,shoesG=1)
    for key in SHAPES:
        if CHANNEL[key]['label'] in ('Mouth Open','Brow Up Left','Brow Up Right','Thighs Size','Hip Size'):
            s['A'][key]=.66
    changed=sample('changed')
    for image in (first,dyed,changed):
        assert np.abs(base-image)[:,660:].mean()<1
    print('tint,shape',np.abs(first-dyed)[:,:640].mean(),np.abs(first-changed)[:,:640].mean(),flush=True)
    s['view'].update(x=-.89,z=1.62,distance=.71,pitch=0)
    face=sample('face')
    for key in SHAPES:s['A'][key]=0
    rest=sample('rest')
    print('face delta',np.abs(face-rest).mean(),flush=True)
    assert np.abs(face-rest).mean()>.2
    s['view'].update(x=0,z=.92,distance=3.55,pitch=4)
    seen=[]
    for hair,top,pants,shoes in itertools.product(range(1,len(HAIR)),range(len(TOPS)),range(len(PANTS)),range(len(SHOES))):
        a=s['A']
        a.update(hair=hair,jumper=top,pants=pants,shoes=shoes,smile=.65,step=0)
        seen.append(look_name(a))
        if hair==1 and shoes==1 and pants in (1,2):
            sample(f'look{top}{pants}')
        else:
            rt.send(s)
            rt.wait(6)
    print('combinations',len(set(seen)),flush=True)
    (out/'combinations.json').write_text(json.dumps(seen,indent=1))
    s['A'].update(jumper=3, pants=2, shoes=1)
    for i in range(31):
        s['A'].update(crouch=i/30,raiseL=i/40,raiseR=i/40)
        rt.send(s)
        rt.wait(2)
    sample('bent')
finally:
    rt.send(s,quit=True)
    code=rt.proc.wait(15)
    print('exit',code,flush=True)
assert code==0
log=(ROOT/rt.log).read_text(errors='replace')
swaps=re.findall(r'Studio A rig=(\w+) body=(\w+) style=(\d+)',log)
assert swaps and 'fallback bind' not in log
rigs,bodies,styles=(set(column) for column in zip(*swaps))
assert len(rigs)==len(bodies)==1
assert {'look_'+style+'.cdf' for style in styles}==set(seen)
print('PASS slot swap',len(styles),'styles on one rig and body animation, no fallback')
