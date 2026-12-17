"""Windows import path check for the same dressed character serialized four ways."""
import os
import traceback
from pathlib import Path
from rig_asset import convert_person,unpack
from studio_model import ROOT,atomic
import numpy as np

out=Path(os.environ.get('VS9',ROOT/'solutions_cmake/virtualstudio-content9'))
report={}
for ext in ('blend','fbx','glb','gltf'):
    try:
        a=convert_person(out/'fixture'/('Rig.'+ext))
        p=unpack(a['id'])
        error=0
        for part in p['parts']:
            w=part['streams']['weights']
            sums=np.bincount(w[:,0].astype(int),w[:,2],minlength=len(part['streams']['xyz']))
            error=max(error,float(np.max(np.abs(sums-1.))))
        report[ext]=dict(key=a['id'],bones=len(a['bones']),mapped=len(a['mapping']),native=a['native'],
            material_count=len(a['materials']),triangles=a['triangles'],weight_error=error,
            uv_mirrored=sum(p.get('negative_uv',0) for p in a['parts']),
            uv_degenerate=sum(p.get('degenerate_uv',0) for p in a['parts']),
            textures={m['name']:[k for k,v in m.get('maps',{}).items() if 'file' in v]for m in a['materials'] if m['name']=='shirt'},
            issues=[t for m in a['materials']for t in m.get('issues',[])])
        print(ext,report[ext],flush=True)
        atomic(out/'formats.json',report)
        assert error<.0001 and len(a['native'])>=7 and len(a['materials'])>=16
    except Exception:
        traceback.print_exc()
        report.pop(ext,None)
assert len(report)==4
