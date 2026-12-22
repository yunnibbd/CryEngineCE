"""Win64 authoring controls. All durable edits are recorded in the scene document."""
import json
import math
from pathlib import Path
import tkinter as tk
from tkinter import ttk, simpledialog, filedialog
from studio_model import Document,POSE
from rig import TIP,BONES,TITLES,DIGITS,RANGES,limb
from world import people,resolve,locked,BASE,KINDS,LABELS,ANCHORS,ancestry
from interaction import Interaction
from logic import Logic,EVENTS,ACTIONS,COMPARE,install
from blend import easing
from manipulators import pin,TIPS
from tracks import TRACKS
import clips


def pick(parent,choices,cur=None,callback=None):
    values=list(choices)
    if not values:raise ValueError('无可选内容')
    box=ttk.Combobox(parent,state='readonly',values=list(choices.values()),font=('Microsoft YaHei UI',10))
    box.pack(fill='x',padx=3,pady=4)
    box.current(values.index(cur) if cur in values else 0)
    if callback:box.bind('<<ComboboxSelected>>',lambda _:callback(values[box.current()]))
    return lambda:values[box.current()]


def entry(parent,title,default):
    band=tk.Frame(parent,bg='#20262d')
    band.pack(fill='x',pady=3)
    tk.Label(band,text=title,bg='#20262d',fg='#c7d4dd',width=14,anchor='w').pack(side='left')
    e=tk.Entry(band,bg='#131a20',fg='#edf3f6',insertbackground='white',bd=0,font=('Microsoft YaHei UI',10))
    e.pack(side='left',fill='x',expand=True,ipady=4,padx=4)
    e.insert(0,str(default))
    return e.get


def fmt(doc,k):
    return doc.nodes[k]['name']+'   ·   '+(k if k in BASE else k[-4:])


class Workshop:
    def setup(self):
        self.interaction=Interaction()
        self.logic=None
        self.seq=[]
        self.bone='head'
        self.digit='rIndex'
        self.anchor='rHand'
        self.pose_buffer={}
        self.preview=None
        self.selected_object=None
        self.last_progress=0.
        self.live_edit=None
        self.logic_enabled=False
        self.last_world=None
        self.trigger='button'
        self.op='set'
        self.pending_import=None

    def sanitize(self):
        if self.last_world is not self.doc.world:
            self.logic=None
            self.logic_enabled=False
            self.interaction=Interaction()
            self.seq=[]
            self.last_world=self.doc.world
            if hasattr(self,'brush'):
                self.brush.drag=None
                self.brush.returning.clear()
                self.viewport.drag=None
        if self.active not in people(self.s):self.active='A'
        self.locked={n for n in self.doc.nodes if locked(self.doc.nodes,n)}
        self.selection.intersection_update(set(self.doc.nodes)|{'chair','car','0','1','2','3'})
        if not self.selection:self.selection={self.active}
        self.s.handles=tuple(self.selection) if self.tab=='层级' else ()
        self.s.local=self.interaction.local
        if self.selected_object not in self.s:self.selected_object=None
        if self.track_key=='object' and self.selected_object is None:self.track_key='all'

    def step_world(self,now):
        self.stage_tick()
        sim=self.interaction
        dt=now-self.last
        native=bool(self.s['view'].get('nativePhysics') or self.s['view'].get('spatialVR'))
        self.s.runtime_running=sim.play
        self.s.runtime_grips=dict(sim.follow)
        self.s.runtime_actor=self.active
        signature=(native,sim.play,self.s['view'].get('spatialVR'),self.active,tuple(sim.follow.items()))
        refresh=signature!=getattr(self,'native_interaction_signature',None)
        self.native_interaction_signature=signature
        if native:
            feedback=self.runtime.native_feedback()
            status=self.runtime.status()
            ready=status['ack']==self.runtime.counter
            changed=refresh or (ready and not self.runtime.native_enabled)
            if feedback and ready and feedback['serial']==status['ack']:
                changed=self.runtime.sync_native_bodies(self.doc,feedback) or changed
                stamp=feedback['stamp']
                if stamp!=getattr(self,'native_interaction_stamp',None):
                    self.native_interaction_stamp=stamp
                    sim.steps+=1 if sim.play else 0
                    import zlib
                    labels={zlib.crc32((k if n['kind']=='person' else 'g'+k).encode('ascii')):k for k,n in self.doc.nodes.items()}
                    sim.contacts={frozenset((labels[a],labels[b])) for a,b in feedback['contacts'] if a in labels and b in labels}
                    changed|=bool(sim.play or self.s['view'].get('spatialVR'))
        elif sim.play:
            people_now={n:self.runtime.joints(n) for n in people(self.s) if n in self.runtime.actors}
            changed=sim.advance(self.doc,dt,people_now)
        else:changed=refresh and self.runtime.native_enabled
        changed=self.brush.advance(self,dt) or changed
        if self.logic_enabled and self.logic:
            changed=self.logic.step(dt,self.t,sim.contacts) or changed
        if changed:
            self.runtime.send(self.s)
            self.update_bars()
        if self.live_edit and now-self.last_progress>.12:
            self.last_progress=now
            if self.tab=='逻辑' and self.logic:
                self.live_edit.configure(text='\n'.join(list(self.logic.trace)[-5:]) or '还没有触发记录')
            if self.tab=='抓取':
                self.live_edit.configure(text=f'物理步数 {sim.steps}     当前接触 {len(sim.contacts)} 组')
        if self.pending_import and self.pending_import.done():
            future=self.pending_import
            self.pending_import=None
            try:
                name,model=future.result()
                self.imported(name,model)
            except Exception as error:self.message.set(str(error))

    def actor_bar(self):
        ids=people(self.s)
        if len(ids)==4:
            self.row(self.content,[('角色 '+k+(' ·' if not self.s[k]['visible'] else ''),lambda k=k:self.select(k),k==self.active) for k in BASE])
        else:pick(self.content,{k:fmt(self.doc,k)+('' if self.s[k]['visible'] else '   ·   已隐藏') for k in ids},self.active,self.select)

    def objects(self,include_people=True):
        return {k:fmt(self.doc,k) for k,node in self.doc.nodes.items() if include_people or node['kind']!='person'}

    def chosen_nodes(self):
        return [k for k in self.doc.nodes if k in self.selection]

    def edit_nodes(self,ids):
        self.selection=set(ids)
        if not self.selection:self.selection={'A'}
        who=next((k for k in ids if k in people(self.s)),None)
        if who:self.active=who
        self.selected_object=next((n for n in ids if n.startswith('o')),None)
        self.logic=None
        self.logic_enabled=False
        self.interaction.drag=None
        self.interaction.follow.clear()
        self.seq=[]
        self.pause()
        self.send(True)

    def new_node(self,kind):
        count=sum(a['kind']==kind for a in self.doc.nodes.values())
        n=self.doc.add(kind,x=(count%5-2)*.45 if kind=='person' else 0.)
        self.edit_nodes([n])

    def lock_nodes(self,ids):
        self.doc.checkpoint()
        for n in ids:
            self.doc.nodes[n]['locked']=not self.doc.nodes[n]['locked']
        self.send(True)

    def mode(self,label):
        self.interaction.mode=label
        self.refresh()

    def hierarchy(self):
        b=self.section('场景树   ·   Ctrl 多选，按定位对准所选项')
        row=self.row
        for kinds in [('person','light','block','ball'),('group','chair','sedan')]:
            row(b,[('＋ '+LABELS[KINDS.index(k)],lambda k=k:self.new_node(k)) for k in kinds])
        tree=ttk.Treeview(b,show='tree',height=8,selectmode='extended')
        tree.pack(fill='x',pady=5)
        shown=set()
        for name in self.doc.nodes:
            for k in reversed(list(ancestry(self.doc.nodes,name))):
                if k in shown:continue
                shown.add(k)
                v=self.doc.nodes[k]
                title=v['name']+'    '+LABELS[KINDS.index(v['kind'])]
                if k in self.locked:title+='   锁定'
                if not self.s[k]['visible']:title+='   隐藏'
                tree.insert(v['parent'],'end',iid=k,text=title,open=True)
        ids=self.chosen_nodes() or [self.active]
        n=ids[0]
        tree.selection_set(*ids)
        tree.see(n)
        tree.bind('<ButtonRelease-1>',lambda _:self.edit_nodes(tree.selection()) if tree.selection() else None)
        def focus():
            obj=resolve(self.s)[n]
            self.change('view',focus=0,x=obj['x'],y=obj['y'],z=obj['z']+(.94 if 'size' in obj else 0),distance=3 if 'size' in obj else 1.9)
        def delete():
            self.doc.remove(ids)
            self.edit_nodes(['A'])
        def hidden():
            for i in ids:self.doc.guard(i)
            self.doc.checkpoint()
            for i in ids:self.s[i]['visible']=1-self.s[i]['visible']
            self.send(True)
        def rename():
            self.doc.guard(n)
            v=simpledialog.askstring('重命名','名称',initialvalue=self.doc.nodes[n]['name'],parent=self.win)
            if v:
                self.doc.checkpoint()
                self.doc.nodes[n]['name']=v
                self.refresh()
        row(b,[('显隐',hidden),('锁定切换',lambda:self.lock_nodes(ids)),('复制',lambda:self.edit_nodes(list(self.doc.clone(ids).values()))),
               ('成组',lambda:self.edit_nodes([self.doc.assemble(ids)])),('删除',delete)])
        row(b,[('定位',focus),('改名',rename),('导入子场景',self.subscene),('导入模型',self.model)])
        parent=pick(b,{'':'移至根级',**{k:'上级  '+fmt(self.doc,k) for k,a in self.doc.nodes.items()
                                   if a['kind']=='group' and k not in self.doc.subtree(ids)}},self.doc.nodes[n]['parent'])
        def attach():
            for k in ids:self.doc.guard(k)
            self.doc.checkpoint()
            try:
                for k in ids:self.doc.reparent(k,parent(),False)
            except Exception:
                self.doc.undo()
                raise
            self.send(True)
        def local():
            self.interaction.local=not self.interaction.local
            self.send(True)
        row(b,[('设置父级',attach),('局部轴' if self.interaction.local else '世界轴',local),('吸附 10 cm',self.snapping,self.snap)])
        self.info(b,'在视口拖动轴端的彩色圆点，或直接拖物体中心。分组只支持绕竖轴旋转和等比缩放。')
        b=self.section('变换    /    '+fmt(self.doc,n))
        row(b,[(m,lambda m=m:self.mode(m),self.interaction.mode==m) for m in ('移动','旋转','缩放')])
        fields=[(k,k.upper(),-6,6) for k in 'xyz']+[('angle','转向',-180,180)]
        kind=self.doc.nodes[n]['kind']
        if kind=='person':fields.append(('size','尺寸',.5,1.6))
        else:
            fields.append(('scale','缩放',.01,5))
            if kind not in ('group','light'):
                fields.extend([('pitch','俯仰',-180,180),('roll','侧倾',-180,180)])
                if kind!='ball':fields.extend([('s'+k,'比例 '+k.upper(),.01,5) for k in 'xyz'])
        if kind=='light':
            fields.extend([('level','强度',0,12),('radius','半径',.05,15),('red','红',0,1),('green','绿',0,1),('blue','蓝',0,1)])
        if self.doc.nodes[n].get('animated'):fields.append(('phase','原片进度',0,1))
        self.controls(b,n,fields)
        if n.startswith('o'):
            def object_track():
                self.selected_object=n
                self.set_track('object')
            row(b,[('选择此物体轨道',object_track,self.chosen==n+'.object')])

    def subscene(self):
        from import_scene import import_scene,documents
        file=filedialog.askopenfilename(parent=self.win,filetypes=[('场景和子场景','*.var *.json *.vstudio')])
        if not file:return
        names=[] if file.lower().endswith('.vstudio') else documents(file)
        index=0
        if len(names)>1:
            text='\n'.join(f'{i+1}   {Path(n).stem}' for i,(n,_) in enumerate(names[:15]))
            choice=simpledialog.askinteger('选择场景','输入编号\n'+text,minvalue=1,maxvalue=len(names),parent=self.win)
            if choice is None:return
            index=choice-1
        r=import_scene(self.doc,file,index)
        self.edit_nodes([r['root']])
        self.message.set(f"已导入 {len(r['nodes'])} 个节点，跳过或近似 {len(r['omitted'])} 项。"+'  '.join(r['omitted'][:3]))

    def model(self):
        if self.pending_import:raise ValueError('模型正在转换')
        file=filedialog.askopenfilename(parent=self.win,filetypes=[('模型和骨骼动画','*.fbx *.bvh *.gltf *.glb *.obj')])
        if not file:return
        from concurrent.futures import ThreadPoolExecutor
        from import_model import convert
        self.message.set('正在后台转换 '+Path(file).name)
        pool=ThreadPoolExecutor(max_workers=1)
        self.pending_import=pool.submit(lambda:(Path(file).stem,convert(file)))
        pool.shutdown(wait=False)

    def imported(self,name,data):
        from import_model import retarget
        clip=retarget(data)
        if 'asset' in data:
            n=self.doc.model(name,data,self.t)
            self.edit_nodes([n])
        if clip['duration']:
            self.preview=(name,clip)
            self.switch('编排')
        self.message.set(data.get('cache_warning') or f"{name}   顶点 {data.get('vertices',0)}   动作 {len(clip['keys'])} 帧   未映射 {len(clip['omitted'])} 项。"+
                         ('请在编排页选择角色并叠加。' if clip['duration'] else ''))

    def rig_panel(self):
        row=self.row
        a=self.active
        p=self.actor
        b=self.section('角色骨骼    /    FK 局部角度')
        def set_attr(k,v):
            setattr(self,k,v)
            self.refresh()
        pick(b,dict(zip(BONES,TITLES)),self.bone,lambda v:set_attr('bone',v))
        index=limb(self.bone)
        def toggle_lock():
            self.doc.lock_bone(a,self.bone)
            self.refresh()
        locked_here=self.bone in self.doc.world['locks'].get(a,[])
        row(b,[('解锁关节' if locked_here else '锁定关节',toggle_lock,locked_here),
               ('镜像',self.mirror),('复制姿态',lambda:set_attr('pose_buffer',{k:p[k] for k in POSE})),
               ('粘贴',lambda:self.change(a,**self.pose_buffer))])
        if index is not None:
            key='mix/'+TIP[index]
            row(b,[('FK',lambda:self.change(a,**{key:0}),p[key]==0),('IK',lambda:self.change(a,**{key:1}),p[key]==1)])
            self.controls(b,a,[(key,'IK 权重',0,1)])
        def fields(keys,labels):self.controls(b,a,[(k,title,*RANGES[k]) for k,title in zip(keys,labels)])
        fields(['fk/'+self.bone+c for c in 'XYZ'],['旋转 '+c for c in 'XYZ'])
        fields(['rotSpring/'+self.bone,'rotDrag/'+self.bone],['角度刚度','旋转阻尼'])
        def plant():
            self.doc.guard(a)
            self.doc.checkpoint()
            for i in (2,3):
                self.doc.world['bindings'].get(a,{}).pop(TIP[i],None)
                pin(p,i,self.runtime.joints(a)[TIPS[i]],True)
                p['mix/'+TIP[i]]=1
            self.send(True)
        row(b,[('固定双脚',plant),('全身联动',lambda:self.change(a,bodyIK=1-p['bodyIK']),bool(p['bodyIK'])),
               ('保存姿态',lambda:self.preset('pose',True)),('载入',lambda:self.preset('pose'))])
        b=self.section('手指控制')
        pick(b,dict(zip(DIGITS,[s+k for s in ('右','左') for k in ('拇指','食指','中指','无名指','小指')])),self.digit,lambda v:set_attr('digit',v))
        fields(['curl/'+self.digit,'spread/'+self.digit],['弯曲','张开'])
        b=self.section('位置与旋转跟随')
        pick(b,dict(zip(ANCHORS,['右手','左手','右脚','左脚','骨盆','胸部','头部'])),self.anchor,lambda v:set_attr('anchor',v))
        i=ANCHORS.index(self.anchor)
        link=self.doc.world['bindings'].get(a,{}).get(self.anchor,{})
        target=pick(b,{'':'无目标',**{n:s for n,s in self.objects().items() if n!=a}},link.get('target'))
        offset=entry(b,'目标局部 XYZ',' '.join(str(x) for x in link.get('offset',[0,0,0])))
        def bind(orient=False,clear=False):
            self.doc.bind(a,i,'' if clear else target(),[float(s) for s in offset().split()],orient)
            self.send(True)
        items=[('绑定位置',bind),('解除',lambda:bind(clear=True))]
        if i<4:items.insert(1,('跟随位置和角度',lambda:bind(True),bool(link.get('orient'))))
        row(b,items)
        if i<4:
            fields(['spring/'+self.anchor,'drag/'+self.anchor],['位置刚度','阻尼'])
            fields(['pole/'+self.anchor+c for c in 'XYZ'],['弯曲方向 '+c for c in 'XYZ'])
        self.info(b,'位置刚度为 0 时直接跟随。躯干目标通过全身联动调整重心和脊柱，超出可达范围时限制关节角度。')

    def simulation(self):
        row=self.row
        sim=self.interaction
        b=self.section('视口物理交互')
        def toggle():
            if not sim.play:self.doc.checkpoint()
            sim.play=not sim.play
            self.s.runtime_running=sim.play
            self.send(True)
        def stop():
            self.interaction=Interaction()
            self.s.runtime_running=False
            self.s.runtime_grips={}
            self.runtime.reset+=1
            self.send(True)
        row(b,[('暂停' if sim.play else '运行',toggle,sim.play),('清除速度',stop),
               ('添加球体',lambda:self.new_node('ball')),('添加方块',lambda:self.new_node('block'))])
        row(b,[('CryPhysics 原生',lambda:self.change('view',nativePhysics=1-self.s['view']['nativePhysics']),bool(self.s['view']['nativePhysics'])),
               ('OpenXR 双手交互',lambda:self.change('view',spatialVR=1-self.s['view']['spatialVR']),bool(self.s['view']['spatialVR']))])
        self.info(b,'拖动道具后松手即可释放，Shift 可改变深度。选旋转后横拖可改变朝向。录制整场可保存物理轨迹。')
        self.live_edit=tk.Label(b,bg='#20262d',fg='#68dbc1')
        self.live_edit.pack()
        objects={k:v for k,v in self.objects(False).items() if self.doc.nodes[k]['kind'] not in ('group','light')}
        if not objects:return
        n=next((i for i in objects if i in self.selection),next(iter(objects)))
        pick(b,objects,n,lambda k:self.edit_nodes([k]))
        p=self.s[n]
        row(b,[(m,lambda m=m:self.mode(m),sim.mode==m) for m in ('移动','旋转')])
        row(b,[('动力学',lambda:self.change(n,dynamic=1-p['dynamic']),bool(p['dynamic'])),
               ('接触碰撞',lambda:self.change(n,collision=1-p['collision']),bool(p['collision']))])
        self.controls(b,n,[('mass','质量',.02,10),('friction','地面摩擦',0,1),('bounce','弹性',0,1),
            ('stiffness','位置刚度',0,800),('drag','位置阻尼',0,80),('spin','旋转刚度',0,600),('angularDrag','旋转阻尼',0,80)])
        self.info(b,'CryPhysics 模式优先使用资源碰撞网格，缺失时生成球体或包围盒。原生弹性由物理表面材质提供。')

    def arrangement(self):
        row=self.row
        b=self.section('轨道与曲线    /    '+self.chosen)
        tracks={k:v for k,v in TRACKS.items() if k!='object' or self.selected_object}
        pick(b,tracks,self.track_key,self.set_track)
        graph=tk.Canvas(b,height=125,bg='#11181e',highlightthickness=0,cursor='crosshair')
        graph.pack(fill='x',padx=3,pady=3)
        track=self.chosen
        curve=self.doc.world['curves'].get(track,[.33,0.,.67,1.])[:]
        def draw(*_):
            graph.delete('all')
            w=graph.winfo_width()-26
            if w<1:return
            graph.create_line(13,112,13+w,13,fill='#34424b',dash=(3,4))
            for i in (0,2):
                x=13+curve[i]*w
                y=112-curve[i+1]*99
                graph.create_line(13+w*i/2,112-i*49.5,x,y,fill='#e6b870',width=2)
                graph.create_oval(x-5,y-5,x+5,y+5,fill='#e6b870')
            graph.create_line([(13+w*i/80,112-easing(curve,i/80)*99) for i in range(81)],fill='#68dbc1',width=2)
        def adjust(e,start=False):
            w=max(1,graph.winfo_width()-26)
            x,y=max(0,min(1,(e.x-13)/w)),max(0,min(1,(112-e.y)/99))
            if start:
                self.pause()
                self.doc.checkpoint()
                graph.point=min((0,2),key=lambda i:math.dist((x,y),curve[i:i+2]))
            i=graph.point
            curve[i:i+2]=[min(curve[2],x) if i==0 else max(curve[0],x),y]
            self.doc.world['curves'][track]=curve[:]
            self.doc.evaluate(self.t)
            self.send()
            draw()
        graph.bind('<Configure>',draw)
        graph.bind('<Button-1>',lambda e:adjust(e,True))
        graph.bind('<B1-Motion>',adjust)
        self.info(b,'拖动两个金色圆点可编辑该轨道的缓动曲线。按 F9 插入当前轨道关键帧。')
        def revert():
            self.doc.checkpoint()
            self.doc.world['curves'].pop(track,None)
            self.seek(self.t)
            self.refresh()
        row(b,[('恢复预设曲线',revert),('移动帧',self.move_key),('复制帧',self.copy_key),('粘贴帧',self.paste_key)])
        b=self.section('动作叠加与重定向')
        def use(source):
            if source=='current':self.preview=('当前动作',clips.extract(self.doc,self.active))
            elif source=='file':
                fn=self.choose(False,'vsclip')
                if not fn:return
                self.preview=(Path(fn).stem,json.loads(Path(fn).read_text(encoding='utf-8-sig')))
            else:
                d=Document()
                d.movement(source,'A')
                self.preview=(source,clips.extract(d,'A'))
            self.refresh()
        row(b,[('当前动作',lambda:use('current')),('片段文件',lambda:use('file')),('模型或 BVH',self.model)])
        row(b,[(text,lambda op=op:use(op)) for op,text in [('walk','步行'),('wave','招手'),('squat','下蹲'),('nod','点头')]])
        if self.preview:
            name,clip=self.preview
            self.info(b,f"{name}     {clip['duration']:.3f} 秒     {len(clip['keys'])} 帧")
            mask=pick(b,{'all':'全部通道','body':'仅姿态','face':'仅表情','placement':'仅位移','upper':'上半身','lower':'下半身'})
            additive=pick(b,{False:'覆盖混合',True:'增量叠加'})
            weight=entry(b,'权重 0～1',1.)
            speed=entry(b,'速率',1.)
            fade=entry(b,'淡入淡出秒数',0)
            def apply(multi):
                ids=[k for k in people(self.s) if resolve(self.s)[k]['visible'] and k not in self.locked] if multi else [self.active]
                self.doc.layer(clip,ids,self.t,float(weight()),float(speed()),float(fade()),mask(),name,additive())
                self.seek(self.t)
                self.refresh()
            row(b,[('叠加到当前角色',lambda:apply(False)),('同步到可见角色',lambda:apply(True))])
        for i,l in enumerate(self.doc.world['layers']):
            b=self.section(f"{i+1}    {fmt(self.doc,l['target'])}  /  {l['name']}   ·   {l['start']:.2f} 秒")
            def command(mode,i=i):
                layers=self.doc.world['layers']
                layer=layers[i]
                if mode=='remove':self.doc.remove_layer(i,self.t)
                elif mode=='weight':
                    v=simpledialog.askfloat('层权重','0 至 1',initialvalue=layer['weight'],minvalue=0,maxvalue=1,parent=self.win)
                    if v is None:return
                    self.doc.checkpoint()
                    layer['weight']=v
                elif mode=='cut':
                    if self.t+layer['span']/layer['speed']>600:raise ValueError('超过时间轴长度')
                    self.doc.checkpoint()
                    layer['start']=self.t
                    self.doc.data['duration']=max(self.doc.data['duration'],self.t+layer['span']/layer['speed'])
                else:
                    self.doc.checkpoint()
                    if mode=='enabled':layer['enabled']=not layer['enabled']
                    elif i:layers[i],layers[i-1]=layers[i-1],layers[i]
                self.seek(self.t)
                self.refresh()
            row(b,[(title,lambda k=k,f=command:f(k)) for title,k in [('静音' if l['enabled'] else '恢复','enabled'),
                    ('权重 %.2f'%l['weight'],'weight'),('移到指针','cut'),('上移','up'),('移除','remove')]])

    def transport_action(self,op,value):
        if op=='seek':self.seek(value)
        elif op=='pause':self.pause()
        elif op=='play' and not self.playing:self.play()

    def logic_panel(self):
        row=self.row
        w=self.doc.world
        b=self.section('联动控制   /   当前场景')
        if not self.logic:self.logic=Logic(self.doc,self.transport_action)
        def toggle():
            if not self.logic_enabled:self.doc.checkpoint()
            self.logic_enabled=not self.logic_enabled
            self.refresh()
        def reset():
            self.logic=None
            self.logic_enabled=False
            self.refresh()
        row(b,[('暂停自动触发' if self.logic_enabled else '启用自动触发',toggle,self.logic_enabled),('清空队列',reset)])
        def fire(name,value=1,record=True):
            if record:self.doc.checkpoint()
            self.logic.signal(name,value)
            self.logic.step(0,self.t,self.interaction.contacts)
            self.update_bars()
            self.send()
        def drop(i):
            self.doc.checkpoint()
            w['rules'].pop(i)
            reset()
        for i,r in enumerate(w['rules']):
            name=r['name']
            event=r['event']
            title=EVENTS[event]+'    '+name
            if event=='slider':
                scale=tk.Scale(b,from_=0,to=1,resolution=.005,orient='horizontal',label=name,bg='#20262d',fg='white',
                               highlightthickness=0,troughcolor='#12191f')
                scale.set(self.logic.values.get(name,0))
                scale.bind('<ButtonPress-1>',lambda _:self.doc.checkpoint())
                scale.bind('<B1-Motion>',lambda e,n=name:fire(n,e.widget.get(),False))
                scale.bind('<ButtonRelease-1>',lambda e,n=name:fire(n,e.widget.get(),False))
                scale.pack(fill='x')
            def run(n=name,ev=event):
                fire(n,1-self.logic.values.get(n,0) if ev=='switch' else 1)
                self.refresh()
            row(b,[(title[:32],run,event=='switch' and bool(self.logic.values.get(name,0))),('移除',lambda i=i:drop(i))])
        self.live_edit=tk.Label(b,bg='#12191f',fg='#68dbc1',justify='left',anchor='w')
        self.live_edit.pack(fill='x',ipady=4)
        b=self.section('添加联动    /    选择类型后编辑')
        def set_kind(k,v):
            setattr(self,k,v)
            self.refresh()
        pick(b,EVENTS,self.trigger,lambda v:set_kind('trigger',v))
        pick(b,ACTIONS,self.op,lambda v:set_kind('op',v))
        self.info(b,'变量    '+('   '.join(f'{k}={v:g}' for k,v in w['variables'].items()) or '无'))
        var=entry(b,'变量名','score')
        val=entry(b,'初值',0)
        def variable():
            from world import number
            v=float(val())
            if not number(v) or not var():raise ValueError('变量无效')
            self.doc.checkpoint()
            w['variables'][var()]=v
            self.refresh()
        row(b,[('保存变量',variable)])
        b=self.section('动作序列   /   已添加 '+str(len(self.seq))+' 步')
        if self.op in ('set','add','map','toggle'):
            items={'view':'镜头',**{str(i):f'灯光 {i+1}' for i in range(4)},**self.objects()}
            dst=pick(b,items,self.channel_target if getattr(self,'channel_target',None) in items else self.active,
                     lambda v:set_kind('channel_target',v))
            channel=pick(b,{k:k for k in self.s[dst()]})
        elif self.op in ('variable','increase','emit'):channel=entry(b,'变量或信号名称','score')
        value=entry(b,'数值 / 起始值',1)
        if self.op=='map':end=entry(b,'终值',0)
        delay=entry(b,'延迟秒数',0)
        def append():
            action=dict(op=self.op,value=float(value()),delay=float(delay()))
            if self.op in ('set','add','map','toggle'):action['target']=dst()
            if self.op not in ('seek','play','pause'):action['field']=channel()
            if self.op=='map':action['end']=float(end())
            self.seq.append(action)
            self.refresh()
        def undo():
            if self.seq:self.seq.pop()
            self.refresh()
        for i,v in enumerate(self.seq):
            self.info(b,f"{i+1}    +{v['delay']}s   {ACTIONS[v['op']]}   {v.get('target','')} {v.get('field','')}  {v['value']}")
        row(b,[('加入序列',append),('移除末步',undo)])
        b=self.section('保存触发规则')
        title=entry(b,'名称','规则 '+str(1+len(w['rules'])))
        if self.trigger in ('enter','exit','contact'):
            source=pick(b,self.objects(),self.active)
            target=pick(b,self.objects(),'B')
        if self.trigger in ('enter','exit','timer','time'):threshold=entry(b,'半径或秒数',1)
        test=pick(b,{'':'无条件',**{k:'条件变量   '+k for k in w['variables']}})
        compare=pick(b,{k:k for k in COMPARE})
        against=entry(b,'比较值',0)
        def add():
            rule=dict(name=title().strip(),event=self.trigger,actions=self.seq)
            if test():rule['when']=[test(),compare(),float(against())]
            if self.trigger in ('enter','exit','contact'):rule.update(source=source(),target=target())
            if self.trigger in ('enter','exit','timer','time'):rule['threshold']=float(threshold())
            install(self.doc,rule)
            self.seq=[]
            reset()
        row(b,[('保存规则',add,True)])
        self.info(b,'滑块使用“滑块映射”。定时、区域和延迟序列需启用自动触发。接触事件还需要在抓取页运行动力学。')
