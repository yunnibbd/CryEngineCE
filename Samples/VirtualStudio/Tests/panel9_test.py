"""Headless panel integration: new set, profile controls, undo, tracing and live return."""
import os
import time
import tkinter as tk
from studio import Studio
from capture9 import REPORT,atomic
from world import people

os.environ['VS9_SET']='atelier'
win=tk.Tk()
win.withdraw()
app=Studio(win,True)
rt=app.runtime
print(rt.log,rt.proc.pid,flush=True)
try:
    rt.wait(165,timeout=80)
    cast=[n for n in people(app.s) if app.doc.nodes[n].get('skeleton')]
    assert len(cast)==3
    for n in cast:
        app.select(n)
        for tab in ['装配','表情','衣发','导演','影调']:
            app.switch(tab)
            win.update_idletasks()
    app.select(cast[1])
    app.tune(corrections=[dict(zone=1,time=0.,mm=2.,radius=.22)])
    app.undo()
    assert not app.doc.nodes[cast[1]]['portrait'].get('corrections')
    ts=[]
    for j in range(3):
        app.s['view']['yaw']=j*8
        app.film_start(640,4,-.82)
        start=time.monotonic()
        while app.film or app.preparing:
            if time.monotonic()-start>120:raise TimeoutError(app.message.get())
            app.film_tick(rt.status())
            if rt.proc.poll() is not None:raise RuntimeError('studio stopped')
            time.sleep(.04)
        print(j,app.message.get(),flush=True)
        assert app.message.get().startswith('已保存 ')
        ts.append(time.monotonic()-start)
        app.film_live()
        rt.wait(8)
    atomic(REPORT/'Native/panel.json',dict(actors=len(cast),seconds=ts))
finally:
    app.close()
    print(rt.proc.wait(25))
