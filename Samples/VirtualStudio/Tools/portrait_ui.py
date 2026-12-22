"""V9 controls share the scene checkpoint stack with pose and lighting edits."""
from tkinter import filedialog
from pathlib import Path
from workshop import pick,entry
from portrait import configure,MAPS,ROLES,PT_MODELS,slots


class PortraitUI:
    def tune(self,slot=None,edits=None,enabled=True,**kw):
        n=self.active
        if not self.editable(n):return
        self.pause()
        self.doc.checkpoint()
        configure(self.doc,n,enabled,slot,edits,**kw)
        self.send(True)

    def surfaces(self,n,info,i):
        from portrait import PROPS
        cfg=self.doc.nodes[n].get('portrait',{})
        m=info['materials'][i]
        box=self.section('材质检查    /    '+m['name'])
        active=cfg.get('enabled',False)
        self.row(box,[('切回 V8' if active else '启用近景材质',lambda:self.tune(enabled=not active))])
        if not active:return
        _,kind,params,maps=next(r for r in slots(info,cfg) if r[0]==i)
        part=info['parts'][m['part']]
        self.info(box,'镜像 UV 三角面 %s    退化 UV 回退 %s'%(part.get('negative_uv','旧数据'),part.get('degenerate_uv','旧数据')))
        for warning in m.get('issues',[]):self.info(box,warning)
        preset=pick(box,ROLES,kind)
        self.row(box,[('应用类型',lambda:self.tune(i,dict(role=preset()))),('恢复此槽',lambda:self.tune(i))])
        k=self.stage_pick(box,'map',{k:label+('  ●' if 'file' in maps.get(k,{}) else '') for k,label in MAPS.items()})
        item=maps.get(k,{})
        self.info(box,'   '.join(str(item[v]) for v in ('source','space','channel','usage','value','file') if v in item) or '使用源材质或预设')
        channel=pick(box,dict(RGB='彩色',R='红',G='绿',B='蓝',A='透明'),item.get('channel','RGB'))
        def repair():
            path=filedialog.askopenfilename(filetypes=[('贴图','*.png *.jpg *.tga *.bmp *.tiff *.dds')])
            if path:self.tune(i,dict(maps={k:dict(file=str(Path(path).resolve()),source=Path(path).name,channel=channel())}))
        self.row(box,[('替换或补回',repair),('移除此输入',lambda:self.tune(i,dict(maps={k:{}})))])
        sw=cfg.get('switch',PROPS)
        labels=dict(skin='皮肤',micro='微法线',eye='眼睛',hair='头发',cloth='衣物',sss='散射',contact='接触阴影',fill='补光')
        for a,b in zip(list(labels)[::2],list(labels)[1::2]):
            self.row(box,[(('● ' if sw[key] else '○ ')+labels[key],lambda key=key:self.tune(switch={key:not sw[key]})) for key in (a,b)])
        parameters={'face':[('scatter','散射',1.19),('transmission','透射',.055),('highlightStrength','镜面高光',.039)],
                    'iris':[('depth','虹膜深度',.0018),('refraction','角膜折射',.009)],
                    'hair':[('highlight','高光宽度',1.65),('transmission','透光',.48),('cutout','透明阈值',m.get('alpha',0)),('order','排序',0)]}
        fields={k:entry(box,t,params.get(k,v)) for k,t,v in parameters.get('face' if kind=='skin' else kind,[])}
        colours={}
        if kind=='hair':
            for key,label in [('rootRGB','发根 RGB 倍率'),('tipRGB','发梢 RGB 倍率')]:
                colours[key]=entry(box,label,','.join(map(str,params.get(key,[1.,1.,1.]))))
        def adjust():
            edits={k:float(read()) for k,read in fields.items()}
            for k,read in colours.items():edits[k]=vector(read(),3,0.,3.)
            if not all(0<=v<=(127 if k=='order' else 4) for k,v in edits.items() if k not in colours):raise ValueError('参数超出范围')
            self.tune(i,edits)
        if fields:self.row(box,[('更新着色参数',adjust)])
        from trace_scene import optical_model,optical_values,TEXTILE,EYE
        optical=self.section('路径追踪材质')
        selected=pick(optical,PT_MODELS,params.get('ptModel','auto'))
        model=optical_model(kind,m['name'],params)
        self.info(optical,'实际光学模型 · '+PT_MODELS[model])
        self.row(optical,[('应用光学模型',lambda:self.tune(i,dict(ptModel=selected())))])
        defaults,absorption=optical_values(model,params)
        shared=[('ior','折射率'),('normalStrength','法线强度'),('detailStrength','细节法线')]
        if model in ('hair','lash'):
            fields=shared+[('anisotropy','纵向高光'),('azimuthRoughness','方位粗糙度'),
                          ('cuticleTilt','毛鳞片角度 rad'),('fiberScatter','密集发束散射'),('fiberDiameter','直径 m'),
                          ('transmission','透射')]
        elif model in EYE:
            fields=shared+[('innerIor','内部折射率'),('outerIor','外侧折射率'),('irisDepth','虹膜深度 m'),
                          ('pupilScale','瞳孔半径比例'),('coatWeight','湿润层'),('coatRoughness','角膜粗糙度'),
                          ('thickness','光学厚度 m')]
        elif model in TEXTILE:
            fields=shared+[('anisotropy','经纬高光'),('sheen','纤维光泽'),('sheenRoughness','纤维粗糙度'),
                          ('coatWeight','表层反射'),('coatRoughness','表层粗糙度'),
                          ('transmission','透光率'),('thickness','厚度 m')]
        else:fields=shared
        values={k:entry(optical,label,defaults[k]) for k,label in fields}
        extinction=entry(optical,'RGB 吸收系数 1/m',','.join(map(str,absorption)))
        def optical_adjust():
            edits={k:float(read()) for k,read in values.items()}
            if 'irisDepth' in edits:edits['depth']=edits.pop('irisDepth')
            edits['absorption']=vector(extinction(),3,0.,1.e7)
            optical_values(model,{**params,**edits})
            self.tune(i,edits)
        self.row(optical,[('保存光追参数',optical_adjust)])
        if model in ('hair','lash'):
            self.row(optical,[('● 单丝 UV' if params.get('strandRibbon') else '○ 发片 UV',
                               lambda:self.tune(i,dict(strandRibbon=not params.get('strandRibbon',False))))])
        self.row(box,[('眼神与口型',lambda:self.switch('表情')),('衣发与穿插',lambda:self.switch('衣发'))])

    def profile(self):
        n=self.active
        cfg=self.doc.nodes[n].get('portrait')
        if not cfg or not cfg.get('enabled'):
            b=self.section('外部人物')
            if self.info_for(n):self.row(b,[('启用当前人物近景设置',self.tune)])
            else:self.row(b,[('导入带骨架的人物',lambda:self.switch('装配'))])
            return
        return cfg

    def expression_panel(self):
        from portrait_rig import mapping
        from character import VISEMES,FACE_ACTIONS
        cfg=self.profile()
        if not cfg:return
        n=self.active
        info=self.info_for(n)
        cap=cfg['support']
        b=self.section('眼神与近景')
        self.info(b,'眼球骨骼 · 双眼会聚和上睑跟随' if cap['bones'] else
                  ('无眼球骨骼 · 平面眼片仅位移' if cap['card'] else '无眼球骨骼 · 表面位移近似') if cap['eyes'] else '缺少独立眼部网格')
        self.controls(b,n,[('eyeYaw','视线水平',-30,30),('eyePitch','视线上下',-22,22),('blink','眨眼',0,1),('smile','微笑',0,1)])
        from world import people
        values={0:'自由视线',**{i+1:self.doc.nodes[who]['name'] for i,who in enumerate(people(self.s)) if who!=n}}
        pick(b,values,int(self.s[n]['lookAt']),lambda k:self.change(n,lookAt=k))
        if cap['bones']:
            cv=entry(b,'会聚角 °',cfg.get('convergence',1.25))
            self.row(b,[('应用会聚',lambda:self.tune(convergence=max(0,min(5,float(cv())))))])
        head=info['bones'][info['mapping']['head']]['pivot'][2]
        def close(angle):
            p=self.s[n]
            self.change('view',distance=.68,x=p['x'],y=p['y'],z=p['z']+p['size']*(head+.016),pitch=1.,yaw=(p['angle']+angle+180)%360-180)
        self.row(b,[('正脸',lambda:close(0)),('斜侧',lambda:close(45)),('侧脸',lambda:close(90))])
        b=self.section('口型映射   /   原生形态 '+str(len(info['native'])))
        bindings=mapping(info,cfg)
        def desc(v):return '原生 '+v if v else ('程序修形' if cap['mouth'] else '缺少口部')
        label=self.stage_pick(b,'viseme',{k:k+'    '+(desc(v) if v!='-' else '停用') for k,v in bindings.items()})
        dest=pick(b,{'':'自动程序修形','-':'停用',**{v:v for v in info['native']}},bindings[label])
        self.controls(b,n,[(VISEMES[label],label,0.,1.)])
        self.row(b,[('绑定口型',lambda:self.tune(mapping={**bindings,label:dest()})),('复位表情',lambda:self.change(n,blink=0,smile=0,eyeYaw=0,eyePitch=0,lookAt=0,**dict.fromkeys([*VISEMES.values(),*FACE_ACTIONS],0.)))])
        b=self.section('面部动作单元')
        action=self.stage_pick(b,'face_action',FACE_ACTIONS)
        action_bindings=cfg.get('actionMapping',{})
        source=pick(b,{'':'自动识别或形态修正','-':'停用',**{v:v for v in info['native']}},action_bindings.get(action,''))
        self.row(b,[('绑定源形态',lambda:self.tune(actionMapping={**action_bindings,action:source()}))])
        self.controls(b,n,[(key,label,0.,1.) for key,label in FACE_ACTIONS.items()])

    def wardrobe_panel(self):
        import json
        from portrait_rig import ZONES
        cfg=self.profile()
        if not cfg:return
        n=self.active
        cap=cfg['support']
        b=self.section('碰撞范围与局部修正')
        self.info(b,'额头 / 肩背 / 领口 / 腰部 / 腿部，单位 mm。1 为原始表面，增加数值向外留量。')
        zone=entry(b,'分区余量',','.join(map(str,cfg['zones'])))
        contact=entry(b,'接触遮蔽',','.join(map(str,cfg.get('contact',[1.]*4))))
        self.info(b,'面部 / 发根 / 领口 / 足底。前三项是绑定姿态遮蔽，足底控制全视口屏幕空间阴影长度。')
        self.row(b,[('应用分区',lambda:self.tune(zones=vector(zone(),5,0.,13.),contact=vector(contact(),4,0.,3.)))])
        def markers():
            path=filedialog.askopenfilename(filetypes=[('几何审计','*.json')])
            if not path:return
            rows=json.loads(Path(path).read_text(encoding='utf-8-sig'))
            marks=[dict(time=r['time'],part=item['part'],pairs=item['pairs'],xyz=item['centre_m'])
                for r in rows if r['actor']==self.doc.nodes[n]['name'] for item in r['events']]
            self.tune(marks=marks)
        self.row(b,[('导入穿插记录',markers),('清空标记',lambda:self.tune(marks=[]))])
        marks=cfg.get('marks',[])
        if marks:
            i=self.stage_pick(b,'fault',{i:f"{m['time']:.3f}s  {m['part']}  {m['pairs']} 对"for i,m in enumerate(marks)})
            self.info(b,'局部位置 m   '+', '.join(f'{v:.3f}' for v in marks[i]['xyz']))
            self.row(b,[('定位此帧',lambda:self.seek(marks[i]['time']))])
        region=pick(b,dict(enumerate(ZONES)),1)
        width=entry(b,'过渡半径 秒',.25)
        amount=entry(b,'向外 mm',2.)
        def add():
            item=dict(time=self.t,radius=float(width()),mm=float(amount()),zone=region())
            if not .01<=item['radius']<=60 or not -5<=item['mm']<=12:raise ValueError('无效修正值')
            self.tune(corrections=cfg.get('corrections',[])+[item])
        self.row(b,[('插入局部修正',add),('撤销',lambda:self.undo())])
        b=self.section('外部人物动力学')
        self.info(b,f"软体区 {cap['soft']}    布料 {cap['cloth']}    固定点 {cap['pins']}    发束 {cap['hair']}    接触代理 {cap['anchors']}")
        if not cap['cloth']:self.info(b,'没有独立的可动衣片，保留原有装配和蒙皮。')
        if not cap['hair']:self.info(b,'未识别独立发束或发梢，保留原有蒙皮。')
        gain=entry(b,'软体 / 衣 / 发',','.join(str(cfg['motion'][k]) for k in ['soft','garment','hair']))
        pin=entry(b,'固定区比例',cfg.get('anchor',{}).get('pin',.58))
        root=entry(b,'发根高差 m',cfg.get('anchor',{}).get('root',.115))
        def apply():
            anchor=dict(pin=float(pin()),root=float(root()))
            if not 0<=anchor['pin']<=1. or not 0<=anchor['root']<=.25:raise ValueError('固定点超出范围')
            self.tune(motion=dict(zip(['soft','garment','hair'],vector(gain(),3,0.,3.))),anchor=anchor)
        self.row(b,[('更新引导',apply),('烘焙与回放',lambda:self.switch('导演'))])


def vector(value,n,low,high):
    result=[float(q)for q in value.split(',')]
    if len(result)!=n or not all(low<=v<=high for v in result):raise ValueError(f'应填写 {n} 个 {low} 到 {high} 之间的数字，用逗号分隔')
    return result
