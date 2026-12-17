"""Keep displayed events separate from presents, simulation ticks and authoring updates."""
import csv
import json
from pathlib import Path
import numpy as np
from PIL import Image
from capture9 import REPORT,LAB,NAMES


def write(file,data):
    Path(file).write_bytes((json.dumps(data,ensure_ascii=False,indent=1)+'\n').encode())


def luminance(file,box):
    a=np.asarray(Image.open(file),np.float32)
    x,y,x1,y1=box
    roi=a[y:y1,x:x1,:3]
    gray=roi @ np.array([.2126,.7152,.0722])
    return dict(y=round(float(gray.mean()),3),low=round(float(np.percentile(gray,5)),3),
                high=round(float(np.percentile(gray,95)),3),clip=round(float((gray>=250).mean()),5))


def timing(folder):
    r=json.loads((folder/'bench.json').read_text())
    with (folder/'presents.csv').open() as f:
        rows=[v for v in csv.DictReader(f) if r['start_ms']<=float(v['CPUStartQPCTimeInMs'])<=r['end_ms']]
    def series(key):return np.array([float(a[key]) for a in rows if a[key] not in ('','NA') and float(a[key])>0])
    display=series('MsBetweenDisplayChange')
    presents=series('MsBetweenPresents')
    return dict(r,displayed_events=len(display),presents=len(rows),present_fps=1000/presents.mean(),
                display_fps=1000/display.mean() if len(display)>4 else None,
                present_p99_ms=float(np.percentile(presents,99)),gpu_ms=float(series('MsGPUTime').mean()),
                gpu_busy_ms=float(series('MsGPUBusy').mean()))


def crossings():
    rows={}
    for mode in ['v8','on']:
        source=json.loads((LAB/mode/'crossings.json').read_text())
        assert len(source)==585
        result={}
        for name in NAMES:
            actor=[r for r in source if r['actor']==name]
            for r in actor:
                p=r['pairs']
                if name=='Joy':p['sewn']=p['liner']-p['non_adjacent_liner']
                if name=='Studio':p['nodraw_jeans']=p['jeans']-p['drawn_jeans']
            def report(t):
                return dict(count=len(t),peaks={k:max(r['pairs'][k]for r in t)for k in t[0]['pairs']},
                            flagged_frames=sum(bool(r['events'])for r in t),
                            exposed_centres=sum(e['exposed_centres']for r in t for e in r['events']))
            main=[r for r in actor if r['sample'].startswith('t')]
            small=[r for r in actor if not r['sample'].startswith('t') or int(r['sample'][1:]) in range(6,192,6)]
            assert len(small)==34 and len(main)==192
            result[name]=dict(original=report(small),continuous=report(main))
        rows[mode]=result
        write(REPORT/mode/'crossings.json',source)
    return rows


def portraits():
    stats={}
    for n in NAMES:
        for light in ['front','side','back']:
            for angle in ['front','threequarter','profile','neck']:
                file=f'{n}-{light}-{angle}.jpg'
                rect=(528,172,752,460) if angle!='neck' else (520,204,760,520)
                data={label:luminance(REPORT/label/file,rect) for label in ['v8','off','on']}
                a,b,c=[np.asarray(Image.open(REPORT/label/file),np.float32)for label in ['v8','off','on']]
                data.update(off_mae=round(float(abs(a-b).mean()),4),on_mae=round(float(abs(a-c).mean()),4))
                stats[file]=data
    return stats


if __name__=='__main__':
    result=dict(geometry=crossings(),portrait=portraits(),
                expressions=json.loads((REPORT/'expressions/expressions.json').read_text()))
    write(REPORT/'characters.json',result)
    print('views',len(result['portrait']),'max off error',max(v['off_mae'] for v in result['portrait'].values()))
