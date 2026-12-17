"""Export a desktop timeline by sampling the engine viewport in a separate local session."""
import math
import subprocess
import sys
from pathlib import Path

from studio_model import Document, Runtime, atomic, LIBRARY
from scene_packs import preflight


def render(source, output, rate=24, voice=False, store=None):
    movie=Path(output)
    if movie.exists():raise FileExistsError(movie)
    sequence=movie.suffix=='.frames'
    if not sequence and movie.suffix!='.mp4':raise ValueError('Unsupported output type')
    if rate not in (24,30,60):raise ValueError('Unsupported sample rate')
    if not sequence:
        import imageio_ffmpeg
        exe=imageio_ffmpeg.get_ffmpeg_exe()
    doc=Document()
    doc.load(source,check=preflight)
    start,end=doc.interval()
    count=max(1,math.ceil((end-start)*rate-1e-8))
    doc.evaluate(start)
    progress=movie.with_suffix('.progress')
    cancel=movie.with_suffix('.cancel')
    progress.write_text(f'0 / {count}',encoding='utf-8')
    sound=None
    if voice:
        import speech
        if sequence:raise ValueError('图片序列不带对白')
        if not doc.data.get('lines'):raise ValueError('当前作品没有对白')
        pcm,missing=speech.mix(doc,store or LIBRARY/'Dialogue',start,end)
        if missing:raise ValueError('本机缺少对白文件')
        if not pcm.any():raise ValueError('选定区间没有可听对白')
        sound=movie.with_suffix('.dialogue.wav')
        if sound.exists():raise FileExistsError(sound)
        speech.write_wave(sound,pcm)
    session=Runtime(doc.state,test=True,output_rate=rate)
    print('Renderer',session.log,session.proc.pid,'interval',start,end,'rate',rate,flush=True)
    partial=movie.with_name(movie.stem+f'.rendering-{session.proc.pid}'+movie.suffix)
    def samples():
        for i in range(count):
            if cancel.exists():raise InterruptedError('已取消导出')
            doc.evaluate(start+i/rate)
            session.image=1+i%2
            session.send(doc.state)
            session.wait(1,shot=True)
            yield i,session.capture_file().read_bytes()
            progress.write_text(f'{i+1} / {count}',encoding='utf-8')
    try:
        session.wait(95)
        if sequence:
            partial.mkdir()
            for index,image in samples():
                (partial/f'frame-{index:06d}.jpg').write_bytes(image)
            atomic(partial/'timing.json',dict(start=start,end=end,fps=rate,frames=count))
        else:
            args=[exe,'-loglevel','error','-f','image2pipe','-framerate',str(rate),'-vcodec','mjpeg','-i','-']
            args+=['-i',str(sound),'-map','0:v','-map','1:a','-c:a','aac','-b:a','128k'] if sound else ['-an']
            args+=['-c:v','libx264','-preset','veryfast','-crf','17','-pix_fmt','yuv420p','-movflags','+faststart',str(partial)]
            with subprocess.Popen(args,stdin=subprocess.PIPE,creationflags=subprocess.CREATE_NO_WINDOW) as ff:
                for _,image in samples():ff.stdin.write(image)
                ff.stdin.close()
                if ff.wait(45):raise RuntimeError('Video encoding failed')
        partial.rename(movie)
        progress.write_text('完成',encoding='utf-8')
    except InterruptedError:
        progress.write_text('已取消，保留未完成文件',encoding='utf-8')
        raise
    except Exception:
        progress.write_text('失败，请检查导出日志',encoding='utf-8')
        raise
    finally:
        session.send(doc.state,quit=True)
        session.proc.wait(20)
        if sound:sound.unlink(missing_ok=True)


if __name__=='__main__':
    try:render(*sys.argv[1:3],rate=int(sys.argv[3]) if len(sys.argv)>3 else 24,voice='--dialogue' in sys.argv[4:])
    except InterruptedError:sys.exit(2)
