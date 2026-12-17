"""Generate material inputs in tangent space using the original UV layout. All input colour textures remain untouched."""
from pathlib import Path
import sys,struct,numpy as np,xml.etree.ElementTree as ET
lab=Path(sys.argv[1]).resolve()
base=lab/'before/Assets/objects/studio'
out=lab.parent/'virtualstudio-qa/Assets/objects/studio'
def dds(name,arr):
    n=len(arr)
    f=[124,0x2100f,n,n,n*4,0,n.bit_length()]+[0]*11+[32,0x41,0,32,0xff0000,0xff00,0xff,0xff000000,0x401008]+[0]*4
    raw=bytearray(b'DDS '+struct.pack('<31I',*f))
    while True:
        raw+=np.clip(arr[:,:,[2,1,0,3]]*255+.5,0,255).astype('u1').tobytes()
        if n==1:break
        arr=arr.reshape(n//2,2,n//2,2,4).mean((1,3))
        n//=2
    (out/(name+'.dds')).write_bytes(raw)
def tex(name,x,y,z,a):
    dds(name,np.stack(np.broadcast_arrays(x,y,z,a),axis=-1))
def normal(name,x,y):
    # CryFX Common.cfi reads signed tangent normals in .yx order (R8G8_SNORM).
    n=len(x)
    arr=np.stack((y,x),axis=-1)
    words=[124,0x2100f,n,n,n*2,0,n.bit_length()]+[0]*11+[32,4,0x30315844,0,0,0,0,0,0x401008]+[0]*4
    raw=bytearray(b'DDS '+struct.pack('<36I',*words,51,3,0,1,0))
    while True:
        raw+=np.rint(np.clip(arr,-1,1)*127).astype('i1').tobytes()
        if n==1:break
        arr=arr.reshape(n//2,2,n//2,2,2).mean((1,3))
        n//=2
    (out/(name+'.dds')).write_bytes(raw)
def maps():
    rng=np.random.default_rng(628)
    n=1024
    y,x=np.mgrid[:n,:n]/n
    # Face UV regions. Eye and mouth areas get very little grain.
    pores=rng.normal(0,.016,(n,n))
    lip=np.exp(-((x-.5)/.076)**2-((y-.782)/.028)**2)
    temple=np.exp(-((abs(x-.5)-.182)/.042)**2-((y-.522)/.039)**2)
    height=pores*(1-.85*lip)+.029*temple*np.sin(380*y+(abs(x-.5)-.18)*np.sin(77*y)*33)
    dy,dx=np.gradient(height)
    normal('studio_skin_ddn',-dx*1.28,-dy*1.28)
    tex('studio_skin_spec',.66+.31*lip+pores,.59+.33*lip+pores,.56+.33*lip+pores,.68+.24*lip)
    # Each eye occupies half the source atlas in X. Sphere UV poles are split in Y.
    n=512
    y,x=np.mgrid[:n,:n]/n
    u=x%.5-.25;v=y%.5-.25;r2=u*u+v*v
    lens=np.exp(-r2/.0108)
    normal('studio_cornea_ddn',.36*u*lens,.36*v*lens)
    normal('studio_iris_ddn',-.11*u*lens,-.11*v*lens)
    tex('studio_iris_displ',.56-.19*lens,.56-.19*lens,.56-.19*lens,.56-.19*lens)
    # Root falloff along UV.y. Each strip is 10 quads with a distinct root.
    base=.99-.43*y**3-.18*abs(x*2-1)**3
    tex('studio_wisp_diff',base,base,base,1.)
    normal('studio_wisp_ddn',.33*(x-.5),0*x)
    normal('studio_flow_ddn',0*x,.91+0*x)
    normal('studio_weave_ddn',.028*np.sin(456*x),.030*np.sin(456*y))
def tune(mat,shader,params,slots,mask,shine,spec):
    mat.set('Shader',shader)
    mat.set('StringGenMask',mask)
    mat.set('Shininess',str(shine))
    mat.set('Specular',','.join([str(spec)]*3))
    if params:
        ET.SubElement(mat,'PublicParams',dict((k,str(v))for k,v in params.items()))
    texts=mat.find('Textures')
    for k,v in slots.items():
        x=texts.find(f'Texture[@Map="{k}"]')
        if x is None:x=ET.SubElement(texts,'Texture',Map=k)
        x.set('File','objects/studio/studio_'+v+'.dds')
def materials():
    for n in ('vs_body','vs_liner','vs_coveredbody','vs_blazer','vs_jumper','vs_waistcoat','vs_shirt','vs_suitpants',*('fiber%02d'%i for i in range(1,16))):
        m=ET.parse(base/(n+'.mtl'))
        for t in m.find('SubMaterials'):
            label=t.get('Name')
            if label in ('face','arms','skin'):
                tune(t,'HumanSkin',dict(SSSIndex=1.19,Melanin=.015,TranslucencyMultiplier=.045),
                     {'Bumpmap':'skin_ddn','Specular':'skin_spec'},'%NORMAL_MAP%SPECULAR_MAP',123,.039)
            elif label=='eye':
                tune(t,'Eye',dict(IrisDepth=.0018,CorneaRefraction=.009,CorneaSmoothness=.91,IrisShadowing=1.3),
                     {'Bumpmap':'iris_ddn','Custom':'cornea_ddn','Heightmap':'iris_displ'},'%NORMAL_MAP',196,.055)
            elif label=='mouth':
                tune(t,'Illum',{}, {},'',154,.042)
            elif n.startswith('fiber'):
                tune(t,'Hair',dict(SecondaryHighlightWidth=1.65,ShiftVariation=.075,DiffuseWrap=.48),
                     {'Diffuse':'wisp_diff','Bumpmap':'wisp_ddn','Detail':'flow_ddn'},'%NORMAL_MAP',117,.024)
            elif n in ('vs_blazer','vs_jumper','vs_waistcoat','vs_suitpants','vs_shirt'):
                tune(t,'Illum',{}, {'Bumpmap':'weave_ddn'},'%NORMAL_MAP',78,.026)
        ET.indent(m);m.write(out/(n+'.mtl'))
if __name__=='__main__':
    maps()
    materials()
