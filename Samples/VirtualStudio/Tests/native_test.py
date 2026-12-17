"""Check descriptor coverage separately from availability of the meshes they request."""
from pathlib import Path
import collections,copy,json,sys,time,tempfile,zipfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
import native_presets
from character import match_preset,look_name,VISEMES,CHANNELS
from resources import verify,actor_files
from studio_model import Document,Runtime,QA,atomic
from scene_packs import preflight
from bundle_geometry import strands,garment

root=Path(sys.argv[1] if len(sys.argv)>1 and not sys.argv[1].startswith('--') else 'D:/BaiduNetdiskDownload/1.22.0.3')
folder=root/'AddonPackages'
out=QA/'verification'/('native-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
packages=native_presets.scan(folder)
atomic(out/'packages.json',packages)
assert not any('error' in x for x in packages)
scene,missing=native_presets.read(next(folder.glob('*3PointLightSetup*.var')))
pose=next(x for x in scene if x.get('pose'))
reference=json.loads((QA/'catalogue.json').read_text(encoding='utf8'))['pose']
joints,skipped,limited=match_preset(pose)
for joint,prefix in [('rHand','hand'),('lHand','left'),('rFoot','foot'),('lFoot','leftFoot')]:
    assert [joints[prefix+k] for k in 'XYZ']==reference[joint+'Control']
assert joints['headTilt']>0 and abs(joints['turn'])<.001 and len(pose['pose'])==7
assert 'rFootControl.rotation' in skipped
sample=native_presets.parse('Custom/Pose/key.vap',dict(storables=[
    dict(id='headControl',localRotation=dict(x=348,y=25,z=0)),
    dict(id='hipControl',localPosition=dict(x=0,y=.92,z=.03))]))[0]
assert sample['kind']=='Pose'
mapped=match_preset(sample)[0]
assert mapped['headYaw']==-25 and mapped['headTilt']==-12 and .4<mapped['crouch']<.5
print('PASS seven reference control records and partial local pose conversion')
tints,missing=native_presets.read(next(folder.glob('NoStage3.Hair*.var')))
variants=[item for item in tints if item['id'].endswith('.vap') and item['references']]
assert not missing and len(variants)==7
for item in variants:
    fields,skipped,_=match_preset(item)
    assert fields['hair']==5 and not skipped and 'hairStiffness' in fields
    assert len(item['references'])==2 and 'hairR' in fields
assert len(set(tuple(match_preset(r)[0]['hair'+k] for k in 'RGB') for r in variants))>=5
print('PASS internal component references and 7 hair tint variants',flush=True)
assert native_presets.dependencies(['One.Sample.latest','Two.Sample.6'],['One.Sample.5'])==['Two.Sample.6']
items,missing=native_presets.read(next(folder.glob('*PresetsPack.*var')))
assert not missing and len(items)==124
rows=[]
doc=Document()
base=copy.deepcopy(doc.state['A'])
for item in items:
    fields,skipped,limited=match_preset(item)
    kind='none'
    if fields:
        kind='parameters'
        if item['kind']=='Appearance' and fields.get('form',0):kind='assembly'
        elif fields.get('form')==9:kind='base_only'
        elif fields.get('form'):kind='retargeted_form'
        elif 'kit' in fields:kind='outfit'
        elif set(fields)&{'jumper','pants','shoes','hair'}:kind='assembly'
        elif any(k.startswith('shape/') for k in fields):kind='morph'
    rows.append(dict(name=item['name'],kind=item['kind'],matched=len(fields),classify=kind,
                     omitted=skipped,clipped=limited,sourceCharacter=item.get('character','')))
    doc.state['A']=dict(base,**fields)
    verify(actor_files(doc.state['A']))
    if item['kind']=='Hair':
        assert kind=='assembly' and fields['hair']>0
    doc.key(len(rows)*.02,'all')
atomic(out/'presets.json',rows)
hits=dict(collections.Counter(r['classify'] for r in rows))
print('classification',hits,flush=True)
assert sum(not (x['omitted'] or x['clipped']) for x in rows)>=105
assert sum(hits.values())==124 and hits.get('none',0)==0 and hits['assembly']>=55
assert hits.get('base_only',0)==0 and hits['outfit']==32 and hits['retargeted_form']==36
from character import matching_appearance
looks=[]
for it in items:
    if it['kind']!='Morphs' or not 10<=match_preset(it)[0].get('form',0)<=12:continue
    appearance=matching_appearance(it,items)
    assert appearance and matching_appearance(dict(it,origin='another.var'),items) is None
    data=match_preset(appearance)[0]
    form=match_preset(it)[0]['form']
    assert 'hair' not in match_preset(it)[0] and data['form']==form
    changed=copy.deepcopy(it)
    changed['secondary']['Height']+=.01
    assert 'form' not in match_preset(changed)[0]
    assert match_preset(dict(it,usesSecondary=False))[0]['form']==9
    assert match_preset(dict(it,name='unnamed',id='custom.vap'))[0]['form']==form
    looks.append(dict(name=it['name'],hair=data['hair'],rgb=[data['hair'+k] for k in 'RGB'],size=data.get('size')))
assert sorted(r['hair'] for r in looks)==[6,7,9] and len(set(tuple(r['rgb']) for r in looks))==3
atomic(out/'linked-appearances.json',looks)
print('PASS same-package appearance link and second-bank signatures for three individual forms')
unknown=dict(next(it for it in items if it['name']=='VaM_AlternateIdentity'))
unknown['clothing']=['unknown geometry']
assert 'kit' not in match_preset(unknown)[0]
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'all.vstudio'
    doc.save(path)
    reloaded=Document()
    reloaded.load(path,check=preflight)
    assert doc.data==reloaded.data
    for bad in [b'',b'\x0cDynamicStore',b'\xff',b'\x0cDynamicStore\x031.0\0']:
        try:strands(bad)
        except ValueError:pass
        else:raise AssertionError('bad guide geometry')
    f=Path(tmp)/'no-code.var'
    with zipfile.ZipFile(f,'w') as z:
        z.writestr('meta.json','{}')
        z.writestr('Plugins/anything.cs','unknown')
        z.writestr('Custom/ignored.dll','unknown')
    assert native_presets.read(f)==([],[])
    # A packaged scene may refer to a component declared later in the archive.
    with zipfile.ZipFile(f,'w') as z:
        z.writestr('meta.json','{}')
        st=[dict(id='geometry',hair=[dict(id='SELF:/Custom/Hair/Local.vam')])]
        z.writestr('Saves/scene/cast.json',json.dumps(dict(atoms=[dict(type='Person',id='A',storables=st)])))
        z.writestr('Custom/Hair/Local.vam',json.dumps(dict(itemType='Hair',uid='NoStage3:Top Bun')))
    included,_=native_presets.read(f)
    assert match_preset(included[0])[0]=={'hair':5} and included[0]['references']
print('PASS local package scan, all preset round trips, missing links and unsupported contents')
if '--offline' in sys.argv:sys.exit(0)
rt=Runtime(doc.state,test=True,fixed=True)
print(rt.log,rt.proc.pid,flush=True)
try:
    rt.wait(165)
    for index,row in enumerate(rows):
        reloaded.evaluate((index+1)*.02)
        s=reloaded.state
        rt.send(s)
        rt.wait(4)
        rows[index]['ready']=True
    hair=[]
    for i in range(1,16):
        s['A']=dict(base,hair=i,jumper=5,pants=3)
        s['view'].update(focus=1,x=0,y=0,z=1.53,pitch=1,distance=1.01)
        rt.send(s)
        rt.wait(46)
        rt.image+=1
        rt.send(s)
        rt.wait(26,shot=True)
        (out/f'style-{i:02}.jpg').write_bytes(rt.capture_file().read_bytes())
        results=[]
        for frame in range(18):
            s['A'].update(headYaw=frame*2.6,raiseL=frame/20,lean=frame*.4)
            rt.send(s)
            rt.wait(2)
            results.append(rt.physics('A'))
        hair.append(dict(id=i,max_delta_mm=max(x['hair_mm']for x in results),
                         residual_mm=max(x['hair_after_mm']for x in results)))
    atomic(out/'hair.json',hair)
    atomic(out/'presets.json',rows)
    assert all(0<e['max_delta_mm']<=225.01 and e['residual_mm']<.5 for e in hair),hair
finally:
    rt.send(doc.state,quit=True)
    print('exit',rt.proc.wait(18))
print('PASS 124 loaded states, 15 style motion sweeps')
