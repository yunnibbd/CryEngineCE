"""Win64 character import, sculpt, links, colour and animation controls."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tkinter import filedialog
from workshop import pick,entry,fmt
from rig_asset import EDIT,load_asset,convert_person,fit_item,ORDER
from live_pose import defaults,install
from world import people
from director import MOVES,check_machine
from rig import TIP
from brush import Brush


from portrait_ui import PortraitUI


class StageUI(PortraitUI):
    def stage_setup(self):
        self.task=None
        self.bake_job=None
        self.brush=Brush()
        self.stage_slots={}

    def start_bake(self,rate,groups=None):
        from copy import deepcopy
        from threading import Event
        if self.bake_job:raise ValueError('烘焙正在进行')
        self.pause()
        self.interaction.play=self.logic_enabled=False
        snapshot=deepcopy(self.doc.data)
        clone=type(self.doc)()
        clone.data=deepcopy(snapshot)
        stop=Event()
        meter=[0]
        def progress(i,total):
            if stop.is_set():raise InterruptedError('烘焙已取消')
            meter[0]=int(100*i/total)
        pool=ThreadPoolExecutor(max_workers=1)
        from pose_cache import replace
        future=pool.submit(replace,clone,rate,groups or (),progress)
        self.bake_job=future,clone,snapshot,stop,meter
        pool.shutdown(wait=False)
        self.refresh()

    def finish_bake(self):
        future,clone,before,cancel,meter=self.bake_job
        if not future.done():
            self.message.set(f'正在烘焙接触和关节    {meter[0]}%')
            return
        self.bake_job=None
        try:
            steps=future.result()
            if cancel.is_set():raise InterruptedError('烘焙已取消')
            if self.doc.data!=before:raise ValueError('场景已变动，未覆盖现有数据。请重新烘焙。')
            self.doc.checkpoint()
            self.doc.world['bakes']=clone.world['bakes']
            self.doc.world.pop('pose_cache',None)
            if 'pose_cache' in clone.world:self.doc.world['pose_cache']=clone.world['pose_cache']
            self.seek(self.t)
            self.message.set(f"已烘焙 {steps} 个物理步，{len(clone.world['bakes'])} 条轨道")
        except Exception as error:
            if self.testing:raise
            self.message.set(str(error))
        self.refresh()

    def stage_tick(self):
        if self.bake_job:self.finish_bake()
        if not self.task or not self.task[0].done():return
        future,world,who,key,kind,name=self.task
        self.task=None
        try:
            data=future.result()
            if world is not self.doc.world or who and self.doc.nodes.get(who,{}).get('skeleton')!=key:
                raise ValueError('场景或装配已变动，保留导入缓存，未替换当前角色')
            old=self.info_for(who) if who else None
            n=install(self.doc,data,name,who)
            from portrait import configure
            configure(self.doc,n,self.doc.nodes[n].get('portrait',{}).get('enabled',True))
            if old:
                start=len(old['parts'])
                for part in old['parts']:
                    if part['kind']!=kind:continue
                    if kind=='hair' or part['name'] in [p['name'] for p in data['parts'][start:]]:
                        for i in part['slots']:self.s[n][f'mat/{i}/visible']=0
                self.stage_slots[n,'part']=start
            self.edit_nodes([n])
            self.switch('装配')
            self.message.set(f"{name}   ·   {len(data['bones'])} 根骨骼   ·   {len(data['native'])} 个源形态   ·   {data['vertices']:,} 顶点")
        except Exception as error:
            if self.testing:raise
            self.message.set('导入失败  '+str(error))

    def stage_import(self,path,kind,options):
        if self.task:raise ValueError('已有资源正在转换')
        key=self.doc.nodes[self.active].get('skeleton')
        who=None if kind=='person' else self.active
        if who:
            if not key:raise ValueError('请先选择导入的人物')
            self.doc.guard(who)
        pool=ThreadPoolExecutor(max_workers=1)
        job=pool.submit(convert_person,path,options) if not who else pool.submit(fit_item,key,path,kind,**options)
        self.task=job,self.doc.world,who,key,kind,Path(path).stem
        pool.shutdown(wait=False)
        self.message.set('后台装配中    '+Path(path).name)

    def info_for(self,who):
        key=self.doc.nodes[who].get('skeleton')
        return load_asset(key) if key else None

    def default_value(self,g,k):
        from studio_model import scene
        from world import OBJECT
        if k.startswith(('joint/','morph/','mat/')):return defaults(self.info_for(g))[k]
        return (OBJECT if g.startswith('o') else scene()['A' if g.startswith('p') else g])[k]

    def stage_pick(self,box,key,values,initial=None):
        index=self.active,key
        def choose(k):
            self.stage_slots[index]=k
            self.refresh()
        n=self.stage_slots.get(index,initial)
        if n not in values:n=next(iter(values))
        pick(box,values,n,choose)
        return n

    def surface(self,b,g,slot=None):
        keys=['baseR','baseG','baseB','rough','metal','glow'] if slot is None else [
            f'mat/{slot}/'+key for key in ('red','green','blue','roughness','metal','glow')]
        self.controls(b,g,[(k,t,0,8 if i==5 else 1) for i,(k,t) in enumerate(zip(keys,['红','绿','蓝','粗糙度','金属度','发光']))])
        self.row(b,[('恢复材质',lambda:self.change(g,**{k:self.default_value(g,k) for k in keys}))])

    def assembly(self):
        a=self.active
        info=self.info_for(a)
        b=self.section('人物与外部网格')
        self.info(b,'人物需要人形骨架。可选 FBX、glTF、GLB、Blend。衣物和发型还支持无骨架 OBJ。')
        exclude=entry(b,'排除网格名','')
        only=entry(b,'仅取网格名','')
        mapping=entry(b,'骨名映射','')
        self.info(b,'多个名字用逗号分隔。自定义骨名可填 hip=Pelvis,head=Head。Joy 导入时可排除单独的 Arms。')
        def names(fn):return [n.strip() for n in fn().split(',') if n.strip()]
        def add(kind):
            path=filedialog.askopenfilename(parent=self.win,filetypes=[('三维模型','*.fbx *.blend *.glb *.gltf'+(' *.obj' if kind!='person' else ''))])
            if not path:return
            if kind=='person':
                opts=dict(exclude=names(exclude),only=names(only),
                          mapping={k.strip():v.strip() for k,v in (item.split('=',1) for item in names(mapping))})
            else:
                values=tuple(float(t) for t in adjustment().split(','))
                if len(values)!=4:raise ValueError('偏移 3 项及缩放 1 项，用半角逗号分隔')
                opts=dict(align=align(),margin=float(gap())*.001,adjust=values,only=names(only))
            self.stage_import(path,kind,opts)
        self.row(b,[('导入可编辑人物',lambda:add('person')),('通用道具及动作',self.model)])
        if not info:return
        b=self.section('衣物与发型  /  '+fmt(self.doc,a))
        align=pick(b,dict(source='与人物共用源坐标',auto='自动贴合头部或上衣',lower='下装按胯部预对齐',full='全身装按高度预对齐',studio='已在工作室坐标中'))
        gap=entry(b,'间隙 mm',5)
        adjustment=entry(b,'XYZ 米及倍率','0,0,0,1')
        self.row(b,[('装配衣物',lambda:add('garment')),('装配发型',lambda:add('hair'))])
        self.info(b,'同名衣物或上一款独立发型会切为隐藏，可在下方换回。跨骨架请先核对绑定姿态和尺寸。')
        parts=info['parts']
        index=self.stage_pick(b,'part',{i:f"{i+1}    {p['name']}    {'显示' if any(self.s[a][f'mat/{j}/visible'] for j in p['slots']) else '隐藏'}" for i,p in enumerate(parts)})
        part=parts[index]
        def wear(on):
            fields={f'mat/{i}/visible':int(on and not info['materials'][i].get('hidden')) for i in part['slots']}
            if on and part['kind']!='body':
                for other in parts:
                    if other is not part and (other['name']==part['name'] or part['kind']==other['kind']=='hair'):
                        fields.update({f'mat/{i}/visible':0 for i in other['slots']})
            self.change(a,**fields)
        if part['kind']!='body':self.row(b,[('穿戴此件',lambda:wear(True)),('收起此件',lambda:wear(False))])
        b=self.section('分区材质    /    '+part['name'])
        i=self.stage_pick(b,'material',{i:str(i+1)+'   '+info['materials'][i]['name'] for i in part['slots']})
        self.surface(b,a,i)
        self.surfaces(a,info,i)

    def sculpt(self):
        a=self.active
        info=self.info_for(a)
        b=self.section('视口塑形')
        if not info:
            self.info(b,'当前是内置角色，可在细调页编辑。导入原骨架人物后可使用鼠标塑形。')
            self.row(b,[('导入人物',lambda:self.switch('装配')),('内置形态',lambda:self.switch('细调'))])
            return
        choices={'auto':'自动拾取',**EDIT}
        pick(b,choices,self.brush.region,lambda k:setattr(self.brush,'region',k))
        self.info(b,'在人物上左右拖动，鼻梁、眉高和下巴用上下拖动。按住 Shift 微调。双击参数名复位。')
        self.row(b,[('全身',self.single),('面部',self.face),('记录外观',lambda:self.stage_key('look'))])
        b=self.section('引擎人物运行时')
        self.row(b,[('原生骨骼与蒙皮',lambda:self.change(a,nativeRuntime=1-self.actor['nativeRuntime']),bool(self.actor['nativeRuntime'])),
                    ('引擎手脚 IK',lambda:self.change(a,engineIK=1-self.actor['engineIK']),bool(self.actor['engineIK']))])
        drivers={'':'独立动作'}
        drivers.update({n:fmt(self.doc,n) for n in people(self.s) if n!=a and self.doc.nodes[n].get('skeleton') and not self.doc.nodes[n].get('retargetFrom')})
        select=pick(b,drivers,self.doc.nodes[a].get('retargetFrom',''))
        def retarget():
            if not self.editable(a):return
            self.doc.set_retarget(a,select())
            self.send(True)
        self.row(b,[('应用动作来源',retarget)])
        b=self.section('人物形态')
        self.controls(b,a,[('width','腰围',-1,1),('build','体型',0,.8),('face','脸型',0,1),('smile','微笑',0,1),('blink','眨眼',0,1)])
        native={i:v['name'] for i,v in enumerate(info['morphs']) if v['name'] in info['native']}
        if native:
            b=self.section(f'源形态    /    {len(native)}')
            i=self.stage_pick(b,'morph',native)
            m=info['morphs'][i]
            self.controls(b,a,[(f'morph/{i}','源权重',min(0,m['min']),max(m['max'],.001))])
        b=self.section('分区塑形')
        self.controls(b,a,[(f'morph/{i}',EDIT[m['name'][5:]],-1.,1.) for i,m in enumerate(info['morphs']) if m['name'][5:] in EDIT])
        b=self.section('源骨骼    /    '+str(len(info['bones'])))
        i=self.stage_pick(b,'bone',{i:b['name'] for i,b in enumerate(info['bones'])},info['mapping']['head'])
        self.info(b,'关节角度叠加在绑定姿态上。手脚受 IK 控制时可在骨骼页调低对应权重。')
        self.controls(b,a,[(f'joint/{i}/{k}',k+' 角度',-180,180) for k in 'XYZ'])
        self.row(b,[('记录姿态',lambda:self.stage_key('body')),('清除本关节旋转',lambda:self.change(a,**{f'joint/{i}/{k}':0. for k in 'XYZ'}))])

    def stage_key(self,track):
        self.set_track(track)
        self.key()

    def open_stills(self):
        import os
        folder=self.lib/'Screens'
        folder.mkdir(exist_ok=True)
        os.startfile(folder)

    def grading(self):
        b=self.section('引擎路径追踪')
        self.info(b,'直接捕获当前关卡、人物、道具、灯光和材质。静帧采样期间保持画面静止。')
        still_modes={11:'完整场景 · 自动',12:'完整场景 · GPU 软件',13:'完整场景 · CPU'}
        live_modes={9:'完整场景 · 自动 GPU',10:'完整场景 · GPU 软件'}
        if self.atelier:
            still_modes.update({1:'摄影棚独立成片 · 自动',6:'摄影棚独立成片 · GPU',2:'摄影棚独立成片 · CPU'})
            live_modes.update({7:'摄影棚独立预览 · 自动 GPU',8:'摄影棚独立预览 · GPU 软件'})
        backend=pick(b,still_modes,11)
        width=pick(b,{640:'640 × 360',1280:'1280 × 720',1920:'1920 × 1080'},1280)
        samples=pick(b,{n:f'{n} 次 / 像素' for n in (4,16,32,48,64,128,256)},48)
        exposure=entry(b,'成片曝光 EV',-.82)
        self.row(b,[('渐进路径追踪',lambda:self.film_start(width(),samples(),float(exposure()),backend())),('光栅视口',self.film_live)])
        realtime=pick(b,live_modes,9)
        live_samples=pick(b,{n:f'{n} 次 / 像素 / 帧' for n in (1,2,4)},1)
        pick(b,{n:f'材质分辨率 {n}' for n in (128,256,512,1024)},int(self.s['view']['traceTextures']),lambda v:self.change('view',traceTextures=v))
        self.row(b,[('实时路径追踪',lambda:self.realtime_trace(width(),live_samples(),float(exposure()),realtime()))])
        self.row(b,[('打开成片文件夹',self.open_stills)])
        b=self.section('舞台环境')
        s=self.s['view']
        def switches(rows):
            self.row(b,[(title,lambda k=k:self.change('view',**{k:1-s[k]}),bool(s[k])) for k,title in rows])
        switches([('grading','环境编辑'),('fogEnable','雾'),('shadows','阴影'),('reflections','屏幕反射'),('vignette','暗角')])
        if s['grading']:
            self.controls(b,'view',[('sunPower','日光',0,12),('skyPower','天空倍率',0,4),('exposure','灯光 EV',-4,4)])
            for key,label in (('sun','太阳'),('fog','雾色')):
                self.controls(b,'view',[(key+k,label+t,0,1) for k,t in zip('RGB','红绿蓝')])
            b=self.section('调色与后处理')
            self.controls(b,'view',[('brightness','亮度',0,2),('saturation','饱和度',0,2),('contrast','对比度',0,2),('bloom','泛光',0,2)])
        else:self.info(b,'环境编辑关闭时沿用关卡设置。打开后可调整日光、天空、雾色、灯光曝光和后期效果。')
        self.row(b,[('四灯布光',lambda:self.switch('灯光')),('新增点光',lambda:self.new_node('light')),('新增色块',lambda:self.new_node('block'))])
        ids={n:fmt(self.doc,n) for n,node in self.doc.nodes.items() if node['kind'] not in ('person','group')}
        if not ids:return
        b=self.section('道具与点光源')
        n=next((k for k in ids if k in self.selection),next(iter(ids)))
        pick(b,ids,n,lambda k:self.edit_nodes([k]))
        p=self.s[n]
        if self.doc.nodes[n]['kind']=='light':
            self.row(b,[('投射阴影',lambda:self.change(n,castShadow=1-p['castShadow']),bool(p['castShadow']))])
            self.controls(b,n,[('red','红',0,1),('green','绿',0,1),('blue','蓝',0,1),('level','亮度',0,20),('radius','范围',.05,20)])
        else:self.surface(b,n)

    def contact_panel(self):
        sim=self.interaction
        a=self.active
        b=self.section('关节抓取与接触')
        def toggle():
            if not sim.play:self.doc.checkpoint()
            sim.play=not sim.play
            sim.contacts.clear()
            self.refresh()
        def restore():
            self.brush.restore=not self.brush.restore
            self.refresh()
        self.row(b,[('停止接触' if sim.play else '开始接触',toggle,sim.play),
                    ('松手复位',restore,self.brush.restore),
                    ('参与碰撞',lambda:self.change(a,interaction=1-self.actor['interaction']),bool(self.actor['interaction']))])
        self.info(b,'在视口拖动头、躯干、手脚、肩、肘、髋或膝，按住 Shift 改变深度。锁定人物可作为静态接触对象。关闭松手复位可保留姿态。')
        self.row(b,[('站立',self.stand),('道具抓取',lambda:self.switch('抓取')),('烘焙',lambda:self.switch('导演'))])
        targets={n:fmt(self.doc,n) for n in people(self.s) if n!=a}
        b=self.section('多人约束   /   末端跟随')
        limb=pick(b,dict(enumerate(['右手','左手','右脚','左脚'])))
        other=pick(b,targets,next((n for n in targets if self.s[n]['visible']),None))
        joint=pick(b,{i:k for i,k in enumerate(ORDER)},8)
        xyz=entry(b,'世界偏移 XYZ','0,0,0')
        def connect():
            self.doc.link_pose(a,limb(),other(),joint(),[float(t) for t in xyz().split(',')])
            self.send(True)
        self.row(b,[('绑定关节',connect),('切换身体 IK',lambda:self.change(a,bodyIK=1-self.actor['bodyIK']),bool(self.actor['bodyIK']))])
        def unlink(i):
            self.doc.link_pose(a,i)
            self.send(True)
        for l in self.doc.world['duets']:
            if l['who']==a:
                self.info(b,TIP[l['limb']]+' → '+fmt(self.doc,l['target'])+' / '+ORDER[l['joint']])
                self.row(b,[('解除跟随',lambda i=l['limb']:unlink(i))])

    def direct(self):
        from copy import deepcopy
        from logic import COMPARE
        d=self.doc
        a=self.active
        b=self.section('动作状态机   /   '+fmt(d,a))
        m=d.world['machines'].get(a)
        def apply(states,edges,first=None,start=0.):
            d.machine(a,states,edges,first,start)
            self.seek(self.t)
            self.refresh()
        def sequence():
            ids=['wave','squat','turn','walk']
            edges=[dict(source=x,dest=y,after=2.,fade=.2) for x,y in zip(ids,ids[1:])]
            apply({n:n for n in ids},edges)
        self.info(b,'先添加动作状态，再指定转换方向和条件。按 F5 播放，编排页可叠加半身或表情。关键帧对同一通道优先。')
        self.row(b,[('四段示例',sequence),('动作分层',lambda:self.switch('编排')),('清空状态机',lambda:apply({},[]))])
        opts=MOVES.copy()
        if self.preview:opts['preview']='编排页 · '+self.preview[0]
        source=pick(b,opts)
        title=entry(b,'状态名','')
        def add():
            states={}
            if m:
                for key,l in m['states'].items():
                    frames={}
                    for field,values in l['channels'].items():
                        for t,v in values:frames.setdefault(str(t),{})[field]=v
                    states[key]=dict(keys=frames,duration=l['span'])
            name=title().strip() or opts[source()]
            states[name]=self.preview[1] if source()=='preview' else source()
            apply(states,m['edges'] if m else [],m['first'] if m else name,m['start'] if m else self.t)
        self.row(b,[('添加或替换状态',add)])
        if m:
            b=self.section('转换规则   /   初始状态 '+m['first'])
            opts2={k:MOVES.get(k,k) for k in m['states']}
            start=pick(b,opts2,m['first'])
            dest=pick(b,opts2,next(reversed(opts2)))
            after=entry(b,'等待秒数',2.)
            fade=entry(b,'混合秒数',.2)
            variable=pick(b,{'':'无条件',**{k:k for k in d.world['variables']}})
            op=pick(b,{k:k for k in COMPARE},'>=')
            threshold=entry(b,'变量阈值',1.)
            def edit(kind,index=None):
                d.guard(a)
                updated=deepcopy(m)
                if kind=='add':
                    edge=dict(source=start(),dest=dest(),after=float(after()),fade=float(fade()))
                    if variable():edge['when']=[variable(),op(),float(threshold())]
                    updated['edges'].append(edge)
                elif kind=='first':updated['first']=start()
                else:updated['edges'].pop(index)
                check_machine(updated,a,d.world,d.state)
                d.checkpoint()
                d.world['machines'][a]=updated
                self.seek(self.t)
                self.refresh()
            self.row(b,[('新增转换',lambda:edit('add')),('以起点开始',lambda:edit('first'))])
            for i,edge in enumerate(m['edges']):
                label=opts2[edge['source']]+' → '+opts2[edge['dest']]+'   '+str(edge['after'])+' 秒'
                if edge.get('when'):label+='   '+''.join(map(str,edge['when']))
                self.row(b,[('移除   '+label,lambda i=i:edit('drop',i))])
        b=self.section('物理烘焙   /   时间轴区间')
        self.info(b,'以 120 Hz 模拟接触，保存人物根位移、绑定的手脚目标和动态道具的位移、朝向。烘焙层覆盖区间内的同名通道，可清除或撤销。')
        rate=pick(b,{i:f'{i} 帧 / 秒' for i in (12,15,24,30,48,60,120)},30)
        if self.bake_job:
            self.row(b,[('取消烘焙',self.bake_job[3].set)])
            return
        def clear():
            d.clear_bakes()
            self.seek(self.t)
            self.refresh()
        from pose_cache import TRACKS,status
        fields={k:pick(b,{True:'包含 '+v,False:'实时 '+v}) for k,v in TRACKS.items()}
        self.row(b,[('烘焙接触与动力学',lambda:self.start_bake(rate(),[k for k,fn in fields.items() if fn()])),('清除 '+str(len(d.world['bakes']))+' 条烘焙轨道',clear)])
        cache=d.world.get('pose_cache')
        if cache:
            self.info(b,status(d) or f"绑定 v{cache['version']}   {cache['rate']} fps    {len(cache['cast'])} 人    "+' / '.join(TRACKS[k]for k in cache['groups']))
            def toggle():
                self.doc.checkpoint()
                cache['play']=not cache['play']
                self.seek(self.t)
                self.refresh()
            self.row(b,[('切回实时计算' if cache['play'] else '使用烘焙数据',toggle)])
