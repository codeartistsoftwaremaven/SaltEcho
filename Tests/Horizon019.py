"""Check the new composition in a 16:9 UE screenshot, plus all legacy mesh invariants."""
from pathlib import Path
from statistics import median
import os
import subprocess
import sys
from Horizon018 import geometry

def framing(image):
    raw=subprocess.check_output([os.getenv('FFMPEG','ffmpeg'),'-v','error','-i',str(image),
          '-vf','scale=960:540','-frames:v','1','-pix_fmt','rgb24','-f','rawvideo','-'])
    assert len(raw)==960*540*3
    def centre(x0,x1,y0,y1,select):
        xs,ys=[],[]
        for y in range(y0,y1):
            for x in range(x0,x1):
                off=3*(960*y+x)
                if select(*raw[off:off+3]):
                    xs.append(x)
                    ys.append(y)
        assert len(xs)>15,len(xs)
        return median(xs)/960,median(ys)/540
    bell=centre(355,421,309,367,lambda r,g,b:g>r+15 and g>b+6 and g>89)
    dial=centre(491,598,195,270,lambda r,g,b:r>181 and g>124 and r>b+46)
    gap=dial[0]-bell[0]
    print('Raster fractions from left and top:',bell,dial,'gap',round(gap,4))
    assert .16<gap<.18
    assert .598<bell[1]<.653 and .401<dial[1]<.459

if __name__=='__main__':
    geometry(Path(sys.argv[1]))
    if len(sys.argv)>2:framing(Path(sys.argv[2]))
