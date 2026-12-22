"""Stable scene keys and resource bindings for the local character catalogue."""
import os
import json
from pathlib import Path
import math
from rig import RIG, RANGES
from native_catalogue import KITS,FORMS,NEW_FORMS,prepared

ASSETS = Path(os.environ.get('VS9_PROJECT',Path(__file__).resolve().parents[3]/'solutions_cmake/virtualstudio-qa')).resolve()/'Assets/objects/studio'
INDEX = ASSETS / 'channels.json'
CHANNELS = json.loads(INDEX.read_text(encoding='utf-8')) if INDEX.exists() else []
if len(CHANNELS) > 216 or len({c['id'] for c in CHANNELS})!=len(CHANNELS) or any(c['code'] != f'StudioCh{i:03}' for i,c in enumerate(CHANNELS)):
    raise ValueError('Channel order does not match the skin manifest')

SHAPES = ['shape/'+c['id'] for c in CHANNELS]
CHANNEL = dict(zip(SHAPES,CHANNELS))
EXPRESSION = [k for k,c in CHANNEL.items() if c['region']=='Expression']
VISEMES = {c['label']:k for k,c in CHANNEL.items() if c['region']=='Speech'}
# Stable semantic order shared by CryAnimation/RuntimeFacial.h.
FACE_ACTIONS = {f'au/{key}':label for key,label in (
    ('01','内眉抬起'),('02','外眉抬起'),('04','压眉'),('06','提颊'),
    ('43L','左闭眼'),('43R','右闭眼'),('12L','左嘴角提起'),('12R','右嘴角提起'),
    ('15','嘴角下压'),('18','噘嘴'),('26','下颌张开'))}
PHYSICS = dict(tissue=.65,recovery=.52,damping=.64,volume=.93,cloth=.85,clothStiffness=.45,
               friction=.33,clearance=.42,hairGain=1.,hairStiffness=.32,hairDrag=.45,
               gravity=1.,windX=0.,windY=0.,collisions=1,separation=1)
DYNAMIC=list(PHYSICS)
PHYSICS.update(solid=0,triangles=0,strands=0,material=0,adaptive=1,compute=1,layered=1,hairLod=1,interaction=1)
DYES = [label+suffix for label in ('pants','shoes','hair','eyes') for suffix in 'RGB']
STYLE = ['pants','shoes'] + DYES
CONTROLS = 'eyeYaw eyePitch lookAt wristR wristL gripL lean turn balance breath'.split()
EXTRAS = STYLE + CONTROLS
DEFAULTS = {k:0 for k in SHAPES + EXTRAS}
DEFAULTS.update(dict.fromkeys(FACE_ACTIONS,0.))
DEFAULTS.update(dict.fromkeys(DYES,1.))
DEFAULTS.update(PHYSICS)
DEFAULTS.update(RIG)
DEFAULTS.update(kit=0,form=0,bodyIK=0,nativeRuntime=1,engineIK=0)
STYLE += ['kit','form']
TOPS = ('青色上衣','针织衫','条纹衫','牛仔背心','正装衬衫','西装','马甲')
PANTS = ('牛仔裤','休闲裤','针织裤','西裤')
SHOES = ('短靴','运动鞋')
HAIR = ('隐藏','Leslie','Fancy','Soleil','卷发','盘发','长卷发','长直发','侧剃','波波头','短刘海','波浪刘海','Lexi','Simone','Chace','Omri')
GROUPS = dict(Body='体型',Expression='表情',Eyes='眼睛',Face='轮廓',Nose='鼻子',Mouth='嘴唇',Ears='耳朵',Cheeks='脸颊',Portrait='脸型',Speech='发音')
CHOICES = dict(material=('分区材料','柔软','紧实','均匀对照'),kit=('单件搭配',)+tuple(q[0]for q in KITS),form=('初始体型',)+FORMS[:8]+('旧版共用基础体型','Kayla','Maria','Mia')+NEW_FORMS,focus=('自由','A','B','C','D'),jumper=TOPS,pants=PANTS,shoes=SHOES,hair=HAIR,lookAt=('自由','A','B','C','D'),follow=('自由','固定','椅背','世界'))
BASE = {'Waist Width':'width','Face Square':'face','Heavy':'build','Mouth Smile':'smile',
        'Smile':'smile','Eyes Closed (REN)':'blink','Eyes Closed':'blink'}
WEAR = {'SummerGirl Shirt':('jumper',0),'SummerGirl Shirt Sim':('jumper',0),'DATM Jumper':('jumper',1),
        'Casual Denim Shoes':('shoes',0),'Casual Denim Jeans':('pants',0),'Casual Denim Top':('jumper',3),
        'NP Shirt':('jumper',2),'NP Pants':('pants',1),'NP Shoes':('shoes',1),'DATM Pants':('pants',2),
        'Leslie Hair':('hair',1),'Fancy Hair':('hair',2),'Soleil Hair':('hair',3),'No Hair':('hair',0),
        'Chace Hair':('hair',14),'Omri Hair':('hair',15),
        'RenVR:Lexi Long (REN)':('hair',12),'RenVR:Simone (REN)':('hair',13),
        'Custom/Hair/Female/RenVR/RenVR/Lexi Long (REN).vam':('hair',12),
        'Custom/Hair/Female/RenVR/RenVR/Simone (REN).vam':('hair',13),
        'DATM Pants Sim':('pants',2),'DATM Jumper Sim':('jumper',1),
        'Jackaroo:JaRSuitShirt':('jumper',4),'Jackaroo:JaRSuitJacket':('jumper',5),
        'Jackaroo:JaRVest':('jumper',6),'Jackaroo:JaRSuitSlacks':('pants',3),
        'JayC Re-animator:Curly Bob':('hair',4),'JayC Re-animator:Curly Bob-Bangs':('hair',4),
        'NoStage3:Long Upswept':('hair',5),'NoStage3:Top Bun':('hair',5)}


def normal(text):
    return ' '.join(text.split()).casefold()


INDEX_BY_NAME = {normal(name):key for key,c in CHANNEL.items() for name in c['aliases']}
INDEX_BY_NAME.update({normal(name):key for name,key in BASE.items()})
PAIRS = {}
for key,c in CHANNEL.items():
    label=c['label'].strip()
    for side,other in [(' Left',' Right'),(' Right',' Left')]:
        if label.endswith(side):
            twin=INDEX_BY_NAME.get(normal(label[:-len(side)]+other))
            if twin: PAIRS[key]=twin


def limit(key):
    if key in RANGES:return RANGES[key]
    if key in CHANNEL:return CHANNEL[key]['min'],CHANNEL[key]['max']
    if key in CHOICES:return 0,len(CHOICES[key])-1
    return {'windX':(-1,1),'windY':(-1,1),'gravity':(0,2),'width':(-1,1),'skin':(.5,1.3),'size':(.5,1.6),'build':(0,.8),
            'eyeYaw':(-30,30),'eyePitch':(-22,22),'wristL':(-80,80),'wristR':(-80,80),
            'lean':(-45,45),'turn':(-60,60),'balance':(-.2,.2)}.get(key,(0,1))


def match_preset(item):
    """Only direct mappings. Return individual omissions and value clamps for the inspector."""
    fields, skipped, clipped = {}, [], []
    for name,v in item.get('channels',{}).items():
        k=INDEX_BY_NAME.get(normal(name))
        if not k or not math.isfinite(v):
            skipped.append(name)
            continue
        lo,hi=limit(k)
        fields[k]=max(lo,min(hi,v))
        if v!=fields[k]:clipped.append(name)
    for k,value in item.get('attributes',{}).items():
        if k not in set(DYES+['size','tintR','tintG','tintB'])|PHYSICS.keys() or not math.isfinite(value):
            skipped.append(k)
            continue
        lo,hi=limit(k)
        fields[k]=max(lo,min(hi,value))
        if value!=fields[k]:clipped.append(k)
    styles={'Long+Curls':6,'Long+Straight':7,'Long+HalfShave':8,'Medium+Bob':9,
            'Short+Bangs':10,'Short+Wavy+Bangs':11}
    style=styles.get(item.get('guide','').replace(' ',''))
    for ref in item.get('hair',[])+item.get('clothing',[]):
        if style and (ref=='SimV2 Hair' or ref=='SimV2 Hair Male' and style in (6,7,9)):
            fields['hair']=style
            continue
        ref=next((name for name in WEAR if name.casefold()==ref.casefold()),ref)
        if ref in WEAR:
            k,v=WEAR[ref]
            if k!='jumper' or v!=4 or fields.get(k) not in (5,6):
                fields[k]=v
        elif ref!='No Hair':
            skipped.append(ref)
    candidates=[prepared(item)]
    if item.get('clothing') and item.get('kind')=='Appearance':
        candidates.append(prepared(dict(item,clothing=[])))
    for entry in candidates:
        if not entry:continue
        key,index,used=entry
        if key=='form' and index>=13:
            # Baked deltas already contain these controls. Clear them on reapply.
            for name in used:
                channel=INDEX_BY_NAME.get(normal(name))
                if channel:fields[channel]=0
            clipped=[k for k in clipped if k not in used]
        if key=='kit' and any(ref.endswith(' Sim')for ref in used):fields['triangles']=1
        fields[key]=index
        skipped=[k for k in skipped if k not in used]
    if item.get('usesSecondary') and fields.get('form',0)<10:
        skipped.extend('扩展形态 '+k for k,v in item.get('secondary',{}).items() if v)
    skipped=[name for name in skipped if item.get('channels',{}).get(name,1)!=0]
    if item.get('pose'):
        from native_pose import apply
        apply(item['pose'],fields,clipped,skipped)
    return fields, skipped, clipped


def matching_appearance(item,presets):
    if item.get('kind')!='Morphs':return None
    name=item.get('name','').removesuffix('_Morph')
    return next((r for r in presets if r.get('kind')=='Appearance' and r['name'].casefold()==name.casefold()
                 and r.get('origin')==item.get('origin')),None)


def look_name(p):
    return 'look_{}{}{}{}.cdf'.format(max(1,int(p['hair'])),int(p['jumper']),int(p['pants']),int(p['shoes']))


def pack_actor(p):
    return [p[k] for k in SHAPES]+[0]*(216-len(SHAPES))+[p[k] for k in EXTRAS]+[p[k] for k in DYNAMIC]


def upgrade_actor(p):
    if 'adaptive' in p and 'compute' not in p:p['compute']=0
    if 'gripL' not in p:p['gripL']=p.get('grip',0)
    for k,v in DEFAULTS.items():
        p.setdefault(k,v)
    return p


LABELS = """臀宽|髋骨宽度|大腿轮廓|大腿围|膝盖宽度|腹部柔和度|下腹深度|腹部深度|腰侧体积|背阔肌|斜方肌|颈围|肩宽|胸廓宽度|躯干线条|腰线收窄
右眼眯起|左眼眯起|右侧微笑|左侧微笑|开口笑|张大嘴|张嘴|嘴角下弯|右眉抬起|左眉抬起|右眉下压|左眉下压|大笑|笑脸|皱眉
瞳孔大小|左眼宽|右眼宽|睫毛长度|左眼高|右眼高|虹膜高度|虹膜大小|左上眼睑|右上眼睑|眼下缘高度|上眼皮中央|上睫毛顶点|左外眼角|右外眼角|眼尾高度|角膜深度|左眼大小|右眼大小|睫毛卷曲|眼头高度|眼皮形状二|上眼皮厚度|眼皮形状一|上眼睑高度|眼睛上缘|左眼角度|右眼角度|左眼深度|右眼深度|下眼睑褶皱
左眉宽|右眉宽|眉间距|眉尾形状|下巴高度|内眼角高度|虹膜位置|左脸深度|右脸深度|下颌曲线|脸颊下部|上脸长度|鼻梁曲线|颧骨宽度|眉尾深度|眉尾高度|颧骨位置|下巴凹痕|下巴宽度|内眼角宽度|内眼角形状|睁眼|下颌轮廓|笑纹|嘴角宽度|鼻尖角度|左下巴宽|右下巴宽|眉毛高度|眉头高度|眉尾位置|颧骨上部|颧骨外侧|脸颊饱满度|下颌角|下鼻梁宽度|鼻孔底部|下巴深度|左脸圆度|右脸圆度|左下颌高度|右下颌高度|下颌线深度|眉头形状|眉毛大小|颧骨清晰度|上颧骨深度
鼻宽|鼻高|鼻尖深度|鼻脊宽度|鼻中隔高度|鼻尖高度|鼻尖宽度|左鼻孔宽|右鼻孔宽|鼻孔倾角|鼻梁高度|鼻中隔宽|鼻尖下缘|下鼻梁深度|鼻尖方度|鼻孔内宽|鼻孔下宽|鼻梁宽度|鼻子大小|左鼻孔高|右鼻孔高|人中角度|鼻孔底部二|鼻孔中部|鼻梁深度|鼻子深度
嘴唇曲线|下唇形状|嘴角曲线|下唇大小|上唇深度|嘴宽|下唇收窄|唇弓形状|下唇深度|唇峰|上唇饱满度|上唇曲线|上唇大小|嘴部高度|唇弓曲线|下唇宽度|嘴部深度|嘴部大小|上唇宽度|唇部深度|噘嘴|上唇中央深度
耳朵深度|左耳高度|右耳高度|耳朵上缘倾角|左耳大小
脸颊轮廓""".replace('\n','|').split('|')


def translated(channel):
    index=int(channel['code'][-3:])
    return LABELS[index] if index<len(LABELS) else channel['label']
