"""Offline interval, frame output and cancellation. Files stay in a temporary test directory."""
import json,sys,subprocess,tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document
from export_video import render
from PIL import Image

with tempfile.TemporaryDirectory() as temp:
    root=Path(temp)
    doc=Document()
    doc.state['view'].update(focus=1,x=0,y=0,z=1.45)
    doc.movement('wave','A')
    doc.movement('blink','A')
    doc.set_interval(.7,.9)
    doc.set_interval()
    assert doc.interval()==(0,2)
    doc.undo()
    assert doc.interval()==(.7,.9)
    source=root/'move.vstudio'
    doc.save(source)
    movie=root/'sample.mp4'
    render(source,movie,30)
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',movie],
                                            creationflags=subprocess.CREATE_NO_WINDOW))
    stream,=info['streams']
    assert (stream['codec_name'],stream['nb_frames'],stream['r_frame_rate'])==('h264','6','30/1')
    assert abs(float(stream['duration'])-.2)<.001
    print('MP4',stream['nb_frames'],stream['duration'],stream['r_frame_rate'],flush=True)
    seq=root/'other.frames'
    render(source,seq,60)
    files=sorted(seq.glob('*.jpg'))
    assert len(files)==12 and files[0].read_bytes()!=files[-1].read_bytes()
    assert json.loads((seq/'timing.json').read_text())==dict(fps=60,start=.7,end=.9,frames=12)
    for file in files:
        with Image.open(file) as im:
            assert im.size==(1280,720)
            im.verify()
    print('Sequence',len(files),'frames OK',flush=True)
    (root/'abort.cancel').touch()
    try:render(source,root/'abort.frames',24)
    except InterruptedError:pass
    else:raise AssertionError('cancel request ignored')
    assert not (root/'abort.frames').exists()
    print('PASS range, undo, H.264, frame sequence and cancellation')
