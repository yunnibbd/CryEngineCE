"""Paired Win64 DX11 QA. Never opens a demo or touches user scenes."""
import os,math,time,sys,subprocess,shutil,json,csv,statistics
from pathlib import Path
lab=Path(os.environ.get('VS_HOME',Path(__file__).resolve().parents[3]/'solutions_cmake/virtualstudio-content6'))
tag=sys.argv[1]
v5=tag.startswith('v5')
sys.path.insert(0,str((lab/'v5' if v5 else Path(__file__).resolve().parents[1])/'Tools'))
import studio_model as st
if v5:
 st.ROOT=lab.parents[1]
 st.QA=lab/'before'
 st.BIN=lab/'before-bin'
report=lab.parents[2]/'VirtualStudio-Local/Reports/Desktop-v6'/tag
report.mkdir(exist_ok=True,parents=True)
pm=Path(os.environ.get('PRESENTMON',lab.parent/'ddgi-dec16/PresentMon-2.6.0-x64.exe'))
mode=sys.argv[2]
s=st.Document().state
s['B']['visible']=0
a=s['A']
s['view'].update(x=0,z=1.06,distance=2.94,pitch=1)
a.update(x=0,hair=12,jumper=5,pants=3,solid=1,triangles=1,strands=1,compute=int(os.getenv('VS_GPU','1')),layered=1)
rt=st.Runtime(s,test=True,fixed=True,output_rate=60 if mode=='image' else None)
print(rt.log,rt.proc.pid,flush=True)
def shot(name):
 rt.image+=1
 rt.send(s)
 rt.wait(35,shot=True,timeout=110)
 shutil.copyfile(rt.capture_file(),report/(name+'.jpg'))
 print(name,flush=True)
def run(seconds):
 start=time.perf_counter()
 frames=rt.status()['frames']
 while True:
  t=time.perf_counter()-start
  if t>=seconds:break
  w=math.sin(math.pi*t)**2
  a.update(y=-.32*w,crouch=.8*w,raiseL=.92*w,raiseR=.76*w,step=.3*math.sin(math.tau*t),
           lean=7*w,headYaw=-28*w,windX=.32,windY=.2)
  rt.send(s)
  time.sleep(.008)
  assert rt.proc.poll() is None and rt.status()['error']==0
 return (rt.status()['frames']-frames)/t
try:
 rt.wait(124,timeout=155)
 if mode=='image':
  for i,(name,dist,alt,yaw) in enumerate([('front',.815,1.608,0),('quarter',.815,1.608,39),('rim',1.10,1.56,-67),('blazer',3.05,.99,0),('layers',3.05,.99,0),('reaching',3.05,.99,0)]):
   s['view'].update(distance=dist,z=alt,yaw=yaw)
   a.update(kit=5 if i>=4 else 0,raiseL=.89 if i==5 else 0,crouch=.46 if i==5 else 0)
   rt.reset+=1
   rt.send(s)
   rt.wait(44)
   shot(name)
 else:
  results={}
  for label,kit,count in [('suit',0,1),('layers',5,1),('trim',11,1),('duo',0,2),('cast',0,4)]:
   if label not in sys.argv[3:]:continue
   s['view']['distance']={1:2.94,2:3.55,4:5.65}[count]
   for j,n in enumerate('ABCD'):
    s[n].update(dict(a,kit=kit,x=(j-(count-1)*.5)*.91,visible=int(j<count)))
   rt.reset+=1
   rt.send(s)
   rt.wait(20,timeout=60)
   run(.95)
   dest=report/(label+'.csv')
   args=[str(pm),'--process_id',str(rt.proc.pid),'--output_file',str(dest),'--session_name','VirtualStudio_'+str(rt.proc.pid),'--no_console_stats','--timed','4','--terminate_after_timed']
   with (report/(label+'.txt')).open('w')as log:
    p=subprocess.Popen(args,cwd=report,stdout=log,stderr=log,creationflags=subprocess.CREATE_NO_WINDOW)
    rate=run(4.45)
    rc=p.wait(25)
   stats=rt.mesh_stats('A')
   results[label]=dict(update_rate=rate,mesh=stats,presentmon=rc)
   if not v5 and hasattr(rt,'counters'):results[label]['compute']=rt.counters('A')
   print(label,round(rate,2),rc,dest.stat().st_size if dest.exists() else None,flush=True)
   st.atomic(report/'measure.json',results)
finally:
 rt.send(s,quit=True)
 assert rt.proc.wait(45)==0
