"""Windows offline speech, cue files, mouth shapes, seek, persistence and optional dialogue mux."""
from pathlib import Path
import tempfile,sys,json,subprocess,time
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,Runtime,QA,atomic
from character import VISEMES
from export_video import render
import speech

out=QA/'verification'/('voice-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
with tempfile.TemporaryDirectory() as folder:
    folder=Path(folder)
    doc=Document()
    pcm,cues=speech.synth('你好，欢迎使用人物工作室。')
    end_voiced=np.flatnonzero(abs(pcm)>.003)[-1]/speech.RATE
    end_mark=max(b for _,b,_,_ in cues)
    assert end_mark<=len(pcm)/speech.RATE+.025 and abs(end_voiced-end_mark)<.18
    print('voiced signal end',end_voiced,'last timing',end_mark,flush=True)
    doc.movement('wave','B')
    count=speech.insert(doc,'A',0,cues,pcm,folder)
    wav=folder/(doc.data['lines'][0]['key']+'.wav')
    source=speech.samples(wav)
    guessed=speech.estimate(source)
    assert len(guessed)>5 and count>8
    print('Desktop voice',len(pcm)/speech.RATE,'seconds',len(cues),'timings',count,'keys, WAV estimates',len(guessed))
    snapshot=[doc.state['A'][k] for k in VISEMES.values()]
    assert not any(snapshot)
    doc.evaluate(.25)
    played=doc.state['A'].copy()
    doc.evaluate(1.)
    assert doc.state['B']['raiseR']==1
    doc.evaluate(.25)
    assert played==doc.state['A']
    doc.evaluate(doc.data['duration'])
    assert not any(doc.state['A'][k] for k in VISEMES.values())
    track=speech.timed(dict(mouthCues=[dict(start=.1,end=.4,value='D'),dict(start=.4,end=.5,value='X')]))
    speech.insert(doc,'B',.5,track)
    doc.evaluate(.7)
    assert doc.state['B'][VISEMES['AA']]==1
    doc.undo()
    doc.set_interval(.1,.6)
    path=folder/'line.vstudio'
    doc.save(path)
    again=Document()
    again.load(path)
    audio,missing=speech.mix(again,folder,.1,.6)
    assert not missing and np.max(abs(audio-source[1600:9600]))<1e-6
    # Existing dialogue accepts corrected timings without replacing the original audio.
    sidecar=folder/'markers.json'
    sidecar.write_text(json.dumps({'cues':[dict(start=.1,end=.5,value='UW')]}))
    linked=Document()
    linked.movement('wave','B')
    speech.insert(linked,'A',0,speech.read_cues(sidecar),source,folder)
    ref=linked.data['lines'][0].copy()
    speech.insert(linked,'A',0,track)
    linked.evaluate(.25)
    assert linked.state['A'][VISEMES['AA']]==1 and linked.data['lines']==[ref]
    speech.edit_line(linked,ref,.75)
    linked.evaluate(1.)
    assert linked.state['B']['raiseR']==1 and linked.state['A'][VISEMES['AA']]==1
    assert linked.data['lines'][0]['key']==ref['key']
    assert linked.data['lines'][0]['start']==.75
    shifted,missing=speech.mix(linked,folder,.75,1.25)
    assert not missing and np.max(abs(shifted-source[:8000]))<4e-5
    speech.edit_line(linked,linked.data['lines'][0])
    assert not linked.data['lines'] and not linked.selected_keys('A.speech')
    linked.undo()
    assert linked.data['lines'][0]['start']==.75
    old=json.dumps(linked.data)
    for invalid in ([(.1,8.,'M',1.)],[(.05,.15,None,1.)]):
        try:speech.insert(linked,'A',.75,invalid)
        except ValueError:pass
        else:raise AssertionError('invalid timing accepted')
        assert json.dumps(linked.data)==old
    print('PASS paired cues, timing override, move, remove and undo with independent actor motion')
    if '--offline' in sys.argv:sys.exit(0)
    render(path,folder/'line.mp4',30,voice=True,store=folder)
    raw=subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',folder/'line.mp4'],
                                creationflags=subprocess.CREATE_NO_WINDOW)
    streams=json.loads(raw)['streams']
    assert {s['codec_name']for s in streams}=={'aac','h264'}
    assert all(abs(float(s['duration'])-.5)<.03 for s in streams)
    durations={s['codec_name']:s['duration']for s in streams}
    print('interval streams',durations,flush=True)
    doc.clear('A.speech')
    assert not doc.data['lines']
    doc.undo()
    assert len(doc.data['lines'])==1
    wav.rename(wav.with_suffix('.missing'))
    assert speech.mix(doc,folder,0,.6)[1]==1

s=Document().state
s['view'].update(focus=1,x=0,y=0,z=1.605,pitch=0,distance=.575)
rt=Runtime(s,test=True,fixed=True)
print('render',rt.log,rt.proc.pid,flush=True)
def view(name):
    s['A'].update({key:float(key==VISEMES.get(name))for key in VISEMES.values()})
    rt.send(s)
    rt.wait(32)
    rt.image+=1
    rt.send(s)
    rt.wait(25,shot=True)
    file=out/(name+'.jpg')
    file.write_bytes(rt.capture_file().read_bytes())
    with Image.open(file)as im:return np.asarray(im,dtype=float)[240:575,480:800]
try:
    rt.wait(180)
    base=view('rest')
    deltas={u:float(np.abs(base-view(u)).mean()) for u in VISEMES}
    closed=float(np.abs(view('closed')-base).mean())
    print('mouth MAE',deltas,'return',closed,flush=True)
    atomic(out/'voice.json',dict(units=deltas,restored=closed,streams=durations,keys=count,events=len(cues),estimated=len(guessed),duration=len(pcm)/speech.RATE,signal_end=end_voiced,last_mark=end_mark))
    assert len(deltas)==16 and min(deltas.values())>.015 and closed<.2
finally:
    rt.send(s,quit=True)
    print('exit',rt.proc.wait(20))
print('PASS timed phonemes, Mandarin, wave, media, save, rewind, 16 rendered mouth shapes')
