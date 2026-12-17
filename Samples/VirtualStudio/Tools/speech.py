"""Offline speech-to-viseme tracks, stored as ordinary editable scene keys."""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
import tempfile
import wave

from character import VISEMES
from tracks import stamp,combine

# Windows desktop speech visemes, mapped to the 16 shapes available on this rig.
SAPI=(None,'AA','AA','OW','EH','ER','IY','UW','OW','AA','OW','IY','IH','ER','L',
      'S','SH','TH','F','T','K','M')
RHUBARB=dict(A='M',B='T',C='EH',D='AA',E='OW',F='UW',G='F',H='L',X=None)
RATE=16000


def samples(path):
    import numpy as np
    with wave.open(str(path),'rb') as f:
        n=f.getnframes()
        fs=f.getframerate()
        width=f.getsampwidth()
        tracks=f.getnchannels()
        if tracks not in (1,2) or width not in (1,2,3,4) or not 8000<=fs<=192000 or not 0<n<=600*fs:
            raise ValueError('支持 8–192 kHz 的单声道或双声道 PCM 对白，最长 10 分钟')
        blocks=[]
        for cursor in range(0,n,fs):
            size=min(n-cursor,fs)
            raw=f.readframes(size)
            if len(raw)!=size*tracks*width:raise ValueError('对白文件不完整')
            if width==3:
                u=np.frombuffer(raw,dtype=np.uint8).reshape(-1,3).astype(np.int32)
                a=((u[:,2]<<24)|(u[:,1]<<16)|(u[:,0]<<8)).astype(float)/2147483648.
            else:
                a=np.frombuffer(raw,dtype={1:'u1',2:'<i2',4:'<i4'}[width]).astype(float)
                if width==1:a-=128
                a/=2**(width*8-1)
            a=a.reshape(-1,tracks).mean(1)
            blocks.append(np.interp(np.arange(round(size*RATE/fs))*fs/RATE,np.arange(size),a))
    return np.concatenate(blocks)


def write_wave(path,a):
    import numpy as np
    with wave.open(str(path),'wb') as f:
        f.setparams((1,2,RATE,0,'NONE','not compressed'))
        f.writeframes((np.clip(a,-1,1)*32767).round().astype('<i2').tobytes())


def timed(cues):
    """Accept direct viseme labels or a Rhubarb mouthCues file. Seconds, exclusive end."""
    if isinstance(cues,dict):
        use_map='mouthCues' in cues
        cues=cues.get('mouthCues',cues.get('cues'))
    else:use_map=False
    if not isinstance(cues,list) or not 0<len(cues)<=30000:raise ValueError('口型时间标记为空或过长')
    rows=[]
    for c in cues:
        a,b=float(c['start']),float(c['end'])
        unit=c['value'].upper()
        if use_map:
            if unit not in RHUBARB:raise ValueError('不支持的口型 '+unit)
            unit=RHUBARB[unit]
        if unit in ('REST','SIL','X'):unit=None
        strength=float(c.get('weight',1))
        if not 0<=a<b<=600 or (unit is not None and unit not in VISEMES) or not 0<=strength<=1:
            raise ValueError('口型或时间超出范围')
        rows.append((a,b,unit,strength))
    return sorted(rows,key=lambda x:x[0])


def read_cues(path):
    path=Path(path)
    if path.stat().st_size>8*1024*1024:raise ValueError('口型时间文件过大')
    return timed(json.loads(path.read_text(encoding='utf-8-sig')))


def estimate(data):
    """Classify coarse mouth motion from speech energy and spectral distribution, locally."""
    import numpy as np
    step=400
    n=len(data)
    if n<step:raise ValueError('对白太短')
    pad=np.pad(data,(320,640))
    window=np.hanning(640)
    rows=[]
    for i in range(0,n,step):
        a=pad[i:i+640]
        a=a-a.mean()
        rms=float(np.sqrt(np.mean(a*a)))
        spec=np.abs(np.fft.rfft(a*window,1024))**2
        band=lambda low,high:float(spec[int(low/15.625):int(high/15.625)].sum())
        total=band(60,7950)+1e-12
        bright=band(3650,7950)/total
        mid=band(1550,3500)/total
        low=band(100,430)/total
        if bright>.43:phoneme='S'
        elif bright>.2:phoneme='SH'
        elif low>.83:phoneme='M'
        elif mid>.36:phoneme='IY'
        elif low>.58:phoneme='UW'
        elif mid>.17:phoneme='EH'
        elif band(420,900)/total>.45:phoneme='AA'
        else:phoneme='OW'
        rows.append((i,phoneme,rms))
    ref=max(.001,float(np.percentile([v for _,_,v in rows],94)))
    gate=max(.00065,ref*.043)
    result=[]
    for i,label,rms in rows:
        if rms<gate:continue
        # Keep short consonants while suppressing low-level noise.
        weight=.35+.61*min(1.,math.sqrt(rms/ref))
        result.append((i/RATE,min(n,i+step)/RATE,label,weight))
    if not result:raise ValueError('没有检测到有效对白')
    return result


def synth(text):
    if not 0<len(text.strip())<=500:raise ValueError('请输入 1–500 字的台词')
    with tempfile.TemporaryDirectory() as tmp:
        folder=Path(tmp)
        (folder/'line.txt').write_text(text,encoding='utf-8')
        host=Path(os.environ['WINDIR'])/'System32/WindowsPowerShell/v1.0/powershell.exe'
        proc=subprocess.run([host,'-NoProfile','-NonInteractive','-File',Path(__file__).with_name('sapi.ps1'),
                             '-Folder',folder],capture_output=True,timeout=60,creationflags=subprocess.CREATE_NO_WINDOW)
        if proc.returncode:raise ValueError('Windows 本机语音合成失败，请检查离线语音包')
        pcm=samples(folder/'voice.wav')
        cues=[]
        for row in (folder/'cues.csv').read_text(encoding='utf-8-sig').splitlines():
            a,width,number=map(int,row.split(','))
            if 0<number<len(SAPI):
                cues.append((a/1e7,(a+max(300000,width))/1e7,SAPI[number],.86))
        return pcm,cues or estimate(pcm)


def curves(cues,duration):
    # Blend neighbouring speech targets at 40 Hz. Explicitly close the mouth at both ends.
    import numpy as np
    n=math.ceil(duration*40)
    units=list(VISEMES)
    weights=np.zeros((n+1,len(units)))
    for a,b,key,gain in cues:
        if key is None:continue
        for i in range(max(1,math.floor(40*(a-.05))),min(n,math.ceil(40*(b+.05)))):
            dist=max(0.,a-i/40,i/40-b)
            j=units.index(key)
            weights[i,j]=max(weights[i,j],gain*max(0.,1-20*dist))
    weights/=np.maximum(weights.sum(axis=1,keepdims=True),1.)
    weights=weights.round(4)
    for i,row in enumerate(weights):
        if i and i<n and np.array_equal(row,weights[i-1]) and np.array_equal(row,weights[i+1]):continue
        yield min(duration,i/40),{VISEMES[k]:float(v)for k,v in zip(units,row)}


def validate(lines,duration):
    if not isinstance(lines,list) or len(lines)>1024:raise ValueError('对白数量超限')
    for entry in lines:
        if not isinstance(entry,dict) or not {'who','start','end','key'}<=entry.keys():raise ValueError('无效对白信息')
        if (not re.fullmatch('[ABCD]|p[a-f0-9]{10}',entry['who']) or not 0<=entry['start']<entry['end']<=duration
                or not re.fullmatch('[0-9a-f]{64}',entry['key'])):
            raise ValueError('无效对白引用')
    for who in {l['who'] for l in lines}:
        clips=sorted((e['start'],e['end']) for e in lines if e['who']==who)
        if any(a[1]>b[0] for a,b in zip(clips,clips[1:])):
            raise ValueError('同一人物的对白发生重叠')


def insert(doc,who,start,cues,audio=None,store=None):
    if not cues:raise ValueError('没有可用口型')
    start=round(start,3)
    keep=None
    if audio is None:
        # Replace the articulation at the start of a recorded line without losing its voice.
        keep=next((v for v in doc.data.get('lines',[]) if v['who']==who and v['start']==start),None)
    if keep is not None:
        duration=round(keep['end']-start,3)
    elif audio is not None:
        duration=round(len(audio)/RATE,3)
    else:
        duration=round(max(b for _,b,_,_ in cues)+.05,3)
    if (keep or audio is not None) and max(b for _,b,_,_ in cues)>duration+.025:
        raise ValueError('口型时间超出对应的对白时长')
    end=round(start+duration,3)
    if duration<.025 or not 0<=start<end<=600:raise ValueError('台词超出时间轴范围')
    frames={stamp(start+t):{who:fields} for t,fields in curves(cues,duration)}
    if not any(any(row[who].values()) for row in frames.values()):raise ValueError('对白只包含静音或无效口型')
    lines=[]
    removed=[]
    for v in doc.data.get('lines',[]):
        if v is keep or v['who']!=who or v['end']<=start or v['start']>=end:
            lines.append(v)
        elif start<=v['start'] and v['end']<=end or start==v['start']:
            removed.append((v['start'],v['end']))
        else:
            raise ValueError('这段口型与已有对白部分重叠，请先移至空闲位置或从原台词起点替换')
    if audio is not None:
        store.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=store) as tmp:
            f=Path(tmp)/'voice.wav'
            write_wave(f,audio)
            key=hashlib.sha256(f.read_bytes()).hexdigest()
            f.replace(store/(key+'.wav'))
        lines.append(dict(who=who,start=start,end=end,key=key))
    validate(lines,max(doc.data['duration'],end))
    doc.checkpoint()
    for k in doc.selected_keys(who+'.speech'):
        if start<=float(k)<=end or any(left<=float(k)<=right for left,right in removed):
            doc._erase(k,who+'.speech')
    for when,row in frames.items():combine(doc.data['keys'].setdefault(when,{}),row)
    doc.data['lines']=lines
    doc.data['duration']=max(end,doc.data['duration'])
    doc.invalidate()
    doc.evaluate(start)
    return len(frames)


def edit_line(doc,clip,target=None):
    """Move or remove a recorded line together with its manually adjusted mouth keys."""
    if clip not in doc.data.get('lines',[]):raise ValueError('这段对白已不存在')
    who=clip['who']
    first,last=clip['start'],clip['end']
    track=who+'.speech'
    def inside(t):return first<=float(t)<=last
    other=[v for v in doc.data['lines'] if v!=clip]
    keys=doc.data['keys']
    times=doc.selected_keys(track)
    moved={}
    if target is not None:
        target=round(target,3)
        end=round(target+(last-first),3)
        if target==first:return
        if not 0<=target<end<=600:raise ValueError('移动后超出时间轴范围')
        if any(v['who']==who and v['start']<end and target<v['end'] for v in other):
            raise ValueError('移动后会与该角色的其他对白重叠')
        if any(not inside(t) and target<float(t)<end for t in times):
            raise ValueError('目标区间已有手动口型，请先选空白区间')
        for t in times:
            if inside(t):
                values={k:v for k,v in keys[t][who].items() if k in VISEMES.values()}
                moved[stamp(target+float(t)-first)]={who:values}
        other.append(dict(clip,start=target,end=end))
    doc.checkpoint()
    for t in times:
        if inside(t):doc._erase(t,track)
    # A neighbouring line can share the neutral boundary key.
    for v in other:
        if v['who']==who:
            for t in (v['start'],v['end']):
                if inside(t):combine(keys.setdefault(stamp(t),{}),{who:dict.fromkeys(VISEMES.values(),0.)})
    for t,fields in moved.items():combine(keys.setdefault(t,{}),fields)
    doc.data['lines']=other
    doc.state[who].update(dict.fromkeys(VISEMES.values(),0.))
    if target is not None:doc.data['duration']=max(doc.data['duration'],end)
    doc.invalidate()


def mix(doc,store,start,end,speed=1.):
    import numpy as np
    audio=np.zeros(round((end-start)*RATE))
    missing=0
    for clip in doc.data.get('lines',[]):
        if clip['who']+'.speech' in doc.data.get('muted',[]):continue
        offset=round((clip['start']-start)*RATE)
        if offset>=len(audio) or clip['end']<=start:continue
        src=store/(clip['key']+'.wav')
        if not src.is_file() or hashlib.sha256(src.read_bytes()).hexdigest()!=clip['key']:
            missing+=1
            continue
        data=samples(src)
        a=max(0,offset)
        b=min(len(audio),len(data)+offset,round((clip['end']-start)*RATE))
        if a<b:audio[a:b]+=data[a-offset:b-offset]
    if speed!=1:audio=np.interp(np.arange(0,len(audio),speed),np.arange(len(audio)),audio)
    return np.clip(audio,-1,1),missing


class Monitor:
    """Opt-in local dialogue playback for the desktop session."""
    def __init__(self):
        self.enabled=False
        self.temp=None

    def stop(self):
        if self.temp is not None:
            import winsound
            winsound.PlaySound(None,0)
            self.temp.cleanup()
            self.temp=None

    def play(self,doc,store,at,speed):
        self.stop()
        end=doc.interval()[1]
        if not self.enabled or not doc.data.get('lines') or at>=end:return 0
        import winsound
        audio,missing=mix(doc,store,at,end,speed)
        if len(audio) and audio.any():
            self.temp=tempfile.TemporaryDirectory()
            path=Path(self.temp.name)/'preview.wav'
            write_wave(path,audio)
            winsound.PlaySound(str(path),winsound.SND_FILENAME|winsound.SND_ASYNC|winsound.SND_NODEFAULT)
        return missing
