"""The order here is the wire order of Parameters::Rig. Rotations are degrees."""
BONES='hip abdomen abdomen2 chest neck head rCollar rShldr rForeArm rHand lCollar lShldr lForeArm lHand rThigh rShin rFoot rToe lThigh lShin lFoot lToe'.split()
TITLES='骨盆 腰 下胸 胸部 颈部 头部 右锁骨 右肩 右肘 右腕 左锁骨 左肩 左肘 左腕 右髋 右膝 右踝 右趾 左髋 左膝 左踝 左趾'.split()
DIGITS=[s+n for s in 'rl' for n in ('Thumb','Index','Mid','Ring','Pinky')]
TIP=('rHand','lHand','rFoot','lFoot')
POLES=[(-.46,.81,-.32),(.46,.81,-.32),(-.105,-1,0),(.105,-1,0)]
RIG={'z':0.}
RANGES={'z':(-500,500)}


def field(key,v,lo,hi):
    RIG[key]=v
    RANGES[key]=(lo,hi)


for name in TIP:field('mix/'+name,1.,0,1)
for name,pole in zip(TIP,POLES):
    for axis,v in zip('XYZ',pole):field('pole/'+name+axis,v,-2,2)
for name in DIGITS:field('curl/'+name,0.,-.45,1.75)
for name in DIGITS:field('spread/'+name,0.,-35,35)
for name in BONES:
    limits={'hip':(75,65,100),'abdomen':(40,32,42),'abdomen2':(40,32,42),'chest':(54,42,65),
            'neck':(42,35,55),'head':(52,50,85),'Collar':(45,45,45),'Shldr':(140,165,140),
            'ForeArm':(90,75,159),'Hand':(80,90,85),'Thigh':(127,80,85),'Shin':(154,15,20),
            'Foot':(60,45,45),'Toe':(66,25,20)}
    for axis,hi in zip('XYZ',limits.get(name) or limits[name[1:]]):field('fk/'+name+axis,0.,-hi,hi)
for name in TIP:field('spring/'+name,0.,0,2000)
for name in TIP:field('drag/'+name,26.,0,120)
for name in BONES:field('rotSpring/'+name,0.,0,2000)
for name in BONES:field('rotDrag/'+name,24.,0,120)
assert len(RIG)==155


def opposite(name):
    return (('l' if name[0]=='r' else 'r')+name[1:]) if name[0] in 'rl' else name


def mirror(actor):
    out={}
    for key in RIG:
        if key=='z':continue
        op,name=key.split('/')
        sign=-1 if (op=='fk' and name[-1] in 'YZ' or op=='pole' and name[-1]=='X') else 1
        out[key]=actor[op+'/'+opposite(name)]*sign
    return out


def limb(bone):
    for k,first in enumerate([7,11,14,18]):
        if bone in BONES[first:first+(3 if k<2 else 4)]:return k


def clamp(key,value):
    low,high=RANGES[key]
    return max(low,min(high,value))
