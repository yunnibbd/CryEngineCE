"""Combine native application checks, relative lighting and presentation metrics for local review."""
from measure9 import LAB,REPORT,write,timing,luminance
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import json
from PIL import Image
import numpy as np
from capture9 import NAMES

def read(file):
    return json.loads(file.read_text(encoding='utf-8-sig'))


def covering(path,position):
    doc=ET.parse(path)
    width=float(doc.getroot().get('blendWidth'))
    total=1.
    result={}
    for item in sorted(doc.findall('Volume'),key=lambda v:float(v.get('spacing'))):
        xyz=np.fromstring(item.get('origin'),sep=',')
        coord=(position-xyz)/float(item.get('spacing'))
        top=np.asarray([int(item.get('n'+axis))-1 for axis in 'xyz'])
        t=float(np.clip(1+np.minimum(coord,top-coord).min()/width,0,1))
        w=t*t*(3-2*t)
        result[item.get('name')]=round(total*w,5)
        total*=1-w
    result['remaining']=round(total,5)
    return result


def levels():
    out={}
    for level in ['testlevel','airfield']:
        xml=LAB/'stage/Assets/levels'/('testlevel' if level=='testlevel' else 'multiplayer/airfield')/'staticddgi.xml'
        root=REPORT/'locations'
        for label in ['v8','off','on']:
            for mode in ['direct','ddgi','svogi']:
                src=root/label/level/mode
                log=(src/'runtime.log').read_text(errors='ignore')
                status=re.findall(r'Stage t ([.\d]+) EV ([.\d]+) ([.\d]+) DDGI (\d) SVO (\d) Apply (\d)',log)[-1]
                assert status[1]==status[2] and ((mode=='ddgi' and status[3]=='1' and '[Studio] GI event 1' in log)
                    or (mode=='svogi' and status[3:] == ('0','1','1')) or (mode=='direct' and status[3]=='0' and status[-1]=='0'))
                centre=np.fromstring(re.search(r'\[Studio\] center ([0-9 .]+)',log)[1],sep=' ')
                for row in read(src/'locations.json'):
                    k=level+'/'+row['name']
                    v=row['view']
                    xyz=centre+np.array([v['x'],v['y'],1.25])
                    sample=out.setdefault(k,dict(hour=float(status[0]),ev=float(status[1]),view=v,
                        point=xyz.tolist(),geometric_weights=covering(xml,xyz)))
                    assert v==sample['view'] and float(status[0])==sample['hour'] and float(status[1])==sample['ev']
                    path=src/(row['name']+'.jpg')
                    stats=luminance(path,(600,115,680,590))
                    stats['head']=luminance(path,(618,83,662,162))['y']
                    stats['floor']=luminance(path,(582,655,698,711))['y']
                    if label=='off':
                        old=root/'v8'/level/mode/path.name
                        stats['off_mae']=round(float(abs(np.asarray(Image.open(path),float)-np.asarray(Image.open(old),float)).mean()),4)
                    record=sample.setdefault(label,{})
                    record[mode]=stats
                    if mode!='direct':stats['delta_vs_direct']=round(stats['y']-record['direct']['y'],3)
    return out


def runs():
    totals={}
    for mode in ['v8','off','on']:
        raw=[timing(REPORT/'timing'/f'{mode}-{k}')for k in (1,2)]
        for r in raw:
            assert r['updates']==110 and r['displayed_events']>80
            r['vram_mib']=r['adapter']['DedicatedUsage']/1048576
            r['working_mib']=r['memory_mib']['resident']
        avg={k:round(sum(r[k] for r in raw)/len(raw),3) for k in ['tick_hz','pose_hz','cpu_skin_ms','present_fps',
                    'display_fps','present_p99_ms','p95_ack_ms','gpu_ms','gpu_busy_ms','vram_mib','working_mib']}
        totals[mode]=dict(mean=avg,raw=raw)
        print(mode,avg)
    return totals


def page():
    groups={}
    for actor in NAMES:
        for key in ['front','side','back']:
            for angle in ['front','threequarter','profile','neck']:
                n=actor+'-'+key+'-'+angle+'.jpg'
                groups[actor+' / '+key+' / '+angle]=[[label,mode+'/'+n] for label,mode in [('V8','v8'),('V9 关闭','off'),('V9 开启','on')]]
    for n in ['Ensemble',*NAMES]:
        groups['Atelier / '+n]=[['DX11 交互','Native/'+n+'-DX11.jpg'],['引擎路径追踪 · 48 spp','Native/'+n+'.png']]
    for level in ['testlevel','airfield']:
        for img in sorted((REPORT/'locations/v8'/level/'direct').glob('*.jpg')):
            for mode in ['v8','off','on']:
                groups[level+' / '+img.stem+' / '+mode]=[[label,f'locations/{mode}/{level}/{k}/{img.name}']
                    for k,label in [('direct','两种 GI 关闭'),('svogi','SVOGI'),('ddgi','Static DDGI')]]
    for frame in [0,24,72,120,150,174]:
        groups['动作 / '+str(frame)]=[[k,f'{k}/t{frame:03}.jpg']for k in ['v8','on']]
    for actor in NAMES:
        for effect in ['skin','micro','sss','hair','eye','cloth','contact','fill']:
            groups[f'{actor} / {effect}']=[['基准','expressions/'+actor+'-base.jpg'],['开关对照','expressions/'+actor+'-toggle-'+effect+'.jpg']]
    html="""<!doctype html><html lang="zh"><meta charset="utf-8"><title>VirtualStudio · Windows V9</title>
<style>body{background:#11161b;color:#ebebeb;font:15px system-ui;margin:4vw}
h1{font-size:27px;font-weight:550}select,button{border:1px solid #405863;background:#1b2930;color:white;font:inherit;padding:9px}
section{display:flex;gap:12px}figure{margin:20px 0;flex:1;min-width:0}img{width:100%}p{color:#a4bbc9}figcaption{margin-bottom:10px}
a{color:#94dcca}table{border-collapse:collapse;font-variant-numeric:tabular-nums}td,th{padding:9px 18px 9px 0;border-bottom:1px solid #38464c;text-align:left}
@media(max-width:800px){section{display:block}}</style>
<h1>VirtualStudio　/　Windows V9</h1><p>选择同机位对照，点击图片打开原尺寸。Atelier 使用独立的路径追踪与布光，游戏关卡使用原渲染方案。</p>
<select id="scene"></select> <button id="prev">上一组</button> <button id="next">下一组</button><section id="grid"></section>
<table><tr><th>工作室</th><th>显示 FPS</th><th>新姿态 / 秒</th><th>GPU ms</th><th>专用显存 MiB</th></tr>"""
    for mode,data in summary['performance'].items():
        x=data['mean']
        html+=f"<tr><td>{mode}</td><td>{x['display_fps']:.2f}</td><td>{x['pose_hz']:.2f}</td><td>{x['gpu_ms']:.2f}</td><td>{x['vram_mib']:.1f}</td></tr>"
    html+='</table><p>窗口合成模式，显示间隔由 PresentMon 记录。路径追踪单张耗时另计。<a href="results.json">测量数据</a>　<a href="characters.json">人物检查</a>　<a href="delivery/Replay.mp4">跨工程回放</a></p><script>const sets='+json.dumps(groups,ensure_ascii=False)+""";
for(const k of Object.keys(sets))scene.add(new Option(k,k));
function update(){grid.replaceChildren(); for(const [label,url] of sets[scene.value]){const f=document.createElement('figure');f.innerHTML='<figcaption>'+label+'</figcaption><a href="'+url+'"><img src="'+url+'"></a>';grid.append(f)}}
scene.value='Atelier / Ensemble';scene.onchange=update;
function advance(n){scene.selectedIndex=(scene.selectedIndex+n+scene.length)%scene.length;update()}
prev.onclick=()=>advance(-1);next.onclick=()=>advance(1);update()</script></html>"""
    (REPORT/'Compare.html').write_text(html,encoding='utf-8')


if __name__=='__main__':
    tests='document_test track_test resource_test workshop_test ensemble_test panel viewport_test detail_cast desktop_test camera_test export_test dialogue_test native_test'.split()
    status=[int(x) for x in (LAB/'status9.log').read_text().splitlines()]
    assert len(status)==len(tests) and not any(status)
    summary=dict(software='Win64 Profile / DX11',v8='abe4c9d4',resolution=[1280,720],performance=runs(),locations=levels(),
        stages=read(LAB/'stage/sources.json'),lights=read(REPORT/'lamps/lights.json'),delivery=read(REPORT/'delivery/validation.json'),
        regressions=dict(zip(tests,status)),compatibility=read(LAB/'compat/report/controls.json'),
        native=read(REPORT/'Native/timings.json'),panel=read(REPORT/'Native/panel.json'))
    summary['repeat']={}
    for actor in ('Studio','A01'):
        source=REPORT/'Native'/(actor+'.png')
        repeat=REPORT/'Repeat'/(actor+'.png')
        if not repeat.is_file():continue
        a,b=[np.asarray(Image.open(p),float)for p in [source,repeat]]
        summary['repeat'][actor]=dict(mae=float(abs(a-b).mean()),max_error=float(abs(a-b).max()),
                                         seconds=read(REPORT/'Repeat/timings.json')[actor]['seconds'])
    write(REPORT/'results.json',summary)
    write(Path(__file__).parents[1]/'Reports/WindowsV9.json',summary)
    page()
