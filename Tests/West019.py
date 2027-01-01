"""Probe the actual exported surface, including photogrammetry, in game metres."""
from pathlib import Path
import math
from statistics import median
import struct
import sys

def first_hits(folder, z=2.6):
    origin=(-29.,12.)
    axis=math.atan2(-.4,-1.)
    angles=[axis+math.radians(i) for i in range(-43,44)]
    rays=[(math.cos(a),math.sin(a)) for a in angles]
    distances=[float('inf')]*len(rays)
    for path in sorted(folder.glob('*.sem')):
        for f in struct.iter_unpack('<9fif',path.read_bytes()):
            if not min(f[2],f[5],f[8])<=z<max(f[2],f[5],f[8]):continue
            pts=[]
            for i,j in ((0,3),(3,6),(6,0)):
                if (f[i+2]<=z)==(f[j+2]<=z):continue
                t=(z-f[i+2])/(f[j+2]-f[i+2])
                pts.append(tuple(f[i+k]+(f[j+k]-f[i+k])*t-origin[k] for k in (0,1)))
            (x,y),(a,b)=pts
            a-=x
            b-=y
            for i,(u,v) in enumerate(rays):
                det=u*b-v*a
                if abs(det)<1.e-12:continue
                if 0<=(x*v-y*u)/det<=1:
                    d=(x*b-y*a)/det
                    if 0<d<distances[i]:distances[i]=d
    assert all(map(math.isfinite,distances))
    print(z,dict(rays=len(rays),median=round(median(distances),3),centre=round(distances[43],3),
                 beyond100=sum(x>100 for x in distances),beyond200=sum(x>200 for x in distances)))
    return distances

if __name__=='__main__':
    for z in (2.6,1.65):
        final=first_hits(Path(sys.argv[1]),z)
        if len(sys.argv)>2:
            old=first_hits(Path(sys.argv[2]),z)
            assert median(final)>=median(old)*.95
        if z==2.6:
            assert median(final)>110 and final[43]>120 and sum(d>200 for d in final)>=30
