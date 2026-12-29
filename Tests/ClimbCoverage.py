#!/usr/bin/env python3
"""Extended 0.15 cloth test, based on the 0.14 review probe.
Run after fitting Lin. Tests all upper trouser edges against the torso
and the movable hem, with both quad diagonals. Unlike the original limb
subset this includes the blended waistband and edges across the inseam.
"""
import argparse, csv, os, sys, subprocess, runpy, io, tempfile
from pathlib import Path
from collections import Counter
import numpy as np
from scipy.spatial import cKDTree
sys.dont_write_bytecode=True
inc=Path("Plugins/SaltEcho/Source/SaltEcho")
env=runpy.run_path("Tests/ClimbCloth.py")
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('samples',type=int,nargs='*')
ap.add_argument('--all',action='store_true',help='Check all 1001 samples')
ap.add_argument('--csv',type=Path,help='Write a new CSV file')
args=ap.parse_args()
poses=list(range(1001)) if args.all else sorted(set(args.samples or [0,450,500,550,600,1000]))
if poses[0]<0 or poses[-1]>1000 or (args.all and args.samples):
    ap.error('Use --all or sample indices from 0 to 1000.')
if args.csv and args.csv.exists():
    ap.error('Output already exists. Select a new CSV path.')

def tris(faces,diag):
    p=[f[diag:]+f[:diag] for f in faces]
    return np.array([(f[0],f[j],f[j+1]) for f in p for j in range(1,len(f)-1)])

def detector(triangles):
    # 沿用原判据。用每条边自己的包围球半径做粗筛，返回原网格的边编号。
    center=triangles.mean(axis=1)
    radius=np.linalg.norm(triangles-center[:,None,:],axis=2).max()
    tree=cKDTree(center)
    lo,hi=triangles.min(axis=(0,1)),triangles.max(axis=(0,1))
    def hit(sides):
        select=np.flatnonzero(((sides.max(axis=1)>=lo)&(sides.min(axis=1)<=hi)).all(axis=1))
        if not len(select): return select
        p0,p1=sides[select].transpose(1,0,2)
        near=tree.query_ball_point((p0+p1)*.5,radius+np.linalg.norm(p0-p1,axis=1).max()*.5)
        i=np.repeat(select,[len(q) for q in near])
        if not len(i): return i
        j=np.fromiter((v for group in near for v in group),dtype=int,count=len(i))
        a,b,c=triangles[j].transpose((1,0,2))
        p,end=sides[i].transpose((1,0,2))
        d,e,f=end-p,b-a,c-a
        h=np.cross(d,f)
        def dot(x,y): return (x*y).sum(axis=1)
        det=dot(e,h)
        with np.errstate(divide="ignore",invalid="ignore"):
            s=p-a
            q=np.cross(s,e)
            u,v,t=dot(s,h)/det,dot(d,q)/det,dot(f,q)/det
            ok=(np.abs(det)>1e-10)&(np.minimum.reduce([u,v,1-u-v,t,1-t])>1e-6)
        return np.unique(i[ok])
    return hit

h=runpy.run_path('Tests/Hem.py')
# Use forward kinematics from the repository's Tests/Skinned.cpp, converting the posed vertices back to local frame after applying world-space sway and yaw.
skin=Path('Tests/Skinned.cpp').read_text()
source=skin[:skin.index('int main()')]+"""
using namespace SaltKit;
int main(){
    for(int i=0;i<=1000;++i) {
        const double U=i*.001;
        const double Initial=53.47;
        const int Dir=1;
""" + skin[skin.index('                const double Lift='):skin.index('                    for(auto& Vtx:Vertices)')] + """
        for(int J=1;J<=2;J++){
            for(V Point:{V{0,0,0},V{1,0,0},V{0,1,0},V{0,0,1}}) {
                const V At=Base[J]+R(Point-Pivot[Idx[J]],J);
                const V P=Turn.Apply(At,Base[1],Axis,J)-Root;
                std::printf("%.15g %.15g %.15g ",C[0]*P.X+S[0]*P.Z,P.Y,C[0]*P.Z-S[0]*P.X);
            }
        }
    }
    std::puts("");
}}
"""
with tempfile.TemporaryDirectory() as d:
    def load(name,txt,*args,sep=None):
        p=Path(d)/name
        p.with_suffix('.cpp').write_text(txt)
        subprocess.run([os.environ.get('CXX','g++'),'-O2','-std=c++14', '-I'+str(inc/'Public'),'-I'+str(inc/'Private'),str(p)+'.cpp','-o',str(p)],check=True)
        return np.loadtxt(io.BytesIO(subprocess.check_output([str(p),*args])),delimiter=sep)
    drive=load('kinematic',source).reshape(1001,4,4,3)
rows=env['movement']()
drive[:,:,1:,:]-=drive[:,:,:1,:]
drive[:,:,0,:]*=100.
xyz,faces,weights=h["read_mesh"](env["MODEL"].read_bytes())
rest=np.array(xyz)
trousers,coat=h["separate"](faces,weights)
shell,legacy=env['components'](faces,weights)
edges=np.asarray(sorted({tuple(sorted((a,b))) for f in trousers if min(rest[i,2] for i in f)>25 for a,b in zip(f,f[1:]+f[:1])}))
upper_ids,idx=np.unique(edges,return_inverse=True)
idx=idx.reshape(-1,2)
w=np.array([[weights[i].get(k,0.) for k in ['Pelvis','ThighL','ShinL','ThighR','ShinR']] for i in upper_ids])
assert np.allclose(w.sum(axis=1),1.)
ww=w[idx].sum(axis=1)
label=np.select([(ww[:,1:3].sum(axis=1)>0)&(ww[:,3:5].sum(axis=1)>0),ww[:,1:3].sum(axis=1)>0,ww[:,3:5].sum(axis=1)>0],['cross','L','R'],'pelvis')
old_set=set(map(tuple,legacy))
in_old=np.array([tuple(e) in old_set for e in edges])
print('original',len(legacy),'expanded',len(edges),Counter(label))
freq=Counter(x for f in coat for x in f)
cap,=[i for i,n in freq.items() if n>=16 and rest[i,2]<90]
coat=[f for f in coat if cap not in f]
left=rows[:,7,None]*[4.6,0.,16.5]
left[:,1:]+=rows[:,8:10]
right=rows[:,10,None]*[4.6,0.,16.5]
right[:,2]+=rows[:,16]
x=rest[upper_ids]
mixed=(np.c_[np.ones(len(x)),x][:,None,:]*w[:,1:,None]).reshape(len(x),16)
r=env['rotation']
def alt(t,k,pitch,pole,yaw,sway,tr,kr,back_pole,back_yaw,back_sway):
    out=x*w[:,:1]
    for side,p,q,J in ((-1,t,k,1),(1,tr,kr,3)):
        hip=np.array([0.,side*10.3,90.6]); knee=hip+[0,0,-40]
        a=(x-hip)@r(p)
        b=(x-knee)@r(p+q)+(knee-hip)@r(p)
        v=a*w[:,J:J+1]+b*w[:,J+1:J+2]
        if side>0:pole,yaw,sway=back_pole,back_yaw,back_sway
        axis=np.array([0.,0.,-1.])@(40*r(p)+38.1*r(p+q))
        axis/=np.linalg.norm(axis)
        v=np.cos(pole)*v+np.sin(pole)*np.cross(axis,v)+(v@axis)[...,None]*axis*(1.-np.cos(pole))
        c,s=np.cos(yaw),np.sin(yaw)
        v=v@r(-pitch)@np.array([[c,s,0],[-s,c,0],[0,0,1]])@r(pitch)
        out+=v+(hip+[0,sway,0])*w[:,J:J+2].sum(axis=1,keepdims=True)
    return out

print("Original edges also in expanded region",int(in_old.sum()))
results=[]
for diag in (0,1):
    shell_test=detector(rest[tris(shell,diag)])
    ids,tridx=np.unique(tris(coat,diag),return_inverse=True)
    tridx=tridx.reshape(-1,3)
    panelW=np.array([[weights[i].get(k,0.) for k in ('GoreL','GoreR')] for i in ids])
    for i in poses:
        xyz=mixed@drive[i].reshape(16,3)+x*w[:,:1]
        u,t,k,pitch,pole,yaw,sway,_,_,_,_,tr,kr,bp,by,bs,_=rows[i]
        error=np.linalg.norm(xyz-alt(t,k,pitch,pole,yaw,sway,tr,kr,bp,by,bs),axis=1).max()
        if not error<1.e-4: raise ValueError(('Inconsistent leg kinematics',i,error))
        a=xyz[idx]
        panel=(rest[ids]+panelW@np.array([left[i],right[i]]))[tridx]
        record=dict(diag=diag,sample=i,progress=u,FK_error_cm=error,right_thigh_deg=tr,right_knee_deg=kr)
        for key,hit in [('shell',shell_test(a)),('hem',detector(panel)(a))]:
            record[key]=len(hit)
            record[key+'_original']=int(in_old[hit].sum())
            for category in ('L','R','cross','pelvis'):
                record[key+'_'+category]=int((label[hit]==category).sum())
            record[key+'_pelvis_blend']=int((ww[hit,0]>0).sum())
            record[key+'_example']=('-'.join(map(str,edges[hit[0]])) if len(hit) else '')
        results.append(record)
        if len(poses)<16 or i%50==0:
            print('diag=%d, %5.1f%%  shell=%3d  hem=%3d  original=%d/%d  FK error %.3g cm' %
                  (diag,u*100,record['shell'],record['hem'],record['shell_original'],record['hem_original'],error),flush=True)
    for key in ('shell','hem'):
        subset=[z for z in results if z['diag']==diag and z[key]]
        if subset:
            peak=max(subset,key=lambda z:z[key])
            print('diag',diag,key,len(subset),'of',len(poses),'peak',peak[key],'at',peak['sample'])
        else: print('diag',diag,key,0,'of',len(poses))
if args.csv:
    with args.csv.open('x',newline='',encoding='utf-8') as f:
        out=csv.DictWriter(f,fieldnames=results[0].keys())
        out.writeheader()
        out.writerows(results)
assert len(edges)==2246 and len(panelW)>0
if any(item['shell'] or item['hem'] for item in results):
    raise SystemExit('Trouser edge hit during pull-up')
