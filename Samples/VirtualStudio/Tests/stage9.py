"""Isolate the two game maps for a studio-only render process, without GameSDK actors or FlowGraph."""
import json
import os
import hashlib
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path


def project_maps(source,dest,hangar):
    entries={}
    for name in ['testlevel','multiplayer/airfield']:
        original=source/'levels'/name/'level.pak'
        stage=dest/'Assets/levels'/name/'level.pak'
        assert original.resolve()!=stage.resolve() and stage.resolve().is_relative_to(dest.resolve())
        atlas=hangar/'staticddgi.bin' if name!='testlevel' else None
        with zipfile.ZipFile(original) as src,zipfile.ZipFile(stage.with_suffix('.tmp'),'w',compression=zipfile.ZIP_DEFLATED) as output:
            for entry in src.infolist():
                data=src.read(entry)
                if entry.filename=='mission_mission0.xml':
                    doc=ET.fromstring(data)
                    items=doc.find('Objects')
                    for node in list(items):
                        if node.get('EntityClass') not in ['Light','EnvironmentLight','BasicEntity','GeomEntity','AreaShape','WindArea']:
                            items.remove(node)
                    for parent in doc.iter():
                        for sub in list(parent):
                            if sub.tag.lower()=='flowgraph':parent.remove(sub)
                    data=ET.tostring(doc)
                output.writestr(entry.filename,data,compress_type=entry.compress_type)
            if atlas:output.writestr('staticddgi.bin',atlas.read_bytes())
        stage.with_suffix('.tmp').replace(stage)
        with zipfile.ZipFile(stage) as z:
            entries[name]=dict(original=hashlib.sha256(original.read_bytes()).hexdigest(),
                               stage=hashlib.sha256(stage.read_bytes()).hexdigest(),
                               atlas=hashlib.sha256(z.read('staticddgi.bin')).hexdigest(),
                               source='existing hangar bake' if atlas else 'included')
    (dest/'sources.json').write_text(json.dumps(entries,indent=2))


if __name__=='__main__':
    folder=Path(os.environ['VS9'])
    project_maps(Path(os.environ['VS9_SDK'])/'gamesdk',folder/'stage',
                 folder.parent/'ddgi-adaptive-dec13/project/gamesdk/levels/multiplayer/airfield')
