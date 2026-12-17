"""V9 controls share the scene checkpoint stack with pose and lighting edits."""
from tkinter import filedialog
from pathlib import Path
from workshop import pick
from portrait import configure,MAPS,ROLES,slots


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
