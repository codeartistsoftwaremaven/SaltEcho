"""Measure posed length ratios, not physical stress. Run from project root.
Uses the same dual-leg FK and seam-inclusive edge set as ClimbCoverage.
"""
import runpy
import sys
import numpy as np


def measure():
    argv=sys.argv
    try:
        sys.argv=['Tests/ClimbCoverage.py','0']
        c=runpy.run_path(sys.argv[0])
    finally:
        sys.argv=argv
    a,b=c['idx'].T
    x=c['x']
    length=np.linalg.norm(x[a]-x[b],axis=1)
    valid=length>1.e-5
    long=length>=.25
    assert len(a)==2246 and int(valid.sum())==2243
    high=0.
    largest=0
    for i,m in enumerate(c['drive']):
        posed=c['mixed']@m.reshape(16,3)+x*c['w'][:,:1]
        dist=np.linalg.norm(posed[a]-posed[b],axis=1)
        ratio=np.divide(dist,length,where=valid,out=np.zeros_like(length))
        assert np.isfinite(ratio).all()
        high=max(high,ratio[long].max())
        largest=max(largest,int((ratio>5).sum()))
        if i in (550,627):
            print(i,'/ 1000, >3x:',int((ratio>3).sum()),' >5x:',int((ratio>5).sum()))
            if i==550:assert int((ratio>3).sum())<=95
        if i==627:
            # The former 6.66 mm inseam edge. Identify it by bind positions
            # instead of assuming Blender always exports the same vertex IDs.
            loc=np.array([[3.676,.508,71.749],[3.800,.47,71.09]])
            near=np.linalg.norm(x[:,None]-loc,axis=-1).argmin(axis=0)
            j,=np.flatnonzero((np.minimum(a,b)==near.min()) & (np.maximum(a,b)==near.max()))
            print('inseam %.3f -> %.3f cm'%(length[j],dist[j]))
            assert dist[j]<3.4
    print('1001 poses. Peak %.3fx for rest length >= 2.5 mm. Max count over 5x: %d'%(high,largest))
    assert high<4.5 and largest==0


if __name__=='__main__':
    measure()
