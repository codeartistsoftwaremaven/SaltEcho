"""Inspect the Blender 2.93 binary interchange file before launching UE.
Also emit weighted leg samples for the no-engine canal check. Trusted local inputs only.
"""
from pathlib import Path
from collections import defaultdict
import struct,zlib,io

base=Path(__file__).resolve().parents[1]
stream=io.BytesIO((base/'Saved/Surveyor/Lin.fbx').read_bytes())
read=stream.read
def take(fmt):
    return struct.unpack('<'+fmt,read(struct.calcsize('<'+fmt)))
assert read(23).startswith(b'Kaydara FBX Binary')
wide=take('I')[0]>=7500
def prop():
    kind=read(1).decode('ascii')
    if kind in 'SR':return read(take('I')[0])
    if kind in 'ifdlbc':
        n,enc,size=take('III')
        data=read(size)
        return struct.unpack('<%d%s'%(n,{'l':'q','c':'b'}.get(kind,kind)),zlib.decompress(data) if enc else data)
    return take(dict(Y='h',C='b',I='i',F='f',D='d',L='q')[kind])[0]
def nodes(limit):
    result=defaultdict(list)
    while stream.tell()<limit:
        end,count,size,length=take('QQQB' if wide else 'IIIB')
        if not end:break
        kind=read(length).decode('ascii')
        fields=[prop() for _ in range(count)]
        result[kind].append((fields,nodes(end)))
        stream.seek(end)
    return result
fbx=nodes(len(stream.getbuffer()))
objs=fbx['Objects'][0][1]
mesh=objs['Geometry'][0][1]
def value(node,k):return node[k][0][0][0]
points=value(mesh,'Vertices')
assert len(points)==3*61203
uv=[list(zip(*[iter(value(n,'UV'))]*2)) for fields,n in mesh['LayerElementUV']]
assert len(uv)==3
assert len(set(uv[1]))>25 and len(set(uv[2]))>12
bones={fields[0]:fields[1].split(b'\0')[0].decode() for fields,n in objs['Model'] if fields[2]==b'LimbNode'}
links={fields[2]:bones[fields[1]] for fields,n in fbx['Connections'][0][1]['C'] if fields[1] in bones}
sk=defaultdict(dict)
for fields,n in objs['Deformer']:
    if fields[2]!=b'Cluster' or 'Indexes' not in n:continue
    for j,w in zip(value(n,'Indexes'),value(n,'Weights')):
        sk[j][links[fields[0]]]=w
assert len(bones)==40 and len(sk)==len(points)//3
assert all(abs(sum(w.values())-1)<.001 for w in sk.values())
p=base/'Saved/Surveyor/legs.dat'
p.parent.mkdir(parents=True,exist_ok=True)
with p.open('w') as out:
    count=0
    for j in sorted(sk):
        w=sk[j]
        if not any(k.startswith(('Thigh','Foot','Shin')) for k in w):continue
        side='L' if any(k.endswith('L') for k in w) else 'R'
        x,y,z=points[j*3:j*3+3]
        print(x*.01,-y*.01,z*.01,*(w.get(k+side,0.) for k in ('Thigh','Shin','Foot')),file=out)
        count+=1
print('LIN FBX',len(sk),'weighted vertices',len(bones),'bones',count,'leg probes, UV pairs',list(map(len,uv)))
# Section the actual jacket mesh at the heights of the upper trouser vertices.
# The ray starts on the torso axis so the old olive protrusions outside the
# tapered hem fail, even if the body is hidden by the pack in screenshots.
faces=[]
poly=[]
for k in value(mesh,'PolygonVertexIndex'):
    poly.append(k if k>=0 else ~k)
    if k<0:
        faces.append(poly)
        poly=[]
def point(i):
    x,y,z=points[3*i:3*i+3]
    return (x,-y,z)
def coat(tri):
    vs=[point(j) for j in tri]
    return (max(v[2] for v in vs)>=84 and min(v[2] for v in vs)<90 and
            all(set(sk[j])<={'Pelvis','GoreL','GoreR'} for j in tri))
# A fully pelvis-bound waistband is still part of the trousers. Identify
# the connected fabric islands before measuring their cross sections.
parent=list(range(len(sk)))
def find(i):
    while parent[i]!=i:
        parent[i]=parent[parent[i]]
        i=parent[i]
    return i
for f in faces:
    for i in f[1:]:parent[find(i)]=find(f[0])
groups={}
for f in faces:groups.setdefault(find(f[0]),[]).append(f)
def island(keys):
    candidates=[rows for rows in groups.values() if keys<={k for f in rows for j in f for k in sk[j]}]
    return max(candidates,key=len)
cloth=[f for f in island({'GoreL','GoreR','Pelvis','Chest'}) if coat(f)]
pants={i for f in island({'ThighL','ThighR','Pelvis'}) for i in f}
def outside(x,y,z):
    # +X ray vs intersections with constant-Z contour
    crossings=0
    for f in cloth:
        cut=[]
        for j,k in zip(f,f[1:]+f[:1]):
            a,b,c=point(j)
            d,e,g=point(k)
            if (c>z)==(g>z):continue
            t=(z-c)/(g-c)
            cut.append((a+t*(d-a),b+t*(e-b)))
        for (a,b),(d,e) in zip(cut[::2],cut[1::2]):
            if (b>y)!=(e>y) and x<a+(d-a)*(y-b)/(e-b):crossings+=1
    return bool(crossings%2==0)
waist=[point(i) for i in pants if 84.6<=point(i)[2]<=89]
miss=sum(outside(*v) for v in waist)
print('LIN hem:',miss,'outside of',len(waist),'trouser samples')
assert len(waist)>10 and not miss
with (p.parent/'gloves.dat').open('w') as out:
    for i,w in sorted(sk.items()):
        for side in 'LR':
            if 'Palm'+side in w or 'Digits'+side in w:
                print(side,*point(i),w.get('Palm'+side,0.),file=out)
