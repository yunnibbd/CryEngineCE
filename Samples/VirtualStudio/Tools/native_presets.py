"""Read local clothing, hair and person descriptors as data. No assembly or plugin loading."""
import colorsys
import json
import math
from pathlib import Path
import re
import zipfile
from character import WEAR,match_preset

LIMIT=8*1024*1024


def rgb(color):
    if not isinstance(color,dict):return None
    if {'h','s','v'}<=color.keys():
        h,s,v=(float(color[k]) for k in 'hsv')
        return colorsys.hsv_to_rgb(h%1,s,v)
    if {'r','g','b'}<=color.keys():return [float(color[k])for k in 'rgb']
    return None


def items(value):
    if isinstance(value,str):return [value] if value else []
    def enabled(row):
        return str(row.get('enabled',True)).lower() not in ('false','0')
    return [x['id'] for x in value or [] if isinstance(x,dict) and enabled(x) and x.get('id')]


def parse(name,data,origin='',bindings=None):
    if not isinstance(data,dict):raise ValueError('资源格式无效')
    if 'atoms' in data:
        actors=[x for x in data['atoms'] if x.get('type')=='Person']
        return [p for actor in actors for p in parse(name+' # '+actor['id'],actor,origin,bindings)]
    st=data.get('storables',[])
    if not isinstance(st,list):raise ValueError('无效参数列表')
    # Shape-only presets can split a single geometry record across several
    # storables. Keep the secondary bank in its own channel namespace.
    geo={}
    for part in st:
        if part.get('id')!='geometry':continue
        for k,v in part.items():
            if k in ('morphs','morphsOtherGender'):
                if not isinstance(v,list):raise ValueError('无效形态参数列表')
                geo.setdefault(k,[]).extend(v)
            else:geo[k]=v
    title=Path(name).stem.removeprefix('Preset_')
    kind=next((k for k in ('Hair','Clothing','Morphs','Appearance') if '/'+k+'/' in name),'Appearance')
    refs={k:items(geo.get(k)) for k in ('clothing','hair')}
    if data.get('uid'):
        kind='Hair' if str(data.get('itemType','')).startswith('Hair') else 'Clothing'
        refs[kind.lower()]=[data['uid']]
    # SELF:/ paths name data in this archive, never a path on the host.
    references={}
    if bindings:
        for slot,values in refs.items():
            for i,raw in enumerate(values):
                provider,sep,member=raw.replace('\\','/').partition(':/')
                if sep and provider.casefold() not in ('self',origin.casefold()):continue
                key=(member if sep else provider).casefold()
                uid=bindings.get((slot,key))
                if uid:
                    references[raw]=uid
                    values[i]=uid
    def weights(bank):
        seen={}
        for morph in geo.get(bank,[]):
            if not isinstance(morph,dict):raise ValueError('无效形态记录')
            key=morph.get('uid') or morph.get('name')
            if not key or 'value' not in morph:continue
            value=float(morph['value'])
            if not math.isfinite(value):raise ValueError('无效形态值')
            seen[key]=value
        return seen
    channels=weights('morphs')
    enabled=any(str(geo.get(n,'')).strip().lower() in ('1','true') for n in ('useFemaleMorphsOnMale','useMaleMorphsOnFemale'))
    secondary=weights('morphsOtherGender')
    attrs={}
    def tint(prefix,color):
        values=rgb(color)
        if values:attrs.update(zip((prefix+k for k in 'RGB'),values))
    for row in st:
        code=row.get('id','')
        if code=='rescaleObject' and 'scale' in row and float(row['scale'])!=1:
            attrs['size']=float(row['scale'])
        if code.startswith('HairSim') or ('rootColor' in row and ('Hair' in code or code.endswith('Sim'))):
            for field,target in [('drag','hairDrag'),('mainRigidity','hairStiffness'),('gravityMultiplier','gravity')]:
                if field in row:attrs[target]=float(row[field])
            tint('hair',row.get('tipColor',row.get('rootColor')))
        if 'MaterialScalp' in code and 'hairR' not in attrs:tint('hair',row.get('Diffuse Color'))
        if code.endswith('Sim') and 'stiffness' in row and 'rootColor' not in row:
            attrs['clothStiffness']=float(row['stiffness'])
            if 'friction' in row:attrs['friction']=float(row['friction'])
        if 'Material' in code and 'Diffuse Color' in row:
            key=re.sub('[^a-z]','',code.lower())
            for item in refs['clothing']:
                if item not in WEAR:continue
                token=re.sub('[^a-z]','',item.lower().removesuffix(' sim'))
                if token in key:
                    slot=WEAR[item][0]
                    tint('tint' if slot=='jumper' else slot,row['Diffuse Color'])
        if not geo and code.endswith('ItemControl'):
            ref=code[:-len('ItemControl')]
            if ref not in refs['hair']+refs['clothing']:
                refs['hair' if kind=='Hair' else 'clothing'].append(ref)
    from native_pose import read_controls
    pose=read_controls(st) if data.get('type')=='Person' or not geo or '/pose/' in name.lower() else {}
    if pose and not geo and not any(refs.values()):kind='Pose'
    if not pose and not geo and not attrs and not any(refs.values()) and not data.get('uid'):return []
    if any(not math.isfinite(v) for v in attrs.values()):raise ValueError('资源参数必须为有限数值')
    guide=next((s.get('choiceName','') for s in st if s.get('id') in ('Sim2HairStyle','Sim2HairMaleStyle')),'')
    textile=next((s.get('Main Texture','Plain') for s in st if s.get('id')=='NeoAyaneDressMaterialDress_Cloth'),'Plain')
    return [dict(id=name,name=title,kind=kind,origin=origin,pose=pose,guide=guide,textile=textile,character=geo.get('character',''),
                 channels=channels,secondary=secondary,usesSecondary=enabled,attributes=attrs,references=references,**refs)]


def dependencies(pkg,installed):
    absent=[]
    for key in pkg:
        if key in installed:continue
        family,sep,version=key.rpartition('.')
        if sep and version=='latest' and any(v.rpartition('.')[0]==family and v.rpartition('.')[2].isdigit() for v in installed):
            continue
        absent.append(key)
    return absent


def read(source):
    path=Path(source)
    if path.suffix.lower()!='.var':
        if path.suffix.lower() not in ('.vap','.vaj','.vam','.json') or path.stat().st_size>LIMIT:
            raise ValueError('请选择本地人物预设、组件描述或场景文件')
        return parse(path.name,json.loads(path.read_text(encoding='utf-8-sig')),path.name),[]
    result=[]
    with zipfile.ZipFile(path) as z:
        if len(z.infolist())>25000:raise ValueError('资源包条目过多')
        def decode(entry):
            if entry.file_size>LIMIT:raise ValueError('参数文件过大')
            return json.loads(z.read(entry).decode('utf-8-sig'))
        meta=decode(z.getinfo('meta.json'))
        required=dependencies(meta.get('dependencies',{}),[p.stem for p in path.parent.glob('*.var')])
        total=0
        bindings={}
        documents=[]
        for entry in z.infolist():
            name=entry.filename.replace('\\','/')
            path_key=name.casefold()
            scene=path_key.startswith(('saves/scene/','custom/subscene/')) and path_key.endswith('.json')
            if not scene and not path_key.endswith(('.vap','.vam','.vaj','model.json')):continue
            total+=entry.file_size
            if total>64*1024*1024:raise ValueError('资源包参数过多')
            data=decode(entry)
            if path_key.endswith('.vam') and isinstance(data,dict) and data.get('uid'):
                slot='hair' if str(data.get('itemType','')).startswith('Hair') else 'clothing'
                if (slot,path_key) in bindings:raise ValueError('同一资源路径对应多个定义')
                bindings[slot,path_key]=data['uid']
            documents.append((name,data))
        for name,data in documents:
            result.extend(parse(name,data,path.stem,bindings))
    return result,required


def scan(folder):
    rows=[]
    for source in sorted(Path(folder).glob('*.var')):
        try:
            items,missing=read(source)
            rows.append(dict(name=source.stem,count=len(items),missing=missing,
                             matches=sum(bool(match_preset(item)[0]) for item in items)))
        except (KeyError,ValueError,TypeError,OSError,zipfile.BadZipFile) as e:
            rows.append(dict(name=source.stem,error=str(e)))
    return rows


if __name__=='__main__':
    import sys
    print(json.dumps(scan(sys.argv[1]),indent=1,ensure_ascii=False))
