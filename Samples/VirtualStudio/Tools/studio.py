"""Windows control panel. The viewport is rendered by the CryEngine process."""
import tkinter as tk
from tkinter import filedialog
import subprocess
import traceback
import random
import shutil
import sys
from studio_model import (QA, LIBRARY, LIGHT, LOOK, POSE, Runtime, Document, scene, atomic, camera_view,
                          Path, time, json, os)

from manipulators import PosePad, SceneMap, LIMBS, TIPS, WORLD, pin, move_objects, copy_state, mirror_pose
from tracks import TRACKS, EASING, track_id
import clips
import speech
from character import PHYSICS, VISEMES
from scene_packs import preflight
from character import (CHANNEL, SHAPES, PAIRS, STYLE, TOPS, PANTS, SHOES, HAIR, GROUPS,
                       CHOICES, match_preset, translated)

BG, CARD, LINE, INK, DIM, MINT, DARK = '#15191e', '#20262d', '#333e48', '#edf3f6', '#a3b6c3', '#68dbc1', '#102b27'
FONT = 'Microsoft YaHei UI'
def frame(parent, **kwargs):
    return tk.Frame(parent,bg=kwargs.pop('bg',parent.cget('bg')),**kwargs)


def label(parent,text='',size=10,fg=INK,bold=False,**kwargs):
    return tk.Label(parent,text=text,bg=kwargs.pop('bg',parent.cget('bg')),fg=fg,
                    font=(FONT,size,'bold' if bold else 'normal'),anchor='w',**kwargs)


def button(parent,text,cmd,active=False):
    return tk.Button(parent,text=text,command=cmd,bd=0,relief='flat',cursor='hand2',padx=6,pady=5,
                     fg=DARK if active else INK,bg=MINT if active else LINE,
                     activebackground='#a7f3dc',activeforeground=DARK,font=(FONT,10,'bold' if active else 'normal'))


def row(parent,items):
    band=frame(parent)
    band.pack(fill='x',pady=4)
    for item in items:
        button(band,*item).pack(side='left',padx=2,fill='x',expand=True)
    return band


from workshop import Workshop,pick as select_option,fmt
from world import people,resolve
from blend import is_locked


from stage_ui import StageUI


class Studio(Workshop,StageUI):
    row=staticmethod(row)
    def __init__(self, win, demo=False):
        self.win=win
        win.title('VirtualStudio   /   角色与场景')
        win.configure(bg=BG)
        win.minsize(450,675)
        w,h=win.winfo_screenwidth(),win.winfo_screenheight()
        width,height=488,min(990,h-100)
        win.geometry(f'{width}x{height}+{max(0,w-width-24)}+{max(0,(h-height)//2)}')
        self.doc=Document()
        self.setup()
        self.stage_setup()
        self.lib=LIBRARY
        self.lib.mkdir(exist_ok=True,parents=True)
        self.path=None
        self.catalog=json.loads((QA/'catalogue.json').read_text(encoding='utf-8')) if (QA/'catalogue.json').exists() else dict(lights=[],pose={},packs=[],presets=[])
        self.active='A'
        self.tab='人物'
        self.light='0'
        self.region='Body'
        self.dye='tint'
        self.filter_text=''
        self.link_sides=True
        self.track_key='all'
        self.clipboard=None
        self.pad=None
        from viewport import Viewport
        self.viewport=Viewport()
        self.selection={'A'}
        self.snap=False
        self.record_key='all'
        self.record_subject='A'
        self.pad_time=0
        self.limb=0
        self.t=0.
        self.speed=1.
        self.playing=self.recording=False
        self.loop=True
        self.running=True
        self.locked=set()
        self.pending_shot=None
        self.atelier=os.environ.get('VS9_SET')=='atelier'
        self.film=None
        self.preparing=None
        self.export_job=None
        self.export_file=None
        self.output_rate=24
        self.last=time.monotonic()
        self.last_save=self.last
        self.message=tk.StringVar(value='全新作品   ·   F9 记录关键帧   ·   F5 播放   ·   资源页打开旧作品')
        self.reader=tk.StringVar(value='正在启动引擎')
        self.bars=[]
        self.imports=[]
        self.monitor=speech.Monitor()
        self.testing=demo
        self.test_error=None
        if self.atelier:
            win.title('VirtualStudio   /   Atelier')
            self.tab='影调'
            self.lib=self.lib/'Atelier'
            self.lib.mkdir(exist_ok=True)
            seed=self.lib/'Ensemble.vstudio'
            if seed.is_file():
                self.doc.load(seed,check=preflight)
                self.doc.history.clear()
                self.active=next((n for n in people(self.s) if self.s[n]['visible']),'A')
                self.selection={self.active}
        preflight(self.doc.data)
        self.runtime=Runtime(self.doc.state,test=demo)
        self.make_header()
        bottom=frame(win,bg=CARD)
        bottom.pack(side='bottom',fill='x')
        label(bottom,textvariable=self.message,size=9,fg=MINT,wraplength=440,justify='left').pack(fill='x',padx=16,pady=7)
        self.timeline=frame(win)
        self.timeline.pack(side='bottom',fill='x',padx=14,pady=7)
        self.make_transport()
        self.content=frame(win)
        self.content.pack(fill='both',expand=True,padx=14,pady=4)
        self.refresh()
        win.protocol('WM_DELETE_WINDOW',self.close)
        win.report_callback_exception=self.failure
        for binding,command in [('<Control-z>',self.undo),('<Control-y>',lambda:self.undo(True)),
                                ('<Control-s>',self.save),('<Control-o>',self.open),('<F5>',self.play),
                                ('<F9>',self.key),('<F12>',self.capture)]:
            win.bind(binding,lambda ev,fn=command:fn())
        win.bind_all('<MouseWheel>',self.scroll)
        self.tick()
        if demo:win.after(3000,self.test_gui)

    def failure(self,kind,err,tb):
        self.playing=False
        self.message.set(str(err))
        traceback.print_exception(kind,err,tb)
        if self.testing:
            self.test_error=err
            self.close()

    def make_header(self):
        head=frame(self.win)
        head.pack(fill='x',padx=16,pady=(12,2))
        label(head,'VirtualStudio',17,INK,True).pack(side='left')
        label(head,textvariable=self.reader,size=9,fg=MINT).pack(side='right')
        files=frame(self.win)
        files.pack(fill='x',padx=14)
        row(files,[('新建',self.new),('打开',self.open),('保存',self.save,True),('另存',lambda:self.save(True)),
                   ('撤销',self.undo),('重做',lambda:self.undo(True)),('截图',self.capture)])
        self.tabs=frame(self.win)
        self.tabs.pack(fill='x',padx=14,pady=(4,0))

    def make_transport(self):
        tr=self.timeline
        for w in tr.winfo_children():w.destroy()
        line=frame(tr)
        line.pack(fill='x')
        label(line,'时间轴',10,INK,True).pack(side='left')
        self.time_label=label(line,'',10,MINT,True)
        self.time_label.pack(side='right')
        self.track=tk.Canvas(tr,height=34,bg=CARD,highlightthickness=0,cursor='hand2')
        self.track.pack(fill='x',pady=5)
        self.track.bind('<Button-1>',self.scrub)
        self.track.bind('<B1-Motion>',self.scrub)
        self.transport=row(tr,[('播放',self.play,True),('回起点',lambda:self.seek(0)),('打关键帧',self.key),('删除帧',self.remove_key),
                              ('循环 ✓' if self.loop else '单次',self.toggle_loop)])
        self.play_label=self.transport.winfo_children()[0]
        self.draw_time()

    def draw_time(self):
        end=self.doc.data['duration']
        t=self.track
        w=max(10,t.winfo_width()-16)
        t.delete('all')
        t.create_line(8,17,w+8,17,fill=LINE,width=3)
        if 'range' in self.doc.data:
            lo,hi=self.doc.interval()
            t.create_line(8+w*lo/end,17,8+w*hi/end,17,fill='#467996',width=5)
            for edge in (lo,hi):
                x=8+w*edge/end
                t.create_line(x,2,x,32,fill='#78bde2',width=2)
        for stamp in self.doc.selected_keys(self.chosen):
            x=8+w*float(stamp)/end
            t.create_polygon(x-5,17,x,12,x+5,17,x,22,fill='#fcc66a')
        cfg=self.doc.nodes.get(self.active,{}).get('portrait',{})
        for mark in cfg.get('marks',[]):
            x=8+w*mark['time']/end
            t.create_line(x,21,x,31,fill='#ff566f',width=2)
        for stamp,*_ in self.doc.data['events']:
            x=8+w*stamp/end
            t.create_line(x,4,x,10,fill='#ef8266',width=3)
        x=8+w*self.t/end
        t.create_line(x,2,x,32,fill=MINT,width=2)
        t.create_oval(x-4,13,x+4,21,fill=MINT,outline='')
        self.time_label.config(text=f'{TRACKS[self.track_key]}   {self.t:05.2f} / {end:.1f} 秒     {len(self.doc.selected_keys(self.chosen))} 帧')

    def scroll(self,event):
        if event.widget.winfo_class() not in ('Listbox','Entry') and self.canvas.bbox('all')[3]>self.canvas.winfo_height():
            self.canvas.yview_scroll(-int(event.delta/120)*3,'units')

    def switch(self,tab):
        previous=self.tab
        self.tab=tab
        if '层级' in (previous,tab):self.send()
        if tab=='对白':self.track_key='speech'
        elif tab=='物理':self.track_key='physics'
        self.refresh()

    def refresh(self):
        self.sanitize()
        self.live_edit=None
        self.pad=None
        for box in (self.tabs,self.content):
            for widget in box.winfo_children():widget.destroy()
        tabs={'人物':self.person,'细调':self.shape_editor,'姿态':self.pose,'场景':self.props,'镜头':self.camera,'灯光':self.lighting,
              '动作':self.animation,'物理':self.physics,'对白':self.dialogue,'资源':self.library,'层级':self.hierarchy,'骨骼':self.rig_panel,
              '抓取':self.simulation,'编排':self.arrangement,'逻辑':self.logic_panel,'装配':self.assembly,'塑形':self.sculpt,'影调':self.grading,
              '互动':self.contact_panel,'导演':self.direct,'表情':self.expression_panel,'衣发':self.wardrobe_panel}
        for i in range(0,len(tabs),5):
            row(self.tabs,[(k,lambda k=k:self.switch(k),k==self.tab) for k in list(tabs)[i:i+5]])
        if self.tab in ('人物','细调','姿态','动作','资源','物理','对白','骨骼','编排','装配','塑形','互动','导演','表情','衣发'):
            self.actor_bar()
        self.bars=[]
        self.canvas=tk.Canvas(self.content,bg=BG,highlightthickness=0)
        scroll=tk.Scrollbar(self.content,orient='vertical',command=self.canvas.yview,width=10)
        self.canvas.configure(yscrollcommand=scroll.set)
        scroll.pack(side='right',fill='y')
        self.canvas.pack(side='left',fill='both',expand=True)
        self.body=frame(self.canvas,bg=BG)
        window=self.canvas.create_window(0,0,anchor='nw',window=self.body)
        self.canvas.bind('<Configure>',lambda e:self.canvas.itemconfigure(window,width=e.width))
        self.body.bind('<Configure>',lambda e:self.canvas.configure(scrollregion=self.canvas.bbox('all')))
        tabs[self.tab]()
        self.update_bars()
        self.draw_time()

    @property
    def s(self):return self.doc.state

    @property
    def actor(self):return self.s[self.active]

    def select(self,who):
        self.active=who
        self.selection={who}
        self.refresh()

    def section(self,title):
        label(self.body,title,10,DIM,True).pack(fill='x',pady=(9,4))
        box=frame(self.body,bg=CARD,padx=10,pady=5)
        box.pack(fill='x')
        return box

    def info(self,box,msg):
        label(box,msg,9,DIM,wraplength=405,justify='left').pack(fill='x',pady=4)

    def controls(self,box,group,rows):
        for key,name,lo,hi in rows:
            line=frame(box)
            line.pack(fill='x',pady=3)
            caption=label(line,name,9 if key in CHANNEL else 10,INK,width=15 if key in CHANNEL else 10)
            caption.pack(side='left')
            caption.bind('<Double-Button-1>',lambda ev,k=key,g=group:self.change(g,**{k:self.default_value(g,k)}))
            value=label(line,'',9,MINT,width=7)
            value.pack(side='right')
            bar=tk.Canvas(line,height=22,bg=CARD,highlightthickness=0,cursor='hand2')
            bar.pack(side='left',fill='x',expand=True,padx=7)
            attr=(bar,group,key,lo,hi,value)
            self.bars.append(attr)
            bar.bind('<Configure>',lambda ev,a=attr:self.paint(a))
            bar.bind('<Button-1>',lambda ev,a=attr:self.drag(ev,a,True))
            bar.bind('<B1-Motion>',lambda ev,a=attr:self.drag(ev,a,False))

    def paint(self,attr):
        b,g,k,l,h,lab=attr
        val=self.s[g][k]
        lab.config(text=f'{val:.2f}')
        w=max(1,b.winfo_width()-16)
        x=8+w*max(0,min(1,(val-l)/(h-l)))
        b.delete('all')
        b.create_line(8,11,w+8,11,width=4,fill=LINE)
        b.create_line(8,11,x,11,width=4,fill='#4f9a90')
        b.create_oval(x-5,6,x+5,16,fill=MINT,outline='')

    def update_bars(self):
        for a in self.bars:self.paint(a)

    def editable(self,who):
        if who in self.locked:
            self.message.set('该角色已锁定，请在人物页解锁')
            return False
        return True

    def drag(self,event,a,first):
        b,g,k,l,h,_=a
        if not self.editable(g) or is_locked(self.doc.world,g,k):return
        if first:
            if not self.recording:self.pause()
            self.doc.checkpoint()
        self.s[g][k]=round(l+(h-l)*max(0,min(1,(event.x-8)/max(1,b.winfo_width()-16))),4)
        if self.link_sides and k in PAIRS:
            other=PAIRS[k]
            lo,hi=CHANNEL[other]['min'],CHANNEL[other]['max']
            self.s[g][other]=max(lo,min(hi,self.s[g][k]))
            for bar in self.bars:
                if bar[2]==other:self.paint(bar)
        self.paint(a)
        self.send()

    def change(self,g,**fields):
        if not self.editable(g):return
        fields={k:v for k,v in fields.items() if not is_locked(self.doc.world,g,k)}
        if g in people(self.s) and not self.doc.nodes[g].get('skeleton') and {'kit','solid','triangles','strands','jumper','pants','shoes','hair'} & fields.keys():
            from resources import verify,actor_files
            verify(actor_files(dict(self.s[g],**fields)))
        if not self.recording:self.pause()
        self.doc.checkpoint()
        self.s[g].update(fields)
        self.send(True)

    def send(self,refresh=False):
        self.sanitize()
        self.runtime.send(self.s)
        if refresh:self.refresh()

    def choose_region(self,name):
        self.region=name
        self.filter_text=''
        self.refresh()

    def choose_dye(self,name):
        self.dye=name
        self.refresh()

    def drawing(self):
        a=self.active
        p=self.actor
        b=self.section('整套服装与体型')
        for key in ('kit','form'):
            names=CHOICES[key]
            def pick(delta,k=key):
                self.change(a,**{k:(int(self.actor[k])+delta)%len(CHOICES[k])})
            row(b,[('上一项',lambda f=pick:f(-1)),(names[int(p[key])],lambda k=key:self.change(a,**{k:0}),True),
                   ('下一项',lambda f=pick:f(1))])
        self.info(b,'中间按钮还原默认值。整套服装用深色打底层，选择单件上装、裤子或鞋可切回分件穿搭。')
        b=self.section('分层服装')
        for key,names in [('jumper',TOPS),('pants',PANTS),('shoes',SHOES),('hair',HAIR)]:
            for first in range(0,len(names),4):
                row(b,[(name,lambda i=i,k=key:self.change(a,**({k:i} if k=='hair' else {k:i,'kit':0})),p[key]==i and (not p['kit'] or key=='hair')) for i,name in enumerate(names[first:first+4],start=first)])
        row(b,[('保存穿搭',lambda:self.preset('wear',True)),('读取穿搭',lambda:self.preset('wear')),('合并角色',self.merge)])
        b=self.section('独立染色')
        row(b,[(name,lambda k=k:self.choose_dye(k),self.dye==k) for k,name in
               [('tint','上衣'),('pants','下装'),('shoes','鞋子'),('hair','发色'),('eyes','眼睛')]])
        self.controls(b,a,[(self.dye+c,n,.04,1.) for c,n in zip('RGB','红绿蓝')])
        row(b,[(n,lambda rgb=rgb:self.change(a,**dict(zip((self.dye+c for c in 'RGB'),rgb)))) for n,rgb in
               [('原色',(1,1,1)),('琥珀',(.9,.55,.25)),('墨蓝',(.15,.33,.69)),('松绿',(.18,.57,.4)),('炭灰',(.24,.24,.26))]])
        b=self.section('造型调整')
        self.controls(b,a,[('width','腰围',-1,1),('build','体型',0,.8),('face','脸型',0,1),('skin','肤色明度',.55,1.2),('smile','微笑',0,1),('blink','闭眼',0,1)])
        row(b,[('存为外观',lambda:self.preset('look',True)),('读取外观',lambda:self.preset('look')),('随机外观',self.randomize)])

    def shape_editor(self):
        a=self.active
        if self.info_for(a):return self.sculpt()
        b=self.section(f'形态细调   ·   {len(SHAPES)} 个独立通道')
        areas=list(GROUPS.items())
        for start in range(0,len(areas),4):
            row(b,[(v,lambda k=k:self.choose_region(k),self.region==k and not self.filter_text) for k,v in areas[start:start+4]])
        entry=tk.Entry(b,bg=BG,fg=INK,insertbackground=MINT,relief='flat',font=(FONT,10))
        entry.pack(fill='x',ipady=5,pady=4)
        entry.insert(0,self.filter_text)
        def query(*_):
            self.filter_text=entry.get().casefold().strip()
            self.refresh()
        entry.bind('<Return>',query)
        def link():
            self.link_sides=not self.link_sides
            self.refresh()
        row(b,[('跨组搜索',query),('左右联动 ✓' if self.link_sides else '左右独立',link),
               ('面部特写',self.face),('还原机位',self.group)])
        visible=[]
        for key,c in CHANNEL.items():
            title=translated(c)
            if self.filter_text:
                if self.filter_text not in (title+' '+' '.join(c['aliases'])).casefold():continue
            elif c['region']!=self.region:continue
            visible.append((key,title,c['min'],c['max']))
        b=self.section(f'当前选择  ·  {len(visible)} 项')
        def clear():
            self.change(a,**{k:0 for k,*_ in visible})
        row(b,[('清零所选组',clear),('存为外观',lambda:self.preset('look',True)),('读取外观',lambda:self.preset('look'))])
        self.controls(b,a,visible)

    def merge(self):
        if not self.editable(self.active):return
        file=self.choose(False,'vstudio')
        if not file:return
        from tkinter import simpledialog
        other=Document()
        other.load(file,check=preflight)
        cast=people(other.state)
        choices='\n'.join(f'{i+1}  {fmt(other,n)}' for i,n in enumerate(cast[:20]))
        source=simpledialog.askinteger('合并角色','输入角色序号，将其外观和动作合并到当前角色\n'+choices,
                                       minvalue=1,maxvalue=len(cast),parent=self.win)
        if source is None:return
        self.pause()
        self.doc.merge(other,cast[source-1],self.active)
        self.seek(self.t)
        self.refresh()
        self.message.set('已合并角色和动作，保留当前场景与机位')

    def person(self):
        a=self.active
        p=self.actor
        info=self.info_for(a)
        if info:
            b=self.section(self.doc.nodes[a]['name']+'    /    原骨架')
            self.info(b,f"{len(info['bones'])} 根骨骼   ·   {len(info['native'])} 个原生形态   ·   {len(info['materials'])} 个材质")
            row(b,[('装配及材质',lambda:self.switch('装配')),('直接塑形',lambda:self.switch('塑形')),('多人约束',lambda:self.switch('互动'))])
        else:self.drawing()
        b=self.section('实例与位置  ·  米')
        row(b,[('显示' if not p['visible'] else '隐藏',lambda:self.change(a,visible=1-p['visible'])),('复制角色',self.duplicate),
               ('解锁' if a in self.locked else '锁定',self.lock),('恢复默认',lambda:self.change(a,**scene()[a if a in 'ABCD' else 'A']))])
        self.controls(b,a,[('x','横向',-4,4),('y','前后',-3,3),('angle','转向',-180,180),('size','身高倍率',.82,1.22)])
        row(b,[('全景',self.group),('面部特写',self.face),('单人构图',self.single)])

    def pose(self):
        a=self.active
        p=self.actor
        b=self.section('视口直接摆姿')
        def toggle():
            self.viewport.enabled=not self.viewport.enabled
            self.refresh()
        row(b,[('视口拖动 ✓' if self.viewport.enabled else '视口拖动',toggle,self.viewport.enabled),
               ('接触约束 ✓' if p['interaction'] else '接触约束',lambda:self.change(a,interaction=1-p['interaction']),bool(p['interaction']))])
        self.info(b,'在三维视口按住左键拖动头、胸、骨盆、手腕或脚踝。Shift 调整深度。可在整场录制期间连续拖动。')
        b=self.section('拖动手腕或脚踝  ·  前视和侧视')
        self.pad=PosePad(self,b)
        self.info(b,'拖动四个亮点摆姿。橙圈是目标，虚线表示当前无法到达。')
        row(b,[(k,lambda i=i:self.set_limb(i),i==self.limb)for i,k in enumerate(('右手','左手','右脚','左脚'))])
        pre,flag=LIMBS[self.limb]
        row(b,[('跟随人物',lambda:self.pin_limb(False),p[flag]==1),('固定世界',lambda:self.pin_limb(True),p[flag]==WORLD[self.limb]),
               ('释放',lambda:self.change(a,**{flag:0}),p[flag]==0)])
        b=self.section('姿态')
        row(b,[('站立',self.stand),('右手扶椅',self.chair),('左右镜像',self.mirror),('参考姿态',self.source_pose)])
        self.controls(b,a,[('raiseR','右臂',0,1),('raiseL','左臂',0,1),('crouch','下蹲',0,1),('headYaw','转头',-58,58),('headTilt','俯仰',-28,28),('grip','右手握拳',0,1)])
        row(b,[('保存姿态',lambda:self.preset('pose',True)),('读取姿态',lambda:self.preset('pose'))])
        b=self.section('躯干、眼神与手腕')
        gaze={i+1:'看向 '+fmt(self.doc,k) for i,k in enumerate(people(self.s)) if k!=a}
        select_option(b,{0:'自由视线',**gaze},p['lookAt'],lambda i:self.change(a,lookAt=i))
        self.controls(b,a,[('lean','前倾',-35,35),('turn','腰部扭转',-45,45),('balance','前后重心',-.2,.2),
                           ('eyeYaw','眼球水平',-30,30),('eyePitch','眼球垂直',-22,22),('wristR','右手腕',-80,80),
                           ('wristL','左手腕',-80,80),('gripL','左手握拳',0,1)])
        if p[flag] == WORLD[self.limb]:
            b=self.section('手脚目标  ·  世界坐标')
            self.controls(b,a,[(pre+'X','横向',-5,5),(pre+'Y','前后',-5,5),(pre+'Z','高度',.06,2.5)])
            return
        b=self.section('手脚目标  ·  角色局部坐标')
        self.controls(b,a,[(pre+'X','横向',-.75,.75),(pre+'Y','前后',-.72,.52),(pre+'Z','高度',.78 if self.limb<2 else .064,2 if self.limb<2 else .7)])
        self.info(b,'先锁定目标再调位置。超出肢体可达范围时保持骨段长度。椅子可在场景页移动。')

    def pin_limb(self,world):
        if not self.editable(self.active):return
        self.pause()
        self.doc.checkpoint()
        point=self.runtime.joints(self.active)[TIPS[self.limb]]
        pin(self.actor,self.limb,point,world)
        self.send(True)

    def rotate_group(self,yaw):
        if not self.selection-self.locked:return
        self.pause()
        self.doc.checkpoint()
        move_objects(self.s,copy_state(self.s),self.selection-self.locked,0,0,yaw)
        self.send(True)

    def snapping(self):
        self.snap=not self.snap
        self.refresh()

    def props(self):
        b=self.section('场景布局  ·  按 Ctrl 多选后拖动')
        self.pad=SceneMap(self,b)
        row(b,[('左转 15°',lambda:self.rotate_group(15)),('右转 15°',lambda:self.rotate_group(-15)),
               ('吸附 10 cm ✓' if self.snap else '开启吸附',self.snapping)])
        b=self.section('椅子  ·  手部联动')
        row(b,[('添加椅子',lambda:self.change('view',chairVisible=1)),('右手扶椅',self.chair),('移除并解绑',self.remove_chair)])
        self.controls(b,'view',[('chairX','横向',-3,3),('chairY','前后',-2,2),('chairZ','高度',0,.7),('chairYaw','旋转',-180,180)])
        b=self.section('轿车  ·  AssetsPack')
        row(b,[('展示车辆',self.car),('隐藏车辆',lambda:self.change('view',carVisible=0))])
        self.controls(b,'view',[('carX','横向',-4,4),('carY','前后',-3,5),('carYaw','旋转',-180,180),('carScale','比例',.25,1.3)])
        b=self.section('场景构图')
        row(b,[('摄影棚',lambda:self.change('view',cove=1),bool(self.s['view']['cove'])),('室外',lambda:self.change('view',cove=0),not self.s['view']['cove'])])
        row(b,[('单人',self.single),('双人',self.group),('四人',self.four)])
        self.info(b,'场景引用本地角色、椅子与车辆。保存作品会同时保存灯光、动作、镜头和当前着装。')

    def follow_camera(self,who):
        if not who:
            self.change('view',**camera_view(self.s))
            return
        self.change('view',focus=1+people(self.s).index(who),x=0,y=0,z=1.6,distance=1.15,pitch=1,
                    yaw=resolve(self.s)[who]['angle'],fov=38)

    def camera(self):
        b=self.section('跟拍人物')
        focus=self.s['view']['focus']
        cast=people(self.s)
        select_option(b,{0:'自由机位',**{i+1:'跟拍 '+fmt(self.doc,k) for i,k in enumerate(cast)}},focus,
                      lambda i:self.follow_camera(cast[i-1] if i else None))
        self.info(b,'跟拍时中心为相对人物的偏移量，随移动、身高与下蹲调整。切回自由机位保留当下构图。')
        b=self.section('相机')
        row(b,[('单人',self.single),('面部',self.face),('双人',self.group),('全景',lambda:self.change('view',focus=0,distance=6.6,x=0,y=0,z=.95,yaw=0,pitch=5))])
        self.controls(b,'view',[('yaw','环绕角度',-180,180),('pitch','俯仰角度',-20,52),('distance','距离',.48,11),('fov','视野',20,72),
                                 ('x','中心 X',-4,4),('y','中心 Y',-4,4),('z','中心高度',.15,2.5)])
        row(b,[('存为机位',lambda:self.preset('camera',True)),('读取机位',lambda:self.preset('camera')),('截图',self.capture)])
        self.info(b,'截图由 CryEngine 视口直接输出。相机与灯光可以加入同一条时间轴。')

    def lighting(self):
        b=self.section('独立光源')
        row(b,[(t,lambda i=i:self.select_light(i),str(i)==self.light)for i,t in enumerate(('主光','辅光','轮廓','正面'))])
        k=self.light
        row(b,[('关闭当前灯' if self.s[k]['enabled'] else '打开当前灯',lambda:self.change(k,enabled=1-self.s[k]['enabled'])),
               ('导入三点光',self.three),('重置全部',lambda:self.three(True))])
        self.controls(b,k,[('level','亮度',0,7),('x','横向',-4,4),('y','前后',-4,4),('z','高度',.1,4),('red','红',0,1),('green','绿',0,1),('blue','蓝',0,1)])
        self.info(b,'三点光使用本机示例的控制器坐标和颜色。亮度数值尚未做跨引擎标定。')

    @property
    def chosen(self):
        if self.track_key=='object':return self.selected_object+'.object' if self.selected_object else 'all'
        return track_id(self.track_key,self.active)

    def set_track(self,name):
        self.track_key=name
        self.refresh()

    def set_curve(self,name):
        self.doc.checkpoint()
        self.doc.world['curves'].pop(self.chosen,None)
        self.doc.data['modes'][self.chosen]=name
        self.refresh()

    def mute(self):
        if self.chosen=='all':return
        self.doc.checkpoint()
        muted=self.doc.data['muted']
        if self.chosen in muted:muted.remove(self.chosen)
        else:muted.append(self.chosen)
        self.seek(self.t)
        self.refresh()

    def copy_key(self,cut=False):
        self.clipboard=(self.doc.copy_frame(self.t,self.chosen),self.active,self.chosen)
        if cut:self.remove_key()
        self.message.set('已剪切关键帧' if cut else '已复制关键帧，可切换角色再粘贴')

    def paste_key(self):
        if not self.clipboard:raise ValueError('请先复制关键帧')
        payload,source,track=self.clipboard
        remap=track.startswith(source+'.')
        if remap and not self.editable(self.active):return
        if not remap:payload={k:v for k,v in payload.items()if k not in self.locked}
        if any(k not in self.s and not (remap and k==source) for k in payload):
            raise ValueError('原对象已删除')
        self.doc.paste(self.t,payload,source if remap else None,self.active)
        self.seek(self.t)
        self.refresh()

    def move_key(self):
        from tkinter import simpledialog
        nearest=self.doc.nearest(self.t,self.chosen)
        if nearest is None:raise ValueError('请先选中关键帧')
        at=simpledialog.askfloat('移动关键帧','目标秒数',initialvalue=self.t,minvalue=0,maxvalue=self.doc.data['duration'],parent=self.win)
        if at is None:return
        self.doc.paste(at,self.doc.copy_frame(self.t,self.chosen),remove=nearest,track=self.chosen)
        self.seek(at)
        self.refresh()

    def animation(self):
        b=self.section('独立轨道  ·  按轨道记录和编辑')
        opts=[(k,v) for k,v in TRACKS.items() if k!='object' or self.selected_object]
        for i in range(0,len(opts),4):row(b,[(v,lambda k=k:self.set_track(k),k==self.track_key) for k,v in opts[i:i+4]])
        modes=self.doc.data['modes']
        current=modes.get(self.chosen,modes.get('all','smooth'))
        row(b,[(v,lambda k=k:self.set_curve(k),k==current)for k,v in EASING.items()])
        row(b,[('复制',self.copy_key),('剪切',lambda:self.copy_key(True)),('粘贴',self.paste_key),('移动',self.move_key),
               ('恢复轨道' if self.chosen in self.doc.data['muted'] else '冻结轨道',self.mute)])
        self.info(b,'选中轨道后按 F9 记录本轨，或点击底部关键帧跳转。动作片段从指针处插入，只替换该角色的相关参数。')
        b=self.section('片段库   ·   从当前时间插入')
        row(b,[('保存动作',self.save_clip),('载入',self.open_clip),('左右镜像',lambda:self.open_clip(mirror=True)),
               ('倒放插入',lambda:self.open_clip(reverse=True))])
        self.info(b,'动作保留表情和相对位移，沿用当前角色穿搭。载入按所选速度缩放时间，不会绑定其它作品的道具。')
        b=self.section('插入 2 秒动作')
        row(b,[('走路',lambda:self.clip('walk')),('抬手',lambda:self.clip('wave')),('下蹲',lambda:self.clip('squat')),('转身',lambda:self.clip('turn')),('清空轨道',self.clear_keys)])
        row(b,[('点头',lambda:self.clip('nod')),('摇头',lambda:self.clip('shake')),('眨眼',lambda:self.clip('blink')),('呼吸',lambda:self.clip('breath'))])
        row(b,[('结束录制' if self.recording else '录制操作',self.record),('0.5 ×',lambda:self.rate(.5),self.speed==.5),
               ('1 ×',lambda:self.rate(1),self.speed==1),('2 ×',lambda:self.rate(2),self.speed==2)])
        row(b,[('延长 2 秒',self.extend),('上一个关键帧',lambda:self.jump(-1)),('下一个关键帧',lambda:self.jump(1))])
        start,end=self.doc.interval()
        b=self.section(f'循环与导出   ·   {start:.3f} – {end:.3f} 秒')
        row(b,[('设入点',lambda:self.interval('start')),('设出点',lambda:self.interval('stop')),('整段',self.interval)])
        row(b,[(f'{rate} FPS',lambda r=rate:self.set_output_rate(r),rate==self.output_rate) for rate in (24,30,60)])
        row(b,[('无声 MP4',self.video,True),('逐帧 JPG',lambda:self.video(True)),('取消导出',self.cancel_export),
               ('目录',lambda:os.startfile(self.lib/'Screens'))])
        self.info(b,'拖动底部时间指针定位。F5 播放或暂停，F9 打关键帧。录制时可切换到其它页调整姿态、灯光或镜头。')
        b=self.section('时间事件')
        row(b,[('切换上衣',lambda:self.event(self.active,'jumper')),('切换主光',lambda:self.event('0','enabled')),('清除事件',self.clear_events)])
        for t,obj,k,v in self.doc.data['events'][:10]:
            self.info(b,f'{t:05.2f} s     {obj}   /   {k}    →    {v:g}')
        b=self.section('实时姿态')
        self.controls(b,self.active,[('raiseR','右臂',0,1),('raiseL','左臂',0,1),('crouch','下蹲',0,1),('smile','微笑',0,1)])
        self.controls(b,'view',[('inertia','全局模拟强度',0,2)])
        self.info(b,'手脚被锁定时优先跟随目标。强度为零时关闭软组织、衣物与发束的动态变形。')

    def physics(self):
        a=self.active
        b=self.section('模拟控制    ·    '+a)
        if self.info_for(a):
            row(b,[('布衣接触',lambda:self.change(a,collisions=1-self.actor['collisions']),bool(self.actor['collisions']))])
            if self.info_for(a).get('waist_slots'):
                row(b,[('腰部多层修形',lambda:self.change(a,layered=1-self.actor['layered']),bool(self.actor['layered']))])
            self.controls(b,a,[('clearance','衣物间隙',0,1)])
            self.info(b,'外部角色由原始骨骼和形态驱动，使用分段碰撞代理。内置角色的专用四面体、布料和发束数据不套用到外部拓扑。')
            row(b,[('关节抓取',lambda:self.switch('互动')),('烘焙轨迹',lambda:self.switch('导演'))])
            self.live_physics=label(b,'',9,MINT,wraplength=400,justify='left')
            self.live_physics.pack(fill='x',pady=7)
            return
        def switch(key):
            self.change(a,**{key:1-self.actor[key]})
        row(b,[(text+(' ✓' if self.actor[k] else ''),lambda k=k:switch(k),bool(self.actor[k]))
               for text,k in [('体积软体','solid'),('布面自碰撞','triangles'),('逐丝头发','strands')]])
        row(b,[('启用三项',lambda:self.change(a,solid=1,triangles=1,strands=1)),
               ('轻量模式',lambda:self.change(a,solid=0,triangles=0,strands=0))])
        row(b,[('实时自适应 ✓' if self.actor['adaptive'] else '实时自适应',lambda:switch('adaptive'),bool(self.actor['adaptive']))])
        row(b,[(name+(' ✓' if self.actor[k] else ''),lambda j=k:switch(j),bool(self.actor[k]))
               for name,k in [('DX11 物理计算','compute'),('连续碰撞','layered'),('远景发片','hairLod')]])
        self.info(b,'DX11 计算失败时回退 CPU。自适应预览使用较少的约束迭代。固定采样导出会额外复查布面接触。远景发片随镜头远近自动切换。')
        row(b,[('身体碰撞 ✓' if self.actor['collisions'] else '开启碰撞',lambda:switch('collisions')),
               ('发束分离 ✓' if self.actor['separation'] else '发束分离',lambda:switch('separation')),
               ('复位模拟',self.reset_sim)])
        row(b,[('保存物理设置',lambda:self.preset('physics',True)),('读取设置',lambda:self.preset('physics')),
               ('恢复默认',lambda:self.change(a,**PHYSICS))])
        self.controls(b,'view',[('inertia','全局强度',0,2)])
        self.live_physics=label(b,'',9,MINT,wraplength=400,justify='left')
        self.live_physics.pack(fill='x',pady=7)
        self.info(b,'软体残差为四面体体积相对误差。布面和发丝残差为接触深度。强度为零会关闭动态变形。')
        b=self.section('软组织  ·  体积材料')
        row(b,[(name,lambda i=i:self.change(a,solid=1,material=i),bool(self.actor['solid'] and self.actor['material']==i))
               for i,name in enumerate(CHOICES['material'])])
        self.info(b,'选择材料会开启体积软体。分区材料按身体区域改变刚度和阻尼，均匀对照使用相同的网格和统一参数。')
        self.controls(b,a,[('tissue','响应',0,1),('recovery','回弹',0,1),('damping','阻尼',0,1),('volume','体积保持',0,1)])
        b=self.section('衣物  ·  分层约束')
        self.controls(b,a,[('cloth','衣料响应',0,1),('clothStiffness','刚度',0,1),('friction','摩擦',0,1),('clearance','间距',0,1)])
        row(b,[('西装与衬衫',lambda:self.change(a,kit=0,jumper=5,pants=3)),('马甲与衬衫',lambda:self.change(a,kit=0,jumper=6,pants=3))])
        b=self.section('发束与环境')
        self.controls(b,a,[('hairGain','响应',0,1),('hairStiffness','弯曲刚度',0,1),('hairDrag','阻力',0,1),
                           ('gravity','重力倍率',0,2),('windX','横风',-1,1),('windY','纵风',-1,1)])
        row(b,[('卷发',lambda:self.change(a,hair=4)),('盘发',lambda:self.change(a,hair=5)),('无风',lambda:self.change(a,windX=0,windY=0))])

    def reset_sim(self):
        self.runtime.reset+=1
        self.send()

    def dialogue(self):
        b=self.section('离线对白    ·    '+self.active)
        self.info(b,'从当前时间生成独立口型轨。输入台词使用 Windows 本机语音。对白 WAV 通过音量和频谱估算口型，已有时间标记时可直接导入 JSON。')
        row(b,[('输入台词',lambda:self.add_voice('text'),True),('对白 WAV',lambda:self.add_voice('wav')),
               ('口型 JSON',lambda:self.add_voice('json'))])
        row(b,[('同时读取 WAV 和口型标记',lambda:self.add_voice('pair'))])
        self.info(b,'可将指针移到现有对白起点，读取 JSON 单独校正口型，保留原声。')
        row(b,[('随播对白 ✓' if self.monitor.enabled else '开启随播',self.monitor_voice),
               ('转到口型轨',self.choose_speech),('导出含对白 MP4',lambda:self.video(voice=True))])
        row(b,[('清空当前口型',self.clear_speech),('闭口',lambda:self.change(self.active,**dict.fromkeys(VISEMES.values(),0)))])
        lines=[r for r in self.doc.data.get('lines',[]) if r['who']==self.active]
        for clip in sorted(lines,key=lambda r:r['start']):
            present=(self.lib/'Dialogue'/(clip['key']+'.wav')).exists()
            row(b,[(f"{clip['start']:.2f} – {clip['end']:.2f} 秒    "+('本机对白' if present else '缺少原声'),
                    lambda t=clip['start']:self.seek(t)),('移到指针',lambda v=clip:self.edit_line(v,True)),
                   ('删除',lambda v=clip:self.edit_line(v,False))])
        b=self.section('16 个发音形态')
        self.info(b,'调节后按 F9 存入选中的轨道。闭口与每个发音都可以独立编辑。')
        self.controls(b,self.active,[(key,name,0,1)for name,key in VISEMES.items()])

    def edit_line(self,clip,move):
        if not self.editable(self.active):return
        self.pause()
        speech.edit_line(self.doc,clip,self.t if move else None)
        self.seek(self.t)
        self.refresh()
        self.message.set('已移动对白和口型' if move else '已移除这段对白及口型，保留本机音频文件')

    def choose_speech(self):
        self.track_key='speech'
        self.switch('动作')

    def clear_speech(self):
        if not self.editable(self.active):return
        self.pause()
        self.doc.clear(self.active+'.speech')
        self.actor.update(dict.fromkeys(VISEMES.values(),0.))
        self.send(True)

    def monitor_voice(self):
        self.pause()
        self.monitor.enabled=not self.monitor.enabled
        self.refresh()

    def play_voice(self):
        if self.monitor.play(self.doc,self.lib/'Dialogue',self.t,self.speed):
            self.message.set('缺少本地对白，仍播放已保存的口型')

    def add_voice(self,mode):
        if not self.editable(self.active):return
        self.pause()
        if mode=='text':
            from tkinter import simpledialog
            line=simpledialog.askstring('输入对白','使用 Windows 离线语音生成台词与口型，最多 500 字',parent=self.win)
            if not line:return
            audio,cues=speech.synth(line)
        else:
            audio=None
            if mode in ('wav','pair'):
                path=filedialog.askopenfilename(parent=self.win,title='选择对白录音',filetypes=[('对白','*.wav')])
                if not path:return
                audio=speech.samples(path)
            if mode=='wav':
                cues=speech.estimate(audio)
            else:
                path=filedialog.askopenfilename(parent=self.win,title='选择口型时间标记',filetypes=[('口型时间标记','*.json')])
                if not path:return
                cues=speech.read_cues(path)
        n=speech.insert(self.doc,self.active,self.t,cues,audio,self.lib/'Dialogue')
        self.track_key='speech'
        self.send(True)
        self.message.set(f'已写入 {n} 个口型关键帧，F5 播放')

    def read_source(self):
        import native_presets
        path=filedialog.askopenfilename(parent=self.win,filetypes=[('本机人物数据','*.var *.vap *.vam *.vaj *.json')])
        if not path:return
        items,missing=native_presets.read(path)
        if not items:
            self.message.set('没有可读取的人物参数，当前场景未改变')
            return
        self.imports=items
        self.refresh()
        self.message.set(f'读取 {len(items)} 条本地描述，选择后应用'+('    缺少依赖  '+'、'.join(missing[:4]) if missing else ''))

    def audit_resources(self):
        from resources import audit
        files=audit()
        self.message.set(f"本机依赖完整    {files['cdf']} 组装配   {files['skin']} 个蒙皮   {files['mtl']} 份材质   {files['dds']} 张贴图")

    def library(self):
        b=self.section('导入和重定向')
        row(b,[('场景或子场景',self.subscene),('模型或动画',self.model)])
        self.info(b,'支持本地 VAR、JSON、VStudio、FBX、glTF、GLB、OBJ 和 BVH。固定拓扑模型可随时间轴播放。骨骼动画和匹配的形态曲线可在编排页重定向。')
        b=self.section('本地内容  ·  仅解析静态数据')
        presets=self.imports+self.catalog.get('source_items',[])+self.catalog['presets']
        row(b,[('读取原始资源',self.read_source,True),('检查本地依赖',self.audit_resources)])
        packs=self.catalog['packs']
        self.info(b,f'{len(packs)} 个包     {len(presets)} 份预设     可按名称或分类筛选')
        search=tk.StringVar()
        entry=tk.Entry(b,textvariable=search,bg=BG,fg=INK,insertbackground=MINT,relief='flat',font=(FONT,11))
        entry.pack(fill='x',ipady=6,pady=4)
        box=tk.Listbox(b,bg=BG,fg=INK,height=9,font=(FONT,10),bd=0,highlightthickness=0,selectbackground=MINT,selectforeground=DARK,exportselection=False)
        box.pack(fill='x')
        note=label(b,'',9,DIM,wraplength=388,justify='left')
        note.pack(fill='x',pady=5)
        items=[]
        category=dict(Pose='姿态',Morphs='形态',Clothing='服装',Appearance='外观',Hair='发型')
        def select(*_):
            if not box.curselection():return
            it=items[box.curselection()[0]]
            if 'kind' not in it:
                note.config(text=f'{it["files"]} 个文件  ·  {it["license"]}  ·  {len(it["dependencies"])} 项包依赖')
                return
            fields,skipped,clipped=match_preset(it)
            mode='骨骼姿态' if it.get('pose') else '仅基础体型' if fields.get('form')==9 else '体型转移' if fields.get('form') else '有装配引用' if fields.keys() & {'kit','hair','jumper','pants','shoes'} else ('仅参数' if fields else '无匹配')
            note.config(text=f'{mode}   可用字段 {len(fields)}    未映射 {len(skipped)}    限幅 {len(clipped)}\n'+('未映射   '+'、'.join(skipped)[:95] if skipped else '只套用可用字段，保留其他设置'))
        def find(*_):
            items.clear()
            box.delete(0,'end')
            for item in presets+packs:
                cap=category.get(item.get('kind'),'资源包')+'     '+item['name']
                if item.get('id','').endswith(('.vam','.vaj')):cap+='  '+Path(item['id']).suffix
                if search.get().lower() in cap.lower():
                    box.insert('end',cap)
                    items.append(item)
            if items:box.selection_set(0);select()
            else:note.config(text='没有匹配项')
        def apply(with_look=False):
            if not box.curselection():return
            item=items[box.curselection()[0]]
            if 'kind' not in item:
                if 'AssetsPack.' in item['name']:return self.car()
                if '3PointLightSetup.' in item['name']:return self.three()
            fields,skipped,clipped=match_preset(item)
            if with_look:
                from character import matching_appearance
                other=matching_appearance(item,presets)
                if not other:
                    self.message.set('请选择同一包内有同名外观的形态预设')
                    return
                extra,_,_=match_preset(other)
                fields={**extra,**fields}
            if not fields:
                self.message.set('当前装配未匹配该预设，保留场景原样')
                return
            if not self.editable(self.active):return
            from resources import verify,actor_files
            verify(actor_files(dict(self.actor,**fields)))
            self.change(self.active,**fields)
            self.message.set('已应用 '+str(len(fields))+' 项匹配参数，未导入的引用保持原样')
        search.trace_add('write',find)
        box.bind('<<ListboxSelect>>',select)
        box.bind('<Double-Button-1>',lambda e:apply())
        find()
        row(b,[('应用匹配项',apply,True),('检查资源',self.audit_resources),('资源目录',lambda:os.startfile(QA/'Assets/objects/studio'))])
        row(b,[('形态与同名外观一起应用',lambda:apply(True))])
        self.info(b,'仅应用形态时保留发型。一起应用会读取同包同名外观的发型、颜色与尺寸。')
        b=self.section('示例与作品')
        row(b,[(title,lambda n=n:self.open_example(n)) for n,title in [('Studio','双人示例'),('walk','走路'),('wave','抬手'),('squat','下蹲')]])
        row(b,[('作品浏览',self.browser,True),('上次退出',lambda:self.load(self.lib/'last-session.vstudio'))])
        row(b,[('打开作品',self.open),('恢复自动保存',self.recover),('作品目录',lambda:os.startfile(self.lib))])
        row(b,[('导出当前帧',self.capture),('查看截图',lambda:os.startfile(self.lib/'Screens'))])
        self.info(b,'未映射的形态、发型及服装不会自动套用。资源包中的脚本不执行。')
        b=self.section('本地场景包')
        row(b,[('安装或更新',self.install_pack),('生成场景包',self.make_pack)])
        row(b,[('导出自有资源包',self.send_bundle),('导入自有资源包',self.receive_bundle)])
        self.info(b,'可携包包括外部角色、贴图、对白与烘焙数据。只选择可迁移的自有素材。接收方需要同版工作室基础资源。')
        from scene_packs import installed
        for name,version,path in installed():
            row(b,[(name+'   v'+str(version),lambda f=path:self.open_pack(f)),('卸载',lambda n=name:self.unmount(n))])
        self.info(b,'场景包只保存参数与本机资源依赖。卸载时保留旧版本文件，不删除你的作品。')

    def film_start(self,width=1280,samples=32,ev=-.82,backend=1):
        from concurrent.futures import ThreadPoolExecutor
        from copy import deepcopy
        from trace_scene import prepare,prepare_native
        if self.preparing:raise ValueError('正在准备摄影棚材质')
        if not -6.<=ev<=6.:raise ValueError('曝光范围为 -6 到 6 EV')
        self.pause()
        self.interaction.play=self.logic_enabled=False
        self.film=None
        self.runtime.live_trace=None
        self.runtime.send(self.s)
        pool=ThreadPoolExecutor(max_workers=1)
        self.preparing=pool.submit(prepare_native if backend>=9 else prepare,deepcopy(self.s)),self.runtime.counter,(width,width*9//16,samples,5,ev,backend)
        pool.shutdown(wait=False)
        self.message.set('正在为引擎准备材质，首次转换较慢')

    def film_live(self):
        self.film=self.preparing=None
        self.runtime.live_trace=None
        self.runtime.live_trace_key=None
        self.runtime.send(self.s)
        self.message.set('已切回光栅视口')

    def realtime_trace(self,width,samples,ev,backend):
        if not -6.<=ev<=6.:raise ValueError('曝光范围为 -6 到 6 EV')
        from trace_scene import prepare,prepare_native
        (prepare_native if backend>=9 else prepare)(self.s)
        self.film=self.preparing=None
        self.runtime.live_trace=(width,width*9//16,samples,5,ev,backend)
        self.runtime.live_trace_key=None
        try:self.runtime.send(self.s)
        except ValueError:
            self.runtime.live_trace=None
            raise
        self.message.set('实时路径追踪已启用')

    def film_tick(self,status):
        import tempfile
        if self.runtime.live_trace_error:
            self.message.set(self.runtime.live_trace_error+'，已返回光栅视口')
            self.runtime.live_trace_error=None
        if self.runtime.live_trace is not None:
            if status['error']:
                self.film_live()
                self.message.set('实时路径追踪不可用，已返回光栅视口')
                return
            device={3:'DXR',4:'Vulkan',6:'GPU Compute'}.get(status['trace_device'],'准备中')
            self.reader.set(f'{device}  实时路径追踪    {self.runtime.live_trace[2]} spp / 帧')
            return
        if self.preparing:
            future,serial,options=self.preparing
            if not future.done():return
            self.preparing=None
            try:future.result()
            except Exception as e:
                self.message.set(str(e))
                return
            if self.runtime.counter!=serial:
                self.message.set('编辑已变更，请重新开始采样')
                return
            try:self.runtime.send(self.s,trace=options)
            except ValueError as e:
                self.message.set(str(e))
                return
            self.film=(self.runtime.counter,options[2])
        if self.film:
            serial,samples=self.film
            if serial!=self.runtime.counter or status['error']:
                self.film=None
                self.message.set('引擎无法构建静帧' if status['error'] else '已返回实时预览')
                return
            if status['ack']!=serial:return
            count,goal=status['motion']
            device={2:'CPU',3:'DXR',4:'Vulkan',6:'GPU Compute'}.get(status['trace_device'],'准备中')
            self.reader.set(f'{device}  路径追踪    {int(count)} / {samples} spp')
            file=Path(tempfile.gettempdir())/f'CryPath_{self.runtime.proc.pid}_{serial}.bmp'
            if int(goal)!=samples or int(count)<samples or not file.exists():return
            screens=self.lib/'Screens'
            screens.mkdir(exist_ok=True)
            dest=screens/(time.strftime('%Y%m%d-%H%M%S-')+str(serial)+'.bmp')
            shutil.move(str(file),dest)
            self.film=None
            self.message.set('已保存 '+str(dest))

    def send_bundle(self):
        from portable import bundle
        path=self.choose(True,'vswork')
        if path:
            bundle(self.doc,path)
            self.message.set('已创建 '+str(path))

    def receive_bundle(self):
        from portable import receive
        path=self.choose(False,'vswork')
        if not path:return
        target=self.choose(True,'vstudio')
        if not target:return
        receive(path,target)
        self.load(target)

    def make_pack(self):
        from scene_packs import build
        from tkinter import simpledialog
        name=simpledialog.askstring('创建场景包','包名，请使用小写字母、数字、下划线或短横线',parent=self.win)
        if not name:return
        version=simpledialog.askinteger('内容版本','版本号',minvalue=1,maxvalue=9999,initialvalue=1,parent=self.win)
        if not version:return
        path=self.lib/(name+'-'+str(version)+'.vspack')
        build(self.doc,path,name,version)
        self.message.set('已生成 '+path.name)

    def install_pack(self):
        from scene_packs import install
        path=self.choose(False,'vspack')
        if not path:return
        name=install(path)
        self.message.set('已安装 '+name)
        self.refresh()

    def open_pack(self,path):
        self.load(path)
        self.path=None

    def unmount(self,name):
        from scene_packs import remove
        remove(name)
        self.message.set('已卸载 '+name+'，历史版本保留在 Packages 目录')
        self.refresh()

    def save_clip(self):
        data=clips.extract(self.doc,self.active)
        file=self.choose(True,'vsclip')
        if file:
            atomic(file,data)
            self.message.set('已保存独立动作 '+Path(file).name)

    def open_clip(self,mirror=False,reverse=False):
        if not self.editable(self.active):return
        file=self.choose(False,'vsclip')
        if not file:return
        self.pause()
        data=json.loads(Path(file).read_text(encoding='utf-8-sig'))
        clips.insert(self.doc,self.active,data,self.t,speed=self.speed,reverse=reverse,mirrored=mirror)
        self.track_key='body'
        self.send(True)
        self.message.set('已插入 '+Path(file).name)

    def set_limb(self,i):self.limb=i;self.refresh()
    def select_light(self,i):self.light=str(i);self.refresh()
    def rate(self,v):self.speed=v;self.refresh()

    def stand(self):
        self.change(self.active,**{k:scene()['A'][k] for k in POSE})

    def mirror(self):
        self.change(self.active,**mirror_pose(self.actor))

    def source_pose(self):
        params=dict(follow=1,leftPin=1,footPin=1,leftFootPin=1,crouch=0)
        for name,k in [('rHand','hand'),('lHand','left'),('rFoot','foot'),('lFoot','leftFoot')]:
            for axis,n in zip('XYZ',self.catalog['pose'][name+'Control']):params[k+axis]=n
        self.change(self.active,**params)

    def chair(self):
        if not self.editable(self.active):return
        self.pause()
        self.doc.chair(self.active)
        self.send(True)
        self.message.set('右手已绑定椅背，拖动椅子可预览跟随')

    def remove_chair(self):
        self.pause()
        self.doc.remove_chair()
        self.send(True)

    def car(self):
        self.change('view',carVisible=1,focus=0,distance=6.4,yaw=8,pitch=10,x=0,y=0,z=.94,carY=1.8,carX=0)

    def three(self,reset=False):
        self.pause()
        self.doc.checkpoint()
        for j in range(4):self.s[str(j)]=scene()[str(j)]
        if not reset:
            for i,name in enumerate(['LightFrontLeft','LightFrontRight','LightBack']):
                src=next(a for a in self.catalog['lights'] if a['name']==name)
                self.s[str(i)]=dict(zip(LIGHT,src['xyz']+[src['intensity']]+src['rgb']+[1]))
            self.s['3']['enabled']=0
        self.send(True)

    def lock(self):
        self.lock_nodes([self.active])

    def duplicate(self):
        self.edit_nodes(list(self.doc.clone([self.active]).values()))

    def group(self):
        self.change('view',focus=0,x=0,y=0,z=.92,distance=3.55,yaw=0,pitch=4,fov=38)

    def four(self):
        self.pause()
        self.doc.checkpoint()
        for k in 'ABCD':
            if k not in self.locked:self.s[k]['visible']=1
        self.s['view'].update(focus=0,yaw=0,distance=6.6,x=0,y=0,z=.94,pitch=4,fov=38)
        self.send(True)

    def face(self):
        p=resolve(self.s)[self.active]
        self.change('view',focus=0,x=p['x'],y=p['y'],z=p['z']+p['size']*(1.6-.31*p['crouch']),distance=.78*p['size'],yaw=p['angle'],pitch=2,fov=38)

    def single(self):
        p=resolve(self.s)[self.active]
        self.change('view',focus=0,x=p['x'],y=p['y'],z=p['z']+.95*p['size'],distance=3.15*p['size'],yaw=p['angle'],pitch=3,fov=38)

    def randomize(self):
        seed=random.randrange(100000)
        g=random.Random(seed)
        self.change(self.active,kit=0,form=0,jumper=g.randrange(len(TOPS)),pants=g.randrange(len(PANTS)),shoes=g.randrange(len(SHOES)),hair=g.randrange(1,len(HAIR)),width=g.uniform(-.65,.65),build=g.random()*.55,
                    face=g.random(),smile=g.random()*.7,tintR=.4+.6*g.random(),tintG=.4+.6*g.random(),tintB=.4+.6*g.random())
        self.message.set(f'随机外观 {seed} 已应用，可以保存为外观预设')

    def choose(self,save,ext):
        fn=filedialog.asksaveasfilename if save else filedialog.askopenfilename
        return fn(initialdir=self.lib,parent=self.win,defaultextension='.'+ext,filetypes=[('VirtualStudio','*.'+ext)])

    def preset(self,kind,save=False):
        file=self.choose(save,'vs'+kind)
        if not file:return
        group='view' if kind=='camera' else self.active
        keys={'physics':list(PHYSICS),'look':LOOK,'pose':POSE,'wear':['jumper','hair','tintR','tintG','tintB']+STYLE,'camera':['x','y','z','distance','yaw','pitch','fov','focus']}[kind]
        if save:
            atomic(file,{'kind':kind,'fields':{k:self.s[group][k] for k in keys}})
        else:
            data=json.loads(Path(file).read_text(encoding='utf-8'))
            from studio_model import bounded
            if data['kind']!=kind or not data['fields'] or not data['fields'].keys()<=set(keys):raise ValueError('预设类型不匹配')
            if kind=='camera':data['fields'].setdefault('focus',0)
            self.change(group,**{k:bounded(k,v)for k,v in data['fields'].items()})
        self.message.set(('已保存 ' if save else '已读取 ')+Path(file).name)

    def open_example(self,name):
        self.load(self.lib/'Examples'/(name+'.vstudio'))
        self.path=None

    def browser(self):
        pop=tk.Toplevel(self.win)
        pop.title('本地作品')
        pop.configure(bg=BG,padx=14,pady=14)
        pop.geometry('490x550')
        label(pop,'本地作品',15,INK,True).pack(fill='x',pady=6)
        query=tk.StringVar()
        tags=tk.StringVar()
        meta_path=self.lib/'collection.json'
        meta=json.loads(meta_path.read_text(encoding='utf-8')) if meta_path.exists() else {}
        label(pop,'搜索文件名或标签',9,DIM).pack(anchor='w')
        tk.Entry(pop,textvariable=query,bg=LINE,fg=INK,insertbackground=MINT,font=(FONT,11)).pack(fill='x',pady=5)
        items=tk.Listbox(pop,selectbackground=MINT,selectforeground=BG,bg=CARD,fg=INK,font=(FONT,11),bd=0,exportselection=False)
        items.pack(fill='both',expand=True,pady=6)
        displayed=[]
        def selected():
            if items.curselection():return displayed[items.curselection()[0]]
        def pick(*_):
            tags.set(meta.get(str(selected()),{}).get('tags',''))
        def update(*_):
            displayed.clear()
            items.delete(0,'end')
            files=list(self.lib.glob('*.vstudio'))+list((self.lib/'Examples').glob('*.vstudio'))
            for f in sorted(files,key=lambda x:(meta.get(str(x),{}).get('fav',False),x.stat().st_mtime),reverse=True):
                info=meta.get(str(f),{})
                text=('★   ' if info.get('fav') else '     ')+f.stem+'    '+info.get('tags','')
                if query.get().casefold() in text.casefold():
                    items.insert('end',text)
                    displayed.append(f)
            if displayed:items.selection_set(0)
            pick()
        def choose():
            file=selected()
            if file:
                self.load(file)
                if file.parent.name=='Examples':self.path=None
                pop.destroy()
        def edit(star):
            f=selected()
            if not f:return
            note=meta.setdefault(str(f),{})
            if star:note['fav']=not note.get('fav')
            note['tags']=tags.get()
            atomic(meta_path,meta)
            update()
        label(pop,'所选作品的标签',9,DIM).pack(anchor='w')
        tk.Entry(pop,textvariable=tags,bg=LINE,fg=INK,insertbackground=MINT,font=(FONT,11)).pack(fill='x',pady=5)
        query.trace_add('write',update)
        items.bind('<<ListboxSelect>>',pick)
        items.bind('<Double-Button-1>',lambda e:choose())
        row(pop,[('打开',choose,True),('切换收藏',lambda:edit(True)),('保存标签',lambda:edit(False))])
        update()

    def interval(self,edge=None):
        self.pause()
        self.doc.set_interval(**({edge:self.t} if edge else {}))
        self.refresh()

    def set_output_rate(self,rate):
        self.output_rate=rate
        self.refresh()

    def cancel_export(self):
        if self.export_job and self.export_job.poll() is None:
            self.export_file.with_suffix('.cancel').touch()
            self.message.set('已请求在当前帧结束后取消')

    def video(self,frames=False,voice=False):
        if voice and not self.doc.data.get('lines'):raise ValueError('当前场景没有对白原声')
        if self.export_job and self.export_job.poll() is None:
            self.message.set('上一个导出任务仍在进行')
            return
        self.pause()
        preflight(self.doc.data)
        name=self.lib/'Screens'/(time.strftime('Clip-%Y%m%d-%H%M%S')+'-'+os.urandom(3).hex()+('.frames' if frames else '.mp4'))
        self.doc.save(name.with_suffix('.vstudio'))
        self.export_file=name
        with name.with_suffix('.log').open('w',encoding='utf-8') as log:
            self.export_job=subprocess.Popen([sys.executable,'-u',Path(__file__).with_name('export_video.py'),
                name.with_suffix('.vstudio'),name,str(self.output_rate)]+(['--dialogue'] if voice else []),stdout=log,stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
        self.message.set(f'开始导出    {self.output_rate} FPS')

    def capture(self):
        self.runtime.image=(self.runtime.image+1)%900000+1000
        self.pending_shot=self.runtime.image
        self.send()

    def new(self):
        self.pause()
        self.doc.checkpoint()
        self.doc.data=Document().data
        self.t=0
        self.path=None
        self.locked.clear()
        self.selection={'A'}
        self.active='A'
        self.send(True)
        self.message.set('已新建场景，撤销可恢复之前的内容')

    def open(self):
        path=self.choose(False,'vstudio')
        if path:self.load(path)

    def load(self,path):
        self.pause()
        self.doc.load(path,check=preflight)
        self.runtime.reset+=1
        self.path=Path(path)
        self.locked.clear()
        self.t=0
        missing=sum(not (self.lib/'Dialogue'/(line['key']+'.wav')).exists() for line in self.doc.data.get('lines',[]))
        self.message.set('已打开 '+self.path.name+(f'   缺少 {missing} 条原声，口型已保留' if missing else ''))
        self.send(True)

    def recover(self):
        path=self.lib/'autosave.vstudio'
        if path.exists():self.load(path);self.path=None
        else:self.message.set('还没有自动保存的场景')

    def save(self,choose=False):
        dest=self.choose(True,'vstudio') if choose or not self.path else self.path
        if dest:
            self.doc.save(dest)
            self.path=Path(dest)
            self.message.set('已保存 '+self.path.name)

    def pause(self):
        self.monitor.stop()
        self.recording=self.playing=False
        self.play_label.config(text='播放')

    def play(self):
        if self.playing:
            self.pause()
            self.runtime.send(self.s,hold=True)
            self.refresh()
            return
        if not self.doc.data['keys'] and not any(self.doc.world[k] for k in ('layers','machines','bakes')):
            self.message.set('请先打关键帧，或在动作页选择片段')
            return
        start,end=self.doc.interval()
        if not start<=self.t<end:self.seek(start)
        self.play_voice()
        self.last=time.monotonic()
        self.playing=True
        self.play_label.config(text='暂停')

    def seek(self,t):
        self.pause()
        self.runtime.reset+=1
        self.t=max(0,min(self.doc.data['duration'],t))
        self.doc.evaluate(self.t)
        self.draw_time()
        self.update_bars()
        self.runtime.send(self.s,hold=True)

    def scrub(self,ev):
        width=max(1,self.track.winfo_width()-16)
        t=self.doc.data['duration']*(ev.x-8)/width
        marker=self.doc.nearest(t,self.chosen,tolerance=6*self.doc.data['duration']/width)
        flags=self.doc.nodes.get(self.active,{}).get('portrait',{}).get('marks',[])
        if flags and ev.y>=21:
            nearest=min(flags,key=lambda m:abs(m['time']-t))
            if abs(nearest['time']-t)<=6*self.doc.data['duration']/width:marker=nearest['time']
        self.seek(float(marker) if marker else t)

    def jump(self,d):
        times=[float(v) for v in self.doc.selected_keys(self.chosen)]
        self.seek(next((v for v in times[::d] if (v-self.t)*d>.001),self.t))

    def key(self):
        self.doc.checkpoint()
        self.doc.key(self.t,self.chosen,self.locked)
        self.draw_time()
        self.message.set(f'已记录 {self.t:.2f} 秒的{TRACKS[self.track_key]}轨道')

    def remove_key(self):
        nearest=self.doc.nearest(self.t,self.chosen)
        if nearest is None:self.message.set('移动时间指针到关键帧后再删除');return
        self.doc.checkpoint()
        self.doc._erase(nearest,self.chosen)
        self.draw_time()

    def extend(self):
        self.doc.checkpoint()
        self.doc.data['duration']=min(600,self.doc.data['duration']+2)
        self.draw_time()

    def clear_keys(self):
        self.pause()
        self.doc.clear(self.chosen)
        self.t=0
        self.send(True)

    def clear_events(self):
        self.doc.checkpoint()
        self.doc.data['events']=[]
        self.refresh()

    def event(self,obj,k):
        value=(self.s[obj][k]+1)%len(TOPS) if k=='jumper' else 1-self.s[obj][k]
        self.doc.set_event(self.t,obj,k,value)
        self.seek(self.t)
        self.refresh()

    def toggle_loop(self):
        self.loop=not self.loop
        self.make_transport()
        self.play_label.config(text='暂停' if self.playing else '播放')

    def clip(self,action):
        if not self.editable(self.active):return
        self.pause()
        self.doc.movement(action,self.active,self.t)
        self.track_key='face' if action=='blink' else 'body'
        self.send(True)
        self.message.set('已插入动作。按 F5 从当前位置播放。')

    def record(self):
        if self.recording:
            self.doc.key(self.t,self.record_key,self.locked)
            self.pause()
        else:
            self.doc.checkpoint()
            start,end=self.doc.interval()
            if not start<=self.t<end:self.seek(start)
            self.record_key=self.chosen
            self.recording=self.playing=True
            self.last=time.monotonic()
            self.last_key=-1
            self.play_label.config(text='暂停')
        self.refresh()

    def undo(self,redo=False):
        self.pause()
        self.doc.undo(redo)
        self.t=min(self.t,self.doc.data['duration'])
        self.send(True)

    def tick(self):
        if not self.running:return
        now=time.monotonic()
        status=self.runtime.status()
        if self.runtime.proc.poll() is not None:
            self.reader.set('视口已关闭  ·  可保留作品')
            self.pause()
        elif status['frames']>1:
            self.viewport.poll(self)
            self.reader.set(f'DX11   /   {status["fps"]:.0f} FPS   /   {self.active}')
            if status['error']: self.message.set(f'引擎返回状态 {status["error"]}    {self.runtime.log}')
        if self.playing:
            start,end=self.doc.interval()
            self.t+=(now-self.last)*self.speed
            if self.t>=end:
                if self.loop and not self.recording:
                    self.t=start+(self.t-start)%(end-start)
                    self.play_voice()
                    self.runtime.reset+=1
                else:
                    self.t=end
                    if self.recording:self.doc.key(self.t,self.record_key,self.locked)
                    self.pause()
                    self.refresh()
            if self.recording:
                if self.t-self.last_key>=.05:
                    self.last_key=self.t
                    self.doc.key(self.t,self.record_key,self.locked)
            else:
                self.doc.evaluate(self.t)
                self.runtime.send(self.s,hold=not self.playing)
                self.update_bars()
        self.step_world(now)
        if self.tab=='物理':
            m=self.runtime.physics(self.active)
            detail=self.runtime.mesh_stats(self.active)
            gpu=self.runtime.counters(self.active)
            values=[f"简化模拟  {m['solve_us']/1000:.2f} ms    衣物位移  {m['cloth_mm']:.1f} mm"]
            for k,label,unit in [('body','四面体','%'),('top','上衣三角面','mm'),('pants','裤装三角面','mm'),('hair','发丝','mm')]:
                v=detail[k]
                if v['kind']:
                    device='GPU' if gpu[k]['backend']>0 else 'CPU 回退' if gpu[k]['backend']<0 else 'CPU'
                    residual=f"残差 {v['after']:.3f} {unit}" if v['after']>=0 else f"扫掠接触 {gpu[k]['swept']:.0f}"
                    values.append(f"{int(v['elements']):,} {label} {device}  {v['us']/1000:.2f} ms  {residual}")
            surface_contacts=self.runtime.contacts(self.active)
            if self.doc.nodes[self.active].get('skeleton'):
                item=detail['body']
                actual=any(c['version']==2 and c['seq'] for c in surface_contacts.values())
                label='相交修正' if actual else '锚点修正'
                residual='最大接触残差' if actual else '锚点最大残差'
                values=[f"实时蒙皮 {item['us']/1000:.2f} ms    {int(item['vertices']):,} 顶点    {int(item['written'])} 个可见批次",
                        f"{label} {int(item['contacts']):,} / {int(item['pairs']):,}    {residual} {item['after']:.2f} mm"]
            joints=self.runtime.joint_contacts(self.active)
            if joints['version']==1 and joints['proxies']:
                values.append(f"关节自碰撞 {joints['before']} → {joints['after']}   "
                              f"余量 {joints['after_mm']:.2f} mm   最大修正 {joints['rotation_deg']:.1f}°")
            for name,label in (('body','身体'),('top','衣层'),('pants','裤装'),('hair','头发')):
                c=surface_contacts[name]
                if c['version']==2 and c['expected']:
                    values.append(f"{label}穿插 {c['crossings_before']:,} → {c['crossings_after']:,}   "
                                  f"残差 {c['after_mm']:.2f} mm   "
                                  f"同帧碰撞面 {c['resolved'].bit_count()}/{c['expected'].bit_count()}")
                if c['version']==2 and (c['self_before'] or c['self_after']):
                    subject='发束内部段接触' if name=='hair' else f'{label}自碰撞'
                    values.append(f"{subject} {c['self_before']:,} → {c['self_after']:,}")
            self.live_physics.config(text='\n'.join(values))
        self.film_tick(status)
        if self.pending_shot and status['shot']==self.pending_shot and not self.testing:
            target=self.lib/'Screens'/(time.strftime('%Y%m%d-%H%M%S-')+str(self.pending_shot)+'.jpg')
            shutil.copyfile(self.runtime.capture_file(self.pending_shot),target)
            self.pending_shot=None
            self.message.set('已保存截图 '+target.name)
        if self.export_job:
            progress=self.export_file.with_suffix('.progress')
            if self.export_job.poll() is not None:
                msg={0:'已导出  ',2:'已取消，保留未完成文件  '}.get(self.export_job.returncode,'导出失败，查看同名日志  ')
                self.message.set(msg+self.export_file.name)
                self.export_job=None
            elif progress.exists():
                self.message.set('正在导出    '+progress.read_text(encoding='utf-8',errors='ignore'))
        if now-self.last_save>=45 and not self.testing:
            if self.doc.history:self.doc.save(self.lib/'autosave.vstudio')
            self.last_save=now
        self.last=now
        if self.pad is not None and now-self.pad_time>.042:
            self.pad.update()
            self.pad_time=now
        self.draw_time()
        self.win.after(16 if self.tab in ('姿态','层级','抓取','塑形','互动') else (22 if self.playing or self.interaction.play or self.logic_enabled else 70),self.tick)

    def close(self):
        if self.bake_job:self.bake_job[3].set()
        self.running=False
        self.monitor.stop()
        if self.doc.history and not self.testing:self.doc.save(self.lib/'last-session.vstudio')
        if self.runtime.proc.poll() is None:self.runtime.send(self.s,quit=True)
        self.win.destroy()

    def test_gui(self):
        for tab in ('装配','塑形','影调','互动','导演','骨骼','抓取','层级','逻辑','编排','细调','姿态','场景','灯光','镜头','动作','物理','对白','资源','人物'):
            self.switch(tab)
            self.win.update_idletasks()
        self.new_node('block')
        self.switch('层级')
        self.switch('抓取')
        self.new_node('person')
        self.switch('人物')
        self.switch('骨骼')
        self.follow_camera(self.active)
        self.switch('镜头')
        assert self.s['view']['focus']==5
        self.switch('姿态')
        self.switch('编排')
        self.switch('逻辑')
        self.new()
        self.switch('人物')
        self.audit_resources()
        self.follow_camera('A')
        self.clip('blink')
        self.clip('nod')
        self.play()
        self.play()
        self.seek(.25)
        self.interval('start')
        self.t=.65
        self.interval('stop')
        self.set_output_rate(30)
        self.switch('动作')
        self.interval()
        self.follow_camera(None)
        self.chair()
        self.remove_chair()
        self.undo()
        self.four()
        if '--test-rig' in sys.argv:
            self.load(sys.argv[sys.argv.index('--test-rig')+1])
            self.select(next(n for n in self.doc.nodes if self.doc.nodes[n].get('skeleton')))
            for tab in ('人物','装配','塑形','细调','骨骼','物理','导演','互动','影调','编排'):
                self.switch(tab)
                self.win.update_idletasks()
            self.seek(1.)
        self.win.after(1200,self.finish_test)

    def finish_test(self):
        status=self.runtime.status()
        print('GUI',status,flush=True)
        assert status['frames'] and not status['error'] and status['ack']==self.runtime.counter
        self.close()


if __name__=='__main__':
    if '--openxr' in sys.argv:
        os.environ['VS9_OPENXR']='1'
    (LIBRARY/'Screens').mkdir(parents=True,exist_ok=True)
    window=tk.Tk()
    testing='--test' in sys.argv
    if testing:window.withdraw()
    studio=Studio(window,testing)
    print('VirtualStudio',studio.runtime.proc.pid,studio.runtime.log,flush=True)
    window.mainloop()
    if testing:
        result=studio.runtime.proc.wait(18)
        print('exit',result)
        if studio.test_error:raise studio.test_error
        sys.exit(result)
