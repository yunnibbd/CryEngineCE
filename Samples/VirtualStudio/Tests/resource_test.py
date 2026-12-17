"""Validate real mounted resources, a missing map and a legacy scene package."""
import json,sys,shutil,tempfile,zipfile
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document
from resources import ASSETS,verify,audit
import scene_packs as packs

counts=audit()
assert counts['cdf']==840 and counts['skin']==79 and counts['vsm']==57 and counts['mtl']==83 and counts['dds']==113
print('Checked',counts)
with tempfile.TemporaryDirectory() as folder:
    base=Path(folder)
    mounted=base/'local'
    mounted.mkdir()
    packs.STORE=base/'installed'
    doc=Document()
    doc.key(0)
    for name in verify(packs.deps(doc.data)):
        if name!='face_diff.dds':
            shutil.copyfile(ASSETS/name,mounted/name)
    scene=base/'work.vstudio'
    doc.save(scene)
    kept=Document()
    kept.state['A']['smile']=.85
    def check(data):verify(packs.deps(data),base=mounted)
    try:kept.load(scene,check=check)
    except ValueError as e:
        assert 'face_diff.dds' in str(e) and 'vs_body.mtl' in str(e)
    else:raise AssertionError('missing texture accepted')
    assert kept.state['A']['smile']==.85 and not kept.history
    shutil.copyfile(ASSETS/'face_diff.dds',mounted/'face_diff.dds')
    kept.load(scene,check=check)
    assert kept.data==doc.data
    legacy=dict(doc.data,schema=1)
    pack=base/'legacy.vspack'
    info=dict(format=1,id='legacy',version=1,requires=['motion_shirt.cdf','motion_jumper.cdf','cove.cgf'])
    with zipfile.ZipFile(pack,'x') as z:
        z.writestr('manifest.json',json.dumps(info))
        z.writestr('scene.json',json.dumps(legacy))
    packs.install(pack)
    name,version,scene=next(packs.installed())
    assert (name,version)==('legacy',1)
    kept.load(scene,check=packs.preflight)
    assert kept.data==doc.data
    detail=Document()
    detail.state['A'].update(kit=2,form=3,solid=1,triangles=1,strands=1,hair=12)
    names=packs.deps(detail.data)
    assert {'vs_liner.vsm','outfit02.skin','outfit02.vsm','fiber12.vsm','fiber12.skin'}<=set(names)
    detailed=base/'detailed.vstudio'
    detail.save(detailed)
    validation=base/'partial'
    validation.mkdir()
    for name in verify(names):
        if name!='outfit02.vsm':shutil.copyfile(ASSETS/name,validation/name)
    check4=lambda data:verify(packs.deps(data),base=validation)
    for i in range(2):
        try:kept.load(detailed,check=check4)
        except ValueError as problem:assert 'outfit02.vsm' in str(problem)
        else:raise AssertionError('Missing or incomplete collision data accepted')
        assert kept.data==doc.data
        (validation/'outfit02.vsm').write_bytes(b'bad')
    shutil.copyfile(ASSETS/'outfit02.vsm',validation/'outfit02.vsm')
    kept.load(detailed,check=check4)
    assert kept.data==detail.data
    print('PASS missing and truncated mesh rollback, prepared outfit and filament preflight')
    for path in ['../map.dds','other/face_diff.dds','file:///x.dds']:
        try:verify([path],base=mounted)
        except ValueError:pass
        else:raise AssertionError('external reference accepted')
    print('PASS missing texture rollback, repair, legacy package migration and local resource resolution')
