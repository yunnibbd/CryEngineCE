"""Summarize paired Windows captures. Run after paired.py and MeshCrossings."""
from pathlib import Path
import csv,collections,statistics as st,math,sys,os,json,struct
from PIL import Image

lab=Path(os.environ.get('VS_HOME',Path(__file__).resolve().parents[3]/'solutions_cmake/virtualstudio-content6'))
root=lab.parents[2]/'VirtualStudio-Local/Reports/Desktop-v6'
cases=('suit','layers','trim','duo','cast')
versions=('v5','v6')
def table(file):
    with file.open(encoding='utf-8-sig',newline='') as fp:return list(csv.DictReader(fp))
def export(path,data):
    path.write_text(json.dumps(data,ensure_ascii=False,indent=2,allow_nan=False)+'\n',encoding='utf8')
def pct(rows,k):
    s=sorted(rows)
    return s[math.ceil(k*len(s))-1]
def observe(tag,label):
    sample=json.loads((root/tag/'measure.json').read_bytes())[label]
    assert sample['presentmon']==0
    got=table(root/tag/(label+'.csv'))
    assert len({r['ProcessID'] for r in got})==1 and all(r['Application']=='GameLauncher.exe' for r in got)
    key=collections.Counter(r['SwapChainAddress'] for r in got).most_common(1)[0][0]
    got=[r for r in got if r['SwapChainAddress']==key]
    begin=float(got[0]['TimeInMs']);end=float(got[-1]['TimeInMs'])
    assert end-begin>3000,(label,tag,begin,end)
    got=[r for r in got if begin+200<=float(r['TimeInMs'])<=end-200]
    def column(k):return [float(r[k]) for r in got if r[k] not in ('NA','') and float(r[k])>0]
    frame=column('MsBetweenPresents')
    display=column('MsBetweenDisplayChange')
    assert len(frame)>=12
    if tag.startswith('v6'):
        for name,s in sample['mesh'].items():
            if s['kind']:assert sample['compute'][name]['backend']==1,(tag,label,name)
    return dict(frames=len(frame),present_fps=1000/st.mean(frame),
                compositor_fps=1000/st.mean(display) if len(display)>5 else None,
                p99_ms=pct(frame,.99),gpu_ms=st.mean(column('MsGPUTime')),
                gpu_busy_ms=st.mean(column('MsGPUBusy')),studio_hz=sample['update_rate'])
def timing(rounds):
    detail={v:{k:[observe((v if v=="v5" else "v6f")+t,k) for t in rounds] for k in cases} for v in versions}
    summary={}
    for k in cases:
        result={}
        for v in versions:
            rows=detail[v][k]
            result[v]={}
            for key in rows[0]:
                values=[r[key] for r in rows if r[key]!=None]
                result[v][key]=(sum(values) if key=='frames' else round(st.median(values),3)) if values else None
            result[v]['fps_range']=[round(f(r['present_fps']for r in rows),3) for f in (min,max)]
        result['change_pct']=round(100*(result['v6']['present_fps']/result['v5']['present_fps']-1),1)
        summary[k]=result
    return summary,detail

def crossings(preview=False):
    result={}
    for seq in ('fit','hold'):
        seqmap={}
        v5=lab.parent/'virtualstudio-content5'/(seq+'D')
        v6=lab/(seq+'6f')
        worst=0.
        outputs=list(v6.glob('*.bin'))
        assert len(outputs)==407
        for candidate in outputs:
            case=v5/candidate.name
            def load(path):
                with path.open('rb') as f:return struct.unpack('<II34fI',f.read(148))
            a,b=load(case),load(v6/case.name)
            assert a[:2]==b[:2] and a[-1]==b[-1]
            worst=max(worst,max(abs(x-y) for x,y in zip(a[2:-1],b[2:-1])))
        assert worst<.000001
        for version,tag in zip(versions,('D','6f')):
            rows=table(root/(('preview-'+seq+('5' if version=='v5' else '6-f')+'.csv') if preview else seq+tag+'-view.csv'))
            assert len(rows)==216 and len({(r['mesh'],r['frame']) for r in rows})==216
            if not preview:
                plain=table(root/(seq+tag+'.csv'))
                assert all({k:r[k] for k in ref}==ref for r,ref in zip(rows,plain,strict=True))
            def metrics(rr):
                frames=collections.Counter()
                for row in rr:
                    kit='suit' if row['mesh'].startswith('vs_') else row['mesh']
                    frames[kit,row['frame']]+=int(row['front_pixels'])
                return dict(self_pairs=sum(int(r['self'])for r in rr),body_pairs=sum(int(r['body'])for r in rr),
                            front_points=sum(frames.values()),frames=len(frames),any_point=sum(n>0 for n in frames.values()),
                            five_or_more=sum(n>=5 for n in frames.values()))
            seqmap[version]=dict(total=metrics(rows),parts={name:metrics([r for r in rows if r['mesh']==name])for name in sorted({r['mesh']for r in rows})})
        result[seq]=dict(max_pose_difference=worst,**seqmap)
    return result

def appearance():
    out={}
    for view in ('front','quarter','rim','blazer','layers','reaching'):
        both={}
        for version in versions:
            with Image.open(root/(version+'ref')/(view+'.jpg')) as f:
                assert f.size==(1280,720)
                def luminance(box):
                    l,t,r,b=box
                    px=f.load()
                    return round(st.mean(.2126*R+.7152*G+.0722*B for x in range(l,r) for y in range(t,b) for R,G,B in (px[x,y][:3],)),3)
                data=dict(background=luminance((32,32,230,172)))
                if view=='front':
                    data.update(crown=luminance((560,132,700,165)),cheek=luminance((586,285,610,325)))
                both[version]=data
        out[view]=both
    return out

if __name__=='__main__':
    rounds=sys.argv[1] if len(sys.argv)>1 else 'abcde'
    perf,all_runs=timing(rounds)
    result=dict(baseline='db4cc2d7',os='Windows x64 Profile DX11',gpu='Radeon RX 550',resolution=[1280,720],
                exposure='studioFixedExposure',rounds=len(rounds),seconds_per_case=4,edge_trim_ms=200,
                timing='Median across runs. GPUTime includes waiting. GPUBusy reports execution only.',
                performance=perf,contacts=crossings(),luma_8bit=appearance())
    if all((root/f'preview-{s}{v}.csv').is_file() for s in ('fit','hold') for v in ('5','6-f')):
        result['preview']=crossings(True)
    html=Path(__file__).with_name('comparison.html').read_text(encoding='utf8')
    (root/'comparison.html').write_text(html.replace('__RESULT_JSON__',json.dumps(result,allow_nan=False)),encoding='utf8')
    export(root/'timings.json',all_runs)
    export(root/'results.json',result)
    for k,row in perf.items():print(k,row['v5']['present_fps'],row['v6']['present_fps'],row['change_pct'])
    for label,r in result['contacts'].items():print(label,r['v5']['total'],r['v6']['total'])
