"""Blender --background --python skin8_audit.py -- <sample folder> <project mesh folder>."""
import sys
import json
from pathlib import Path
import numpy as np
from mathutils.bvhtree import BVHTree

folder,assets=map(Path,sys.argv[sys.argv.index('--')+1:])
rows=[]
for rec in json.loads((folder/'samples.json').read_text()):
    info=json.loads((assets/(rec['key']+'.json')).read_text())
    pts=np.load(folder/rec['path'])
    with np.load(assets/(rec['key']+'.npz')) as arrays:
        def tree(idx,ids=None):
            p=info['parts'][idx]
            vertices=pts[p['start']:p['start']+p['count']]
            faces=arrays[f'{idx}_tri']
            if ids is not None:faces=faces[np.isin(arrays[f'{idx}_mat'],ids)]
            return BVHTree.FromPolygons(vertices.tolist(),faces.tolist(),all_triangles=True,epsilon=0.)
        part={p['name']:i for i,p in enumerate(info['parts'])}
        if rec['actor']=='Joy':
            joy=part['Dressed']
            assert [info['materials'][i]['name'] for i in info['parts'][joy]['slots']][-2:]==['Joy_lining','Joy_bikini']
            body=tree(joy,[0,1,2,3])
            outfits={'outer':tree(joy,[5]),'liner':tree(joy,[4])}
        elif rec['actor']=='A01':
            body=tree(part['Portrait_body'],range(7))
            outfits={'coat':tree(part['Portrait_cardigan']),'dress':tree(part['Portrait_dress']),'tights':tree(part['Portrait_tights'])}
        else:
            body=tree(part['body'])
            outfits={'shirt':tree(part['shirt']),'jeans':tree(part['jeans'])}
        counts={name:len(body.overlap(layer)) for name,layer in outfits.items()}
        if rec['actor']=='Studio':
            visible=tree(part['body'],[i for i,j in enumerate(info['parts'][part['body']]['slots']) if not info['materials'][j].get('hidden')])
            counts.update({'drawn_'+name:len(visible.overlap(layer)) for name,layer in outfits.items()})
        if rec['actor']=='Joy':
            tris=arrays[f'{joy}_tri']
            ids=arrays[f'{joy}_mat']
            for name,i in (('outer',5),('liner',4)):
                left,right=tris[ids<4],tris[ids==i]
                pairs=body.overlap(outfits[name])
                counts['non_adjacent_'+name]=sum(1 for a,b in pairs if set(left[a]).isdisjoint(right[b]))
        if rec['actor']=='A01':counts['coat_dress']=len(outfits['coat'].overlap(outfits['dress']))
        if rec['actor']=='Studio':counts['shirt_jeans']=len(outfits['shirt'].overlap(outfits['jeans']))
        rows.append(dict(actor=rec['actor'],sample=rec['sample'],pairs=counts))
        print(rec['actor'],rec['sample'],counts,flush=True)
(folder/'crossings.json').write_text(json.dumps(rows,indent=2))
