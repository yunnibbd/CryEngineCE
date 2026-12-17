"""Blender BVH audit. Visibility estimates test candidate body triangle centres from the matched camera."""
import math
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
        marker=[]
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
                affected=[a for a,b in pairs if set(left[a]).isdisjoint(right[b])]
                counts['non_adjacent_'+name]=len(affected)
                if affected:marker.append((name,left[affected]+info['parts'][joy]['start']))
        if rec['actor']=='Studio':
            b=part['body']
            ma=arrays[f'{b}_mat']
            ids=[i for i,j in enumerate(info['parts'][b]['slots']) if not info['materials'][j].get('hidden')]
            left=arrays[f'{b}_tri'][np.isin(ma,ids)]+info['parts'][b]['start']
            for name,o in outfits.items():
                affected=[i for i,j in visible.overlap(o)]
                if affected:marker.append((name,left[affected]))
        if rec['actor']=='A01':
            b=part['Portrait_body']
            for name,o in outfits.items():
                affected=[i for i,j in body.overlap(o)]
                if affected:marker.append((name,arrays[f'{b}_tri'][affected]+info['parts'][b]['start']))
        if rec['actor']=='A01':counts['coat_dress']=len(outfits['coat'].overlap(outfits['dress']))
        if rec['actor']=='Studio':counts['shirt_jeans']=len(outfits['shirt'].overlap(outfits['jeans']))
        t=int(rec['sample'][1:])/24 if rec['sample'].startswith('t') else 0.
        events=[]
        if marker:
            geometry=[]
            for i,p in enumerate(info['parts']):
                if p['name'] in part and i!=part[p['name']]:continue
                choices=[a for a,j in enumerate(p['slots']) if not info['materials'][j].get('hidden')]
                geometry.append(arrays[f'{i}_tri'][np.isin(arrays[f'{i}_mat'],choices)]+p['start'])
            surface=BVHTree.FromPolygons(pts.tolist(),np.vstack(geometry).tolist(),all_triangles=True)
            angle=math.pi*min(1,max(0,(t-4)/2))
            cs,sn=math.cos(angle),math.sin(angle)
            dx={'Joy':1.13,'A01':0,'Studio':-1.13}[rec['actor']]
            dy=-3.87*math.cos(math.radians(1))+max(0,t-6)*.55
            eye=np.array([cs*dx+sn*dy,-sn*dx+cs*dy,.96+3.87*math.sin(math.radians(1))])
            for name,ids in marker:
                xyz=pts[ids].mean(1)
                seen=0
                for p in xyz:
                    distance=np.linalg.norm(p-eye)
                    x,_,_,depth=surface.ray_cast(eye,(p-eye)/distance)
                    if x is not None and abs(depth-distance)<.00025:seen+=1
                mid=xyz.mean(0)
                events.append(dict(part=name,centre_m=mid.tolist(),pairs=len(ids),exposed_centres=seen))
        rows.append(dict(actor=rec['actor'],sample=rec['sample'],pairs=counts,events=events,time=t))
        if len(rows)%60==0:print(len(rows),rec['sample'],flush=True)
(folder/'crossings.json').write_text(json.dumps(rows,indent=2))
