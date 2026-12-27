"""Re-skin the exported glove vertices with UE skin matrices logged by -SaltContacts.
Run Tools/InspectLin.py first. Coordinates are world centimetres.
"""
import argparse,collections,csv,math,re
from pathlib import Path

ap=argparse.ArgumentParser()
ap.add_argument('log',type=Path)
ap.add_argument('csv',type=Path)
args=ap.parse_args()
vertices={'L':[],'R':[]}
for row in Path('Saved/Surveyor/gloves.dat').read_text().splitlines():
    s,*v=row.split()
    vertices[s].append(tuple(map(float,v)))
assert all(len(v)>1000 for v in vertices.values())
frames=collections.defaultdict(dict)
for line in args.log.read_text(errors='replace').splitlines():
    if 'SALT_GLOVE ' not in line:continue
    frame,t,idx,data=line.split('SALT_GLOVE ')[-1].split(' ',3)
    # UE's FVector::ToString supplies translation and three basis columns.
    values=list(map(float,re.findall(r'[XYZ]=([+\-.\d]+)',data)))
    assert len(values)==12,data
    frames[(int(frame),float(t))][int(idx)]=values
def transform(v,p,d,k):
    def at(m):
        return m[k]+sum(m[3+3*j+k]*v[j] for j in range(3))*.01
    return v[3]*at(p)+(1.-v[3])*at(d)
checks=[]
with args.csv.open('w') as target:
    out=csv.writer(target,lineterminator='\n')
    out.writerow(['frame','progress','side','over_stone','min_gap_mm','within_3mm','inside_band'])
    for (frame,t),pose in sorted(frames.items()):
        if not .276<=t<=.515:continue
        for idx,side in [(12,'L'),(13,'R')]:
            pts=[tuple(transform(v,pose[idx],pose[idx+3],k) for k in range(3)) for v in vertices[side]]
            gap=[(z+15426)*10 for x,y,z in pts if x>=5445 and abs(y-365)<=187]
            band=sum(5434<x<5446 and abs(y-365)<147 and abs(z+15435)<5.25 for x,y,z in pts)
            assert gap,(frame,t,side)
            checks.append((t,min(gap),band))
            out.writerow([frame,t,side,len(gap),round(min(gap),3),sum(abs(x)<=3 for x in gap),band])
assert any(.375<=t<=.43 for t,g,b in checks)
assert any(.46<=t<=.515 for t,g,b in checks)
print('Glove poses',len(checks),'min/max clearance mm',min(x[1] for x in checks),max(x[1] for x in checks),'rail overlaps',sum(x[2] for x in checks))
assert all(-.25<=g<=3 and not b for t,g,b in checks)
