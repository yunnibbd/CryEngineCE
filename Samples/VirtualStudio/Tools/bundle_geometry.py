"""Static geometry from local DynamicStore samples. Never execute package components."""
from io import BytesIO
import math
import struct


class Reader:
    def __init__(self,payload):
        self.io=BytesIO(payload)
        if self.text()!='DynamicStore' or self.text()!='1.0':
            raise ValueError('Unsupported geometry container')

    def read(self,n):
        data=self.io.read(n)
        if len(data)!=n:raise ValueError('Incomplete geometry record')
        return data

    def uint(self,limit):
        value=struct.unpack('<I',self.read(4))[0]
        if value>limit:raise ValueError('Geometry count outside limit')
        return value

    def text(self):
        n=self.read(1)[0]
        if n>=128:raise ValueError('Unsupported identifier length')
        return self.read(n).decode('utf-8')

    def point(self):
        x,z,y=struct.unpack('<fff',self.read(12))
        if not all(math.isfinite(k) and abs(k)<10 for k in (x,y,z)):
            raise ValueError('Vertex coordinate out of range')
        return [-x,-y,z]


def strands(payload):
    r=Reader(payload)
    if r.read(1)!=b'\1' or r.text()!='RuntimeHairGeometryCreator' or r.text()!='1.1':
        raise ValueError('Unsupported guide record')
    scalp=r.text()
    length=r.uint(256)
    spacing=struct.unpack('<f',r.read(4))[0]
    if not 0<spacing<1 or r.read(1)!=b'\0':raise ValueError('Unsupported guide layout')
    size=r.uint(65535)
    mask=r.read(size)
    if r.uint(size)!=size:raise ValueError('Invalid scalp map size')
    guides=[]
    for root in range(size):
        if r.uint(size)!=root:raise ValueError('Invalid scalp vertex')
        n=r.uint(length)
        if n:
            if mask[root] or n!=length:raise ValueError('Invalid guide assignment')
            guides.append([r.point() for _ in range(n)])
    return dict(scalp=scalp,spacing=spacing,guides=guides)


def garment(payload,name):
    r=Reader(payload)
    if r.text()!='DAZMesh' or r.text()!='1.0':raise ValueError('Unsupported mesh record')
    labels=[r.text() for _ in range(4)]
    pts=[r.point() for _ in range(r.uint(150000))]
    mats=[r.text() for _ in range(r.uint(64))]
    n=r.uint(300000)
    def polygons():
        result=[]
        for _ in range(n):
            r.uint(len(mats)-1)
            width=r.uint(12)
            if width<3:raise ValueError('Invalid face')
            result.append(list(struct.unpack('<'+'I'*width,r.read(4*width))))
        return result
    polygons_3d=polygons()
    polygons_uv=polygons()
    uv=[list(struct.unpack('<ff',r.read(8))) for _ in range(r.uint(400000))]
    faces=[]
    for p,q in zip(polygons_3d,polygons_uv):
        if len(p)!=len(q) or max(p)>=len(pts) or max(q)>=len(uv):raise ValueError('Bad mesh index')
        faces.append([p,q,name])
    return dict(pts=pts,uv=uv,faces=faces,labels=labels)
