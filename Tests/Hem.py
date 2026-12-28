#!/usr/bin/env python3
"""Salt Echo 0.13 · 低位调查衣摆检查，改自随附的 hem_probe.py。

在仓库根目录运行 python3 Tests/Hem.py
仅依赖 Python 3.6+ 标准库。只读检查 Lin.fbx，不执行项目代码，也不写 Saved。
默认输出诊断并正常退出。加 --strict 后，只要有一帧出现侧面相交就返回 1。

假定调查期间静止、未侧移、未登船，无其他动作混合。按角色局部空间
的真实权重检查上裤腿网格边和外套侧面。只测原面边，不测四边形对角线。
排除下摆中心封盖，避免把裤子从衣摆下方伸出当成穿模。相交边数不代表
破洞数，采样占比不代表实机可见概率。没有模拟遮挡、光照和 UE 烹制误差。
"""
import argparse
from collections import defaultdict, Counter
from functools import lru_cache
import hashlib
import io
import math
from pathlib import Path
import struct
import zlib

MODEL = Path('Saved/Surveyor/Lin.fbx')
FIELD = Path('Plugins/SaltEcho/Source/SaltEcho/Public')


def read_mesh(blob):
    """读取项目所用的二进制 FBX。仅用于可信文件，不是通用导入器。"""
    buf = io.BytesIO(blob)
    def take(fmt):
        return struct.unpack('<' + fmt, buf.read(struct.calcsize('<' + fmt)))
    if not buf.read(23).startswith(b'Kaydara FBX Binary'):
        raise ValueError('Expected binary FBX')
    node_fmt = 'QQQB' if take('I')[0] >= 7500 else 'IIIB'

    def prop():
        key = buf.read(1).decode('ascii')
        if key in ('S', 'R'):
            return buf.read(take('I')[0])
        if key in 'ifdlbc':
            n, compressed, size = take('III')
            payload = buf.read(size)
            code = {'l': 'q', 'c': 'b'}.get(key, key)
            return struct.unpack(f'<{n}{code}', zlib.decompress(payload) if compressed else payload)
        return take(dict(Y='h', C='b', I='i', F='f', D='d', L='q')[key])[0]

    def nodes(stop):
        out = defaultdict(list)
        while buf.tell() < stop:
            end, n, _, length = take(node_fmt)
            if not end:
                break
            name = buf.read(length).decode('ascii')
            data = [prop() for _ in range(n)]
            out[name].append((data, nodes(end)))
            buf.seek(end)
        return out

    def arr(table, key):
        return table[key][0][0][0]

    root = nodes(len(blob))
    obj = root['Objects'][0][1]
    mesh, = [node for rec, node in obj['Geometry'] if rec[2] == b'Mesh']
    xyz = iter(arr(mesh, 'Vertices'))
    points = [(x, -y, z) for x, y, z in zip(xyz, xyz, xyz)]
    faces, face = [], []
    for j in arr(mesh, 'PolygonVertexIndex'):
        face.append(j if j >= 0 else ~j)
        if j < 0:
            faces.append(face)
            face = []
    bones = {m[0]: m[1].split(b'\0')[0].decode() for m, _ in obj['Model'] if m[2] == b'LimbNode'}
    links = {c[2]: bones[c[1]] for c, _ in root['Connections'][0][1]['C'] if c[1] in bones}
    weights = [dict() for _ in points]
    for rec, cluster in obj['Deformer']:
        if rec[2] == b'Cluster' and 'Indexes' in cluster:
            for i, w in zip(arr(cluster, 'Indexes'), arr(cluster, 'Weights')):
                if w > 0:
                    weights[i][links[rec[0]]] = w
    return points, faces, weights


def separate(faces, weights):
    """按连通性和骨骼分组，避免把同样使用 Pelvis 的裤腰或拉链算作外套。"""
    parent = list(range(len(weights)))
    def find(i):
        while i != parent[i]:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for face in faces:
        for j in face[1:]:
            parent[find(j)] = find(face[0])
    pieces = defaultdict(list)
    for face in faces:
        pieces[find(face[0])].append(face)
    def select(required):
        candidates = [part for part in pieces.values()
                      if required <= {b for f in part for i in f for b in weights[i]}]
        return max(candidates, key=len)
    return select({'ThighL', 'ThighR', 'Pelvis'}), select({'Pelvis', 'Chest', 'GoreL', 'GoreR'})


def sub(a, b):
    return (a[0]-b[0], a[1]-b[1], a[2]-b[2])


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def dot(a, b):
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]


def hit(o, d, a, e, f):
    """Möller–Trumbore 线段与三角形严格相交。接受两个朝向，排除擦边。"""
    h = cross(d, f)
    det = dot(e, h)
    if abs(det) < 1e-10:
        return None
    r = sub(o, a)
    q = cross(r, e)
    u, v, t = dot(r, h)/det, dot(d, q)/det, dot(f, q)/det
    if min(u, v, 1-u-v, t, 1-t) > 1e-6:
        return o[2] + t*d[2]
    return None


def check_source():
    # 角度与时间固定于该版的静止低位调查。遇到新驱动时避免静默沿用。
    source = {
        FIELD/'FieldKit.h': ['{0,-.103,.906}', '{0,.103,.906}', 'returnTrace?38.:I==1?92.:74.;'],
        FIELD/'LostBasin.h': ['Ease(Time/.55)*SaltHarbor::Ease((2.05-Time)/.55)'],
        FIELD/'HarborLogic.h': ['returnT*T*(3-2*T);'],
        Path('Source/SaltEchoGame/SurveyCamera.cpp'): ['A+=Study*(Bend-A);'],
    }
    for path, snippets in source.items():
        data = ''.join(path.read_text(encoding='utf8').split())
        if any(s not in data for s in snippets):
            raise ValueError(f'动作常量或公式发生变化，请复核 {path}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--strict', action='store_true', help='有相交时退出码为 1')
    strict = parser.parse_args().strict
    check_source()
    data = MODEL.read_bytes()
    print(f'{MODEL}  SHA-256 {hashlib.sha256(data).hexdigest()}')
    points, faces, weights = read_mesh(data)
    trousers, jacket = separate(faces, weights)
    # 选取上裤腿及腰部。低位调查时髋只有绕横轴的转动。
    edges = sorted({tuple(sorted((a, b))) for f in trousers
                    if min(points[j][2] for j in f) > 60
                    for a, b in zip(f, f[1:]+f[:1])})
    ids = sorted({i for edge in edges for i in edge})
    if not ids or any(set(weights[i])-{'Pelvis', 'ThighL', 'ThighR'} for i in ids):
        raise ValueError('上裤腿蒙皮发生变化，需扩展变换公式')
    # 下摆封盖中心与整圈底边相连。侧面四边形按 0-2 对角线三角化。
    counts = Counter(i for f in jacket for i in f)
    cap, = [i for i, n in counts.items() if n >= 16 and points[i][2] < 90]
    def ease(t):
        t=min(1.,max(0.,t))
        return t*t*(3-2*t)
    shell = [tuple((f[0],f[j],f[j+1])) for f in jacket
             if cap not in f and min(points[k][2] for k in f)<109
             for j in range(1,len(f)-1)]
    vertices=set(ids).union(*shell)
    assert all(set(weights[j])<={'Chest','Pelvis','GoreL','GoreR'} for tri in shell for j in tri)
    @lru_cache(None)
    def scan(factor):
        rot = {k: (math.cos(math.radians(factor*a)), math.sin(math.radians(factor*a)))
               for k,a in [('ThighL',92),('ThighR',74)]}
        # Match the independently lifted front panels of the shell in Lin.cpp.
        fold = {'GoreL':ease(92*factor/86), 'GoreR':ease(74*factor/86)}
        posed = {}
        for i in vertices:
            x,y,z = points[i]
            dx=dz=0.
            for bone,w in weights[i].items():
                if bone in rot:
                    c,s=rot[bone]
                    dx += w*((c-1)*x-s*(z-90.6))
                    dz += w*(s*x+(c-1)*(z-90.6))
                if bone in fold:
                    dx+=w*fold[bone]*4.6
                    dz+=w*fold[bone]*16.5
            posed[i]=(x+dx,y,z+dz)
        tris=[]
        for tri in shell:
            a,b,c=(posed[j] for j in tri)
            y,z=zip(a[1:],b[1:],c[1:])
            tris.append((min(y),max(y),min(z),max(z),a,sub(b,a),sub(c,a)))
        pairs=[]
        for i,j in edges:
            lo,hi=sorted((posed[i][1],posed[j][1]))
            pairs.append((i,j,[t[2:] for t in tris if hi>=t[0] and lo<=t[1]]))
        cuts = {}
        for i,j,triangles in pairs:
            a, b = posed[i], posed[j]
            lo, hi = sorted((a[2], b[2]))
            if hi < 83 or lo > 109:
                continue
            d = sub(b, a)
            for floor, top, p, e, f in triangles:
                if hi >= floor and lo <= top:
                    z = hit(a, d, p, e, f)
                    if z is not None:
                        cuts[i,j] = max(z, cuts.get((i,j), -math.inf))
        return cuts

    print(f'上裤腿 {len(edges)} 条边，外套侧面 {len(shell)} 个三角形，排除封盖')
    for weight in (0, .5, .75, 1):
        cuts = scan(weight)
        print(f'髋角 {92*weight:g}° / {74*weight:g}°，严格相交 {len(cuts)} 条裤边')
        if cuts:
            key = max(cuts, key=cuts.get)
            print(f'  最高交点局部 z={cuts[key]:.3f} cm，FBX 顶点索引从 0 开始，边 {key}')
    times = [n/60 for n in range(123)]  # [0, 2.05) 秒
    hits = [t for t in times if scan(round(ease(t/.55)*ease((2.05-t)/.55), 12))]
    print(f'低位调查 60 Hz 等间隔采样，{len(hits)}/{len(times)} 帧有相交。仅为离线几何检查，未检查玩家镜头可见性。')
    return int(strict and bool(hits))


if __name__ == '__main__':
    raise SystemExit(main())
