import sys
import tempfile
import zipfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'Tools'))
import scene_packs as packs
from studio_model import Document, Runtime, scene, atomic
from tracks import TRACKS

with tempfile.TemporaryDirectory() as work:
    root=Path(work)
    packs.STORE=root/'installed'
    doc=Document()
    doc.chair('A')
    doc.movement('wave','B')
    doc.evaluate(1)
    assert doc.state['B']['raiseR']>.98
    doc.evaluate(0)
    assert doc.state['B']['raiseR']==0
    doc.remove_chair()
    assert doc.state['A']['follow']==0
    doc.undo()
    assert doc.state['A']['follow']==2
    doc.undo(True)
    assert doc.state['A']['follow']==0
    for v in (1,2):
        bundle=root/f'studio-{v}.vspack'
        packs.build(doc,bundle,'studio',v)
        packs.install(bundle)
        [(name,version,file)]=packs.installed()
        assert version==v
        d=Document()
        d.load(file)
        assert d.data==doc.data
    with zipfile.ZipFile(root/'bad.vspack','w') as z:z.writestr('text.txt','ignored')
    for bad in [root/'bad.vspack',root/'studio-1.vspack',root/'studio-2.vspack']:
        try:
            packs.install(bad)
        except ValueError:pass
        else:raise AssertionError('Invalid or obsolete content accepted')
        assert list(packs.installed())[0][1]==2
    packs.remove('studio')
    assert not list(packs.installed()) and file.exists()
    packs.install(root/'studio-2.vspack')
    assert list(packs.installed())[0][1]==2
    doc.save(root/'good.vstudio')
    broken=scene()
    del broken['B']['hair']
    atomic(root/'bad.vstudio',dict(schema=1,duration=1,scene=broken,keys={},events=[]))
    try:doc.load(root/'bad.vstudio')
    except ValueError:pass
    else:raise AssertionError('Incomplete scene accepted')
    assert d.data==doc.data
    print('PASS scene, timeline, undo/redo, package install, upgrade, downgrade rejection, restore, failed-open isolation')
