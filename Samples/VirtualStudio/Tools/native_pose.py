"""Convert local character control space to the desktop rig, in metres and degrees."""
import math

LIMBS = {
    'rHandControl':('hand','follow'), 'lHandControl':('left','leftPin'),
    'rFootControl':('foot','footPin'), 'lFootControl':('leftFoot','leftFootPin')
}
CONTROLS = set(LIMBS)|{'headControl','hipControl','chestControl'}

def xyz(p):
    if not isinstance(p,dict) or not all(k in p for k in 'xyz'):
        raise ValueError('姿态缺少三维分量')
    vec=tuple(float(p[k]) for k in 'xyz')
    if any(not math.isfinite(x) for x in vec):raise ValueError('姿态中存在无效数值')
    return vec

def read_controls(rows):
    controls={}
    for row in rows:
        name=row.get('id','')
        if name not in CONTROLS:continue
        if str(row.get('currentPositionState','')).lower()=='off':continue
        if 'localPosition' in row:
            x,y,z=xyz(row['localPosition'])
            if max(abs(x),abs(y),abs(z))>8:raise ValueError('姿态超出人物局部坐标范围')
            controls.setdefault(name,{})['target']=(-x,-z,y)
        if 'localRotation' in row and str(row.get('currentRotationState','')).lower()!='off':
            # Source axes (-X,-Z,Y) have negative determinant, invert the axial rotation.
            x,y,z=((a+180.)%360.-180. for a in xyz(row['localRotation']))
            controls.setdefault(name,{})['angles']=(x,-y,z)
    return controls

def apply(controls,fields,limited,skipped):
    def assign(k,v,a,b):
        fields[k]=min(b,max(a,v))
        if fields[k]!=v:limited.append(k)
    for name,(stem,flag) in LIMBS.items():
        v=controls.get(name,{})
        if 'target' in v:
            fields[flag]=1
            for axis,x in zip('XYZ',v['target']):
                assign(stem+axis,x,0 if axis=='Z' and 'Foot' in name else -2,2.5)
        if 'angles' in v:
            pitch,yaw,roll=v['angles']
            if 'Hand' in name:
                assign('wrist'+name[0].upper(),pitch,-80,80)
                if abs(yaw)+abs(roll)>.01:skipped.append(name+'.yaw/roll')
            elif abs(pitch)+abs(yaw)+abs(roll)>.01:skipped.append(name+'.rotation')
    hip=controls.get('hipControl',{})
    if 'target' in hip:
        x,y,z=hip['target']
        assign('crouch',(1.058647-z)/.31,0,1)
        assign('balance',y-.002956565-.11*fields['crouch'],-.2,.2)
        if abs(x)>.001:skipped.append('hipControl.lateral')
    if sum(map(abs,hip.get('angles',())))>.01:skipped.append('hipControl.rotation')
    chest=controls.get('chestControl',{})
    if 'angles' in chest:
        a,b,c=chest['angles']
        assign('lean',a,-45,45)
        assign('turn',b,-60,60)
        if abs(c)>.01:skipped.append('chestControl.roll')
    head=controls.get('headControl',{})
    if 'angles' in head:
        a,b,c=head['angles']
        fields['lookAt']=0
        assign('headTilt',a-fields.get('lean',0),-30,30)
        assign('headYaw',b-fields.get('turn',0),-62,62)
        if abs(c)>.01:skipped.append('headControl.roll')
    for key in ('chestControl','headControl'):
        if 'target' in controls.get(key,{}):skipped.append(key+'.position')
