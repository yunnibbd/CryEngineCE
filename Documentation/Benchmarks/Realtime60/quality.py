"""Compare lossless GameLauncher films without rescaling or exposure correction."""
import sys, csv
import numpy as np
from PIL import Image
from pathlib import Path
def tag(job):
    path, number=job.rsplit(":",1)
    return Path(path).name+"-"+number.split("@")[0]
def read(root,phase,frame):
    path=next(Path(root[0]).glob('screenshot_p%s_%s_%s.png'%(root[1],phase,frame)))
    return np.asarray(Image.open(path).convert('RGB'),dtype='float32')
def y(a):
    return .2126*a[:,:,0]+.7152*a[:,:,1]+.0722*a[:,:,2]
def regions(a):
    h,w=a.shape[:2]
    for name,rect in {'full':(0,0,1920,1080),'actors':(840,376,648,480),'jacket':(1312,460,88,104),'boards':(552,360,224,160),'shadows':(392,344,688,224)}.items():
        x,y,r,s=rect
        yield name,a[int(y*h/1080):int((y+s)*h/1080),int(x*w/1920):int((x+r)*w/1920)]
def blocks(a):
    h,w=a.shape
    return a[:h//8*8,:w//8*8].reshape(h//8,8,w//8,8).transpose(0,2,1,3).reshape(-1,64)
def stats(a,b,prev,refPrev):
    p=y(a);q=y(b);x=blocks(p);z=blocks(q)
    u=x.mean(1);v=z.mean(1)
    c=.01**2*255**2
    ssim=(((2*u*v+c)/(u*u+v*v+c))*((2*((x-u[:,None])*(z-v[:,None])).mean(1)+9*c)/(x.var(1)+z.var(1)+9*c))).mean()
    edge=(np.abs(q[:,1:]-q[:,:-1])>18)
    error=np.abs(a-b)
    return [float(ssim),float(error.mean()),float(error[:,:-1][edge].mean()) if edge.any() else 0,
            float(p.mean()),float(x.std(1).mean()),int(((q<50)&(p-q>30)).sum()),
            float(abs((p-y(prev))-(q-y(refPrev))).mean()) if prev is not None else '']
if __name__=='__main__':
    w=csv.writer(sys.stdout,lineterminator='\n')
    w.writerow(['run','reference','phase','frame','region','ssim','rgb_mae','edge_mae','mean_y','contrast','bright','temporal_error'])
    for job in sys.argv[2:]:
        for phase in (2,3):
            old={}
            start = int(sys.argv[1].split("@")[1]) if "@" in sys.argv[1] else 200
            for i in range(start,start+4):
                a=read(job.rsplit(':',1),phase,i)
                b=read(sys.argv[1].split("@")[0].rsplit(':',1),phase,i)
                for (region,img),(_,ref) in zip(regions(a),regions(b)):
                    values=stats(img,ref,*old.get(region,(None,None)))
                    w.writerow([tag(job),tag(sys.argv[1]),phase,i,region]+[round(v,6) if isinstance(v,float) else v for v in values])
                    old[region]=(img,ref)
