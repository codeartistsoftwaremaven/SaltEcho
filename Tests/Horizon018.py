"""Guard the open western pan, deck fittings, and the rendered 16:9 bow crop.

Usage: python3 Tests/Horizon018.py Harbor018 [Stream/focus.jpg]
The optional frame is a *settled*, no-look-input LIN_HARBOR capture.
"""
from pathlib import Path
from statistics import median
from math import isfinite
import hashlib
import json
import os
import struct
import subprocess
import sys

def geometry(folder):
    parts=json.loads((folder/'manifest.json').read_text())
    assert set(parts)==set("Strand Landing Berths Lock Kunlun Coast Brine".split())
    record=struct.Struct('<9fif')
    far_salt=far_piers=peak=posts=0
    for region,part in parts.items():
        buf=(folder/(region+'.sem')).read_bytes()
        assert hashlib.sha256(buf).hexdigest()==part['sha256']
        assert len(buf)==record.size*part['triangles']
        for face in record.iter_unpack(buf):
            x,y,z=(face[i:9:3] for i in range(3))
            tone=face[-2]
            if region=='Strand':
                # Long triangles used to span both old walls, even when
                # classified as entrance faces by their centroids.
                assert not (min(x)<-41 and max(x)-min(x)>22 and max(z)>.2),face
            if region=='Kunlun':
                if tone==4 and min(x)<-550:far_salt+=1
                if tone==7 and min(x)>500 and -0.28<y[0]/x[0]<-.11:
                    peak=max(peak,z[0]/x[0])
            if region=='Berths':
                if -490<x[0]<-120 and min(z)>10:far_piers+=1
                if tone==14 and -11.6<x[0]<-10.3 and 19.4<y[0]<20.7 and z[0]>2.81:
                    posts+=1
    assert far_salt>12 and far_piers>50 and posts>100
    assert isfinite(peak) and .37<peak<.52
    print('PASS west horizon, far piers, hawser and snowline',far_salt,far_piers,posts,round(peak,3))

def framing(image):
    # Test the final raster and not the FOV field. UE may preserve YFOV.
    raw=subprocess.check_output([os.getenv('FFMPEG','ffmpeg'),'-v','error','-i',str(image),
          '-vf','scale=960:540','-frames:v','1','-pix_fmt','rgb24','-f','rawvideo','-'])
    assert len(raw)==960*540*3
    def centre(x0,x1,y0,y1,select):
        xs=[]
        for y in range(y0,y1):
            for x in range(x0,x1):
                off=3*(960*y+x)
                if select(*raw[off:off+3]):xs.append(x)
        assert len(xs)>15,len(xs)
        return median(xs)
    bell=centre(355,421,352,405,lambda r,g,b:g>r+15 and g>b+6 and g>89)
    dial=centre(491,598,243,315,lambda r,g,b:r>181 and g>124 and r>b+46)
    fraction=(dial-bell)/960
    print('Bell, dial (px @960), separation',bell,dial,round(fraction,4))
    assert .16<fraction<.18
    print('PASS 62 degree crop')

if __name__=='__main__':
    geometry(Path(sys.argv[1]))
    if len(sys.argv)>2:framing(Path(sys.argv[2]))
