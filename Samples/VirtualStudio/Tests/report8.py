"""Validate and summarize local captures. Never package the source artwork."""
from pathlib import Path
import json,os
from studio_model import ROOT,LIBRARY,atomic
from PIL import Image
out=Path(os.environ.get('VS8',ROOT/'solutions_cmake/virtualstudio-content8'))
report=Path(os.environ.get('VS8_REPORT',LIBRARY/'Reports/Desktop-v8'))
rows=json.loads((out/'crossings.json').read_text())
results=json.loads((report/'results.json').read_text())
groups={}
for actor in ('Joy','A01','Studio'):
 parts=[r for r in rows if r['actor']==actor and r['sample']!='unfitted']
 samples={}
 for field in parts[0]['pairs']:
    pairs=[(r['pairs'][field],r['sample']) for r in parts]
    peak=max(pairs)
    samples[field]=dict(maximum=peak[0],at=peak[1] if peak[0] else None,affected=sum(x>0 for x,y in pairs))
 groups[actor]=dict(count=len(parts),details=samples)

controls=json.loads((report/'controls.json').read_text())
transfer=json.loads((report/'transfer.json').read_text())
assert results['status']=='pass' and len(rows)==105 and all(g['count']==34 for g in groups.values())
assert all(r['sample'] in results['shots'] for r in rows)
assert all((report/(tag+'.jpg')).is_file() for tag in results['shots'])
assert controls['new_process_max_error_mm']<.1 and controls['background_bake_steps']==24
assert transfer['max_weight_error']<1.e-5
for label in ('Joy','A01','Studio'):
    assert results['measurements'][label]['drop_m']>.24 and controls['direct'][label]['restore_mm']<.1
    assert results['shots']['neutral']['detail'][label]['triangles']==results['imports'][label]['triangles']
assert results['measurements']['contact']['end_mm']<2
assert results['measurements']['baked_target_error_mm']<.1
assert results['measurements']['reopen_mae']<.35
worst=max(obj['max_error_mm'] for shot in results['shots'].values() for obj in shot['detail'].values())
with Image.open(report/'neutral.jpg') as im:resolution=list(im.size)
assert resolution==[1280,720]
rows_by_id={r['sample']+'-'+r['actor']:r for r in rows}
for name in groups:
    for idx in [i for i in range(1,32) if i not in (4,12,20,27)]:
        assert f'frame_{idx:02}-{name}' in rows_by_id
atomic(report/'crossings.json',rows)
atomic(report/'summary.json',dict(
    build='Windows x64 Profile / DX11',base='7a7fbc7b',resolution=resolution,
    scenes=['Ensemble.vstudio','Baked.vstudio','BakedLinks.vstudio','Transferred.vstudio'],
    assets={name:{k:v for k,v in a.items() if k!='id'} for name,a in results['imports'].items()},
    measurements=results['measurements'],controls=controls,transfer=transfer,
    max_solve_vs_engine_mm=worst,triangle_overlap=groups,
    triangle_pairs_without_live_correction={r['actor']:r['pairs'] for r in rows if r['sample']=='unfitted'},
    coverage='34 samples per person. Neutral, shape, outfit and 31 samples at 0.25 s intervals. No continuous intersection guarantee.',
    timing='Engine ticks and unique pose acknowledgements per wall second. Not presentation or GPU timings.',
    notes=['The liner and body share boundaries. Non-adjacent counts exclude triangle pairs with common vertices.',
           'Source Nodraw faces count in raw geometry but not in drawn_* tests.',
           'The studio bake samples actor roots, bound hand/foot targets and dynamic prop transforms, not a vertex cache.',
           'Linked assets and source meshes stay local.']))
print('PASS',len(rows),'actor samples including controls,',len(results['shots']),'Win64 captures, max joint error',worst,'mm')
