#!/usr/bin/env python3
"""Triangulate both ways and test 1,001 actual climbing poses.
Adapted from the 0.13 climb probe. Checks the left trouser edges against
the connected torso and the movable lower jacket, not all self-collisions.
Requires a rebuilt Saved/Surveyor/Lin.fbx, NumPy, SciPy and C++14.
"""
from collections import defaultdict
from pathlib import Path
import io
import os
import runpy
import subprocess
import sys
import tempfile

import numpy as np
from scipy.spatial import cKDTree

sys.dont_write_bytecode = True
INC = Path("Plugins/SaltEcho/Source/SaltEcho")
MODEL = Path("Saved/Surveyor/Lin.fbx")


def movement():
    # Read both phases from the C++ contact test, including pole rotation,
    # weight shift, panel lift and tuck. Distances in the CSV are centimetres.
    with tempfile.TemporaryDirectory() as d:
        exe = Path(d)/"sample"
        subprocess.run([os.environ.get("CXX","g++"),"-std=c++14","-O2",
                        "-I"+str(INC/"Public"),"-I"+str(INC/"Private"),
                        "Tests/Ankle.cpp","-o",str(exe)],check=True)
        output = subprocess.check_output([str(exe),"--cloth"])
        rows = np.loadtxt(io.BytesIO(output), delimiter=",")
    assert rows.shape == (1001,17) and np.isfinite(rows).all()
    assert np.allclose(rows[:,0],np.linspace(0,1,1001))
    return rows


def components(faces, weights):
    parent = list(range(len(weights)))
    def find(i):
        while i!=parent[i]:
            parent[i]=parent[parent[i]]
            i=parent[i]
        return i
    for f in faces:
        for j in f[1:]:
            parent[find(j)] = find(f[0])
    pieces = defaultdict(list)
    for f in faces:
        pieces[find(f[0])].append(f)
    tagged = [(fset, {b for f in fset for i in f for b in weights[i]}) for fset in pieces.values()]
    def pick(required, allowed):
        fs = max((fset for fset, bones in tagged if required<=bones), key=len)
        return [f for f in fs if all(set(weights[i])<=allowed for i in f)]
    shell = pick({"ArmL","ArmR","Chest","Pelvis"},{"Chest","Pelvis"})
    trousers = pick({"ThighL","ThighR","Pelvis"},{"ThighL","ShinL"})
    edges = np.array(sorted({tuple(sorted((a,b))) for f in trousers
                             for a,b in zip(f,f[1:]+f[:1])}))
    return shell,edges


def rotation(deg):
    # 行向量乘旋转矩阵。角色局部坐标沿用 Tests/Hem.py，厘米，X 前、Y 右、Z 上。
    c,s = np.cos(np.radians(deg)),np.sin(np.radians(deg))
    return np.array([[c,0.,s],[0.,1.,0.],[-s,0.,c]])


def pose_factory(edges, rest, weights):
    # Traverse.cpp 停止移动，SurveyCamera.cpp 的 Weight 和 Run 为 0。
    # Lin.cpp 的 Pelvis 和 Chest 取 Id=0，胸额外偏航为 0。
    # 在角色局部系内应用膝部外转，再单独计算下摆蒙皮。
    ids,idx = np.unique(edges,return_inverse=True)
    idx = idx.reshape((-1,2))
    W = np.array([[weights[i].get(b,0.) for b in ("ThighL","ShinL")] for i in ids])
    assert np.max(abs(W.sum(axis=1)-1))<1e-6
    h,j = np.array([0.,-10.3,90.6]),np.array([0.,-10.3,50.6])
    def pose(t,k):
        p = (rest[ids]-h)@rotation(t)+h
        q = (rest[ids]-j)@rotation(t+k)+(j-h)@rotation(t)+h
        return (p*W[:,[0]]+q*W[:,[1]])[idx]
    return pose


def overlap_factory(rest, shell, diag):
    # 包围球排除不可能命中的三角形，随后做严格的双向线段-三角形相交。
    rotated = [f[diag:]+f[:diag] for f in shell]
    triangles = rest[np.array([(f[0],f[j],f[j+1]) for f in rotated for j in range(1,len(f)-1)])]
    return detector(triangles,diag)

def intersections(edge,triangles):
    return detector(triangles,None)(edge)

def detector(triangles,diag):
    center = triangles.mean(axis=1)
    radius = np.linalg.norm(triangles-center[:,None,:],axis=2).max()
    tree = cKDTree(center)
    if diag is not None:print("上衣三角形数",len(triangles),"三角剖分起点",diag)
    def detect(sides):
        start,end = sides[:,0],sides[:,1]
        mid = (start+end)/2
        dist = np.linalg.norm(start-end,axis=1)/2
        candidates = tree.query_ball_point(mid,float(radius+dist.max()))
        i = np.repeat(np.arange(len(sides)),[len(c) for c in candidates])
        if not len(i):
            return 0
        j = np.asarray([x for row in candidates for x in row],dtype=int)
        p = start[i]
        d = end[i]-p
        a,b,c = triangles[j].transpose((1,0,2))
        e,f = b-a,c-a
        h = np.cross(d,f)
        def dot(x,y):
            return (x*y).sum(axis=1)
        det = dot(e,h)
        with np.errstate(divide="ignore",invalid="ignore"):
            r = p-a
            q = np.cross(r,e)
            u,v,t = dot(r,h)/det,dot(d,q)/det,dot(f,q)/det
            ok = (np.abs(det)>1e-10)&(np.minimum.reduce([u,v,1-u-v,t,1-t])>1e-6)
        return len(np.unique(i[ok]))
    return detect


def main():
    read=runpy.run_path("Tests/Hem.py")["read_mesh"]
    xyz,faces,weights=read(MODEL.read_bytes())
    rest=np.asarray(xyz)
    shell,edges=components(faces,weights)
    assert len(edges)>0 and len(shell)>0
    print("左裤腿候选边数",len(edges))
    pose=pose_factory(edges,rest,weights)
    rows=movement()
    h=np.array([0.,-10.3,90.6])
    def turn(t,k,pitch,r,yaw,sway):
        axis=np.array([0.,0.,-1.])@(40*rotation(t)+38.1*rotation(t+k))
        axis/=np.linalg.norm(axis)
        d=pose(t,k)-h
        a,b=np.cos(yaw),np.sin(yaw)
        x=np.cos(r)*d+np.sin(r)*np.cross(axis,d)+(d@axis)[...,None]*axis*(1.-np.cos(r))
        return h+x@rotation(-pitch)@np.array([[a,b,0],[-b,a,0],[0,0,1]])@rotation(pitch)+np.array([0.,sway,0.])
    from collections import Counter
    _,coat=runpy.run_path("Tests/Hem.py")["separate"](faces,weights)
    freq=Counter(x for f in coat for x in f)
    cap,=[i for i,n in freq.items() if n>=16 and rest[i,2]<90]
    coat=[f for f in coat if cap not in f]
    translate=np.array([4.6,0.,16.5])
    left=rows[:,7,None]*translate
    left[:,1:]+=rows[:,8:10]
    right=rows[:,10,None]*translate
    right[:,2]+=rows[:,16]
    delta=max(np.linalg.norm(np.diff(offset,axis=0),axis=1).max() for offset in (left,right))
    print('Peak panel delta (cm)',delta)
    assert delta<1.
    for diag in range(2):
        detect=overlap_factory(rest,shell,diag)
        rotated=[f[diag:]+f[:diag] for f in coat]
        tris=np.array([(f[0],f[j],f[j+1]) for f in rotated for j in range(1,len(f)-1)])
        ids,idx=np.unique(tris,return_inverse=True)
        idx=idx.reshape(-1,3)
        movement_weights=np.array([[weights[i].get(k,0.) for k in ('GoreL','GoreR')] for i in ids])
        upper=lower=0
        for i,(_,t,k,pitch,r,yaw,sway) in enumerate(rows[:,:7]):
            a=turn(t,k,pitch,r,yaw,sway)
            upper+=bool(detect(a))
            panel=(rest[ids]+movement_weights@np.array([left[i],right[i]]))[idx]
            valid=a[a[:,:,2].max(axis=1)>panel[:,:,2].min()]
            if len(valid):lower+=bool(intersections(valid,panel))
        print('Poses',len(rows),'upper shell',upper,'hem',lower)
        assert upper==lower==0

if __name__=='__main__':main()
