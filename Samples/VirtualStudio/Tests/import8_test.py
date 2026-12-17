"""Windows V8 acceptance assets. Sources are local files, never embedded in git."""
from pathlib import Path
import os
import json
import time
from rig_asset import ROOT,ASSETS,convert_person,fit_item,read_materials
from studio_model import QA

out=Path(os.environ.get("VS8",ROOT/'solutions_cmake/virtualstudio-content8'))
art=ROOT.parent/'SandboxMCP/artifacts/portrait'
out.mkdir(exist_ok=True,parents=True)
studio=QA/'VirtualStudio-Dressed.blend'
cost={}
def timed(label,fn,*args,**opts):
    start=time.monotonic()
    a=fn(*args,**opts)
    cost[label]=dict(id=a['id'],seconds=round(time.monotonic()-start,3),bones=len(a['bones']),
                     vertices=a['vertices'],triangles=a['triangles'],native=a['native'],channels=len(a['morphs']))
    print(label,cost[label],flush=True)
    (out/'imports.json').write_text(json.dumps(cost,indent=2))
    return a

if __name__=='__main__':
    sources=[art/'joy_v14/player/game-ready/objects/characters/joy_player/joy_player.fbx',
             art/'testlevel-dec15/Portrait_A01_Motion.fbx',studio]
    materials=read_materials([ASSETS/(n+'.mtl') for n in ('vs_body','vs_shirt','vs_jeans','shoes','motion_hair')])
    for k,path in enumerate(sources):
        timed(['Joy','A01','Studio'][k],convert_person,path,dict(exclude=['Arms'] if not k else [],materials=materials if k==2 else {}))
    attach=timed('shirt',fit_item,cost['Studio']['id'],studio,only=['shirt'],materials=materials)
    timed('hair',fit_item,attach['id'],studio,'hair',only=['hair'],materials=materials)
