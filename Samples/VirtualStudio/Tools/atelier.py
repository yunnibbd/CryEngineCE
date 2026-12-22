"""Build the independent Atelier level from measured architectural profiles in metres."""
from math import pi,cos,sin
import shutil
import zipfile
import xml.etree.ElementTree as ET
from studio_model import QA,ROOT,atomic
from character import ASSETS

PALETTE=dict(chalk=(.47,.413,.332),oak=(.235,.111,.048),oak2=(.173,.070,.025),bronze=(.34,.205,.076),
             plaster=(.36,.308,.227),basalt=(.056,.048,.037),teal=(.029,.082,.081),black=(.018,.017,.015),
             diffuser=(.76,.72,.58),stone=(.21,.204,.185),copper=(.32,.133,.065))


def architecture():
    points=[]
    faces=[]
    def strip(label,a,b):
        start=len(points)
        for x,y in zip(a,b):points.extend((x,y))
        for k in range(len(a)-1):
            j=start+2*k
            faces.append([label,j,j+1,j+3,j+2])
    def block(label,x,y,z,w,d,h):
        low=[(x+u*w/2,y+v*d/2,z-h/2) for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        high=[(a,b,z+h/2) for a,b,_ in low]
        strip(label,high+[high[0]],low+[low[0]])
        strip(label,high[:2],high[3:1:-1])
        strip(label,low[3:1:-1],low[:2])
    def curve(x,y,r):
        return [(x+r,y,0.)]+[(x+r*cos(pi*i/64),y,2.04+r*sin(pi*i/64))for i in range(65)]+[(x-r,y,0.)]
    def band(label,x,y,r,w,depth):
        a,b=curve(x,y,r),curve(x,y,r+w)
        strip(label,a,b)
        strip(label,curve(x,y+depth,r),a)
        strip(label,b,curve(x,y+depth,r+w))
    def ring(label,r,width,height):
        strip(label,*[[(cos(j*pi/96)*t,sin(j*pi/96)*t,height)for j in range(193)]for t in (r,r+width)])
    block('basalt',0,0,-.075,12,11,.13)
    for i in range(-4,4):
        for j in range(-4,4):block('stone' if (i+j)%3 else 'plaster',.75+i*1.5,.6875+j*1.375,-.009,1.498,1.373,.016)
    ring('bronze',1.67,.012,-.0004)
    ring('bronze',1.705,.007,-.0004)
    for x in (-3.7,0,3.7):
        block('teal',x,4.12,2.4,3.7,.15,4.85)
        for j in range(39):
            sx=(j-19)*.078
            if x==0 and abs(sx)<.85:continue
            block('oak' if j%3 else 'oak2',x+sx,3.94,2.09,.057,.12,4.21)
        band('plaster',x,3.43,1.36,.24,.50)
        band('bronze',x,3.41,1.35,.02,.04)
        band('chalk',x,3.46,1.61,.025,.16)
        for side in [-1,1]:
            block('chalk',x+side*1.73,3.63,2.4,.24,.38,4.8)
            block('basalt',x+side*1.73,3.39,.10,.25,.15,.20)
        a=curve(x,3.62,1.61)[1:-1]
        strip('chalk',a,[(u,v,4.8)for u,v,w in a])
        block('bronze',x,3.76,.053,2.69,.12,.10)
        block('diffuser',x,3.78,.116,2.64,.036,.021)
    # Slatted daylight screen and suspended bounce panels.
    for sign in (-1,1):
        for j in range(9):
            y=-4.72+1.1*j
            block('black',sign*5.72,y,2.38,.065,.052,4.76)
            if j<8:block('diffuser',sign*5.85,y+.55,2.37,.05,1.07,4.7)
        block('black',sign*5.68,0,2.86,.08,10.4,.06)
        block('oak',sign*5.67,0,.25,.19,10.4,.50)
    for i in range(18):block('oak2',0,-5+i*.56,4.66,11.8,.07,.22)
    block('chalk',0,0,4.93,12,11,.14)
    block('plaster',0,-5.36,2.42,12,.16,4.84)
    return dict(points=points,faces=faces,palette=PALETTE)


def bake_level():
    from import_model import convert
    import json
    project=QA/'Atelier.cryproject'
    if not project.exists():
        spec=json.loads((QA/'VirtualStudio.cryproject').read_text(encoding='utf-8-sig'))
        spec['info']=dict(name='Atelier',guid='45ad254e-9ff5-4daa-9ea9-f772185ecd4e')
        spec['console_variables'].update(sv_port='42872')
        atomic(project,spec)
    if (QA/'Assets/levels/atelier/atelier.level').exists():return
    folder=QA/'Assets/levels/atelier'
    stage=QA/'atelier-build'
    stage.mkdir(parents=True,exist_ok=True)
    data=architecture()
    asset=stage/'architecture.obj'
    with asset.open('w') as f:
        print('mtllib architecture.mtl',file=f)
        for x,y,z in data['points']:print('v',x,z,-y,file=f)
        last=''
        for label,*face in data['faces']:
            if label!=last:print('usemtl',label,file=f)
            print('f',*(i+1 for i in face),file=f)
            last=label
    with asset.with_suffix('.mtl').open('w') as f:
        for name,rgb in PALETTE.items():print('newmtl',name,'\nKd',*rgb,file=f)
    meta=convert(asset)
    assert abs(meta['size'][0]-12)<.05 and abs(meta['size'][2]-5.14)<.05
    key=meta['asset']
    mesh='objects/studio/imports/'+key
    mtl=ASSETS/'imports'/(key+'.mtl')
    mat=ET.parse(mtl)
    for part in mat.findall('./SubMaterials/Material'):
        c=[float(v)for v in part.get('Diffuse').split(',')]
        if c[0]>.7:
            part.set('Emittance','1,0.93,0.8,2')
        if .315<c[0]<.355 and .17<c[1]<.23:
            part.set('Specular','0.46,0.30,0.11')
            part.set('Shininess','174')
    mat.write(mtl)
    src=ROOT/'Templates/cpp/Blank/Assets/levels/example'
    if folder.exists() and not (folder/'atelier.generated.json').is_file():
        raise FileExistsError('已有同名关卡，未写入 '+str(folder))
    folder.mkdir(parents=True,exist_ok=True)
    # Only seed a fresh sample. Author edits always take precedence on subsequent launches.
    if (folder/'atelier.level').exists():return
    uid='bb24195d-5c84-4419-9582-4e508afe970c'
    layer='8ec2e178-f161-483a-96ee-6d83291d3c15'
    pos='228,281,7.43434'
    def adapt(group,editor):
        obj=group[0]
        group[:]=[obj]
        obj.attrib.update(Name='Atelier Gallery',Pos=pos,Scale='1,1,1',Rotate='1,0,0,0')
        if editor:obj.attrib.update(Id=uid,LayerGUID=layer)
        else:obj.attrib.update(EntityGuid=uid)
        # The Blank template displays a rotating demonstration cube. The
        # generated gallery is architecture and has a fixed world transform.
        graph=obj.find('FlowGraph')
        if graph is not None:obj.remove(graph)
        component=obj.find('.//Component')
        component.set('GUID','a4c39ed9-2974-494e-a067-63b45b700aca')
        properties=component.find('properties')
        properties.attrib.update(FilePath=mesh+'.cgf',Material=mesh+'.mtl',Type='Render')
    with zipfile.ZipFile(src/'level.pak')as z,zipfile.ZipFile(folder/'level.pak','w')as target:
        for f in z.infolist():
            raw=z.read(f)
            if f.filename=='mission_mission0.xml':
                mission=ET.fromstring(raw)
                adapt(mission.find('Objects'),False)
                raw=ET.tostring(mission,encoding='utf-8')
            elif f.filename=='levelinfo.xml':raw=raw.replace(b'levels/example',b'levels/atelier')
            target.writestr(f.filename,raw,compress_type=f.compress_type)
    shutil.copy2(src/'terraintexture.pak',folder/'terraintexture.pak')
    shutil.copytree(src/'leveldata',folder/'leveldata',dirs_exist_ok=True)
    layers=ET.parse(src/'layers/Main.lyr')
    layers.find('Layer').set('GUID',layer)
    adapt(layers.find('.//LayerObjects'),True)
    (folder/'layers').mkdir(exist_ok=True)
    layers.write(folder/'layers/Main.lyr',encoding='utf-8')
    doc=ET.parse(src/'example.level')
    doc.find('.//ObjectLayers').set('CurrentGUID',layer)
    doc.find('View').attrib.update(ViewerPos='228,277.4,6.3',ViewerAngles='-4,0,0')
    atomic(folder/'atelier.generated.json',dict(asset=key,level='atelier',triangle_count=2*len(data['faces']),centre=pos))
    doc.write(folder/'atelier.level',encoding='utf-8')
    print('Atelier ready',key,meta['size'],meta['vertices'],flush=True)


if __name__=='__main__':bake_level()
