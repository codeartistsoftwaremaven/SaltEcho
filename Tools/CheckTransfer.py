"""Reduce -SaltContacts transforms using the actual FBX weights (requires numpy).
Run Tools/InspectLin.py first. Distance is closest sampled vertex, not a contact force.
"""
import argparse
import csv
import re
from pathlib import Path
import numpy as np

def parts():
    folder = Path('Saved/Surveyor')
    legs = np.loadtxt(str(folder/'legs.dat'))
    gloves = (folder/'gloves.dat').read_text().splitlines()
    for side in 'LR':
        g = np.array([[float(v) for v in row.split()[1:]] for row in gloves if row.startswith(side)])
        yield 'glove'+side, g[:, :3]/100., {'Palm'+side:g[:, 3], 'Digits'+side:1.-g[:, 3]}
        for label, low, high in [('knee', .39, .58), ('boot', -.1, .22), ('leg', -.1, 2.)]:
            vs = legs[((legs[:, 1]<0)==(side=='L')) & (legs[:, 2]>=low) & (legs[:, 2]<high)]
            weights = {k+side:vs[:, i+3] for i,k in enumerate(('Thigh','Shin','Foot'))}
            weights['Pelvis'] = 1.-vs[:, 3:].sum(1)
            assert len(vs)>30
            yield label+side, vs[:, :3], weights

def frames(log):
    poses = {}
    for line in log.read_text(errors='replace').splitlines():
        if 'SALT_TRANSFER ' not in line:
            continue
        i, time, u, d, bone, values = line.split('SALT_TRANSFER ')[1].split(' ',5)
        matrix = np.array(re.findall(r'[XYZ]=([+\-.\d]+)', values), float).reshape(4, 3)
        poses.setdefault((int(i), float(time), float(u), int(d)), {})[bone] = matrix
    return sorted(poses.items())

# Local centimetres from the centre of the lip. SunkenStreet.h
boxes = [('deck',(0,-187,-400),(855,187,0)), ('approach',(-173,-187,-294),(0,187,-166))]
for i in range(3):
    z = -9-28*i
    boxes.extend([('rail%d'%i,(-11,-147,z-5.25),(1,147,z+5.25)),
                  ('light%d'%i,(-15.5,-22.5,z-2.7),(-9.5,22.5,z+2.7))])

def report(log, target):
    skin = list(parts())
    seen, gaps = set(), []
    last = None
    handoffs = []
    with target.open('w') as fp:
        out = csv.writer(fp,lineterminator='\n')
        out.writerow(['frame','game_seconds','haul','motion','region','closest','gap_mm','depth_mm','deck_mm'])
        for (frame,time,u,d),pose in frames(log):
            phase = 'hang' if last==u else ('up' if d==1 else 'down')
            last = u
            seen.add(phase)
            support, palm = [], []
            for label, pts, weights in skin:
                p = sum(w[:,None]*(pose[k][0]+pts.dot(pose[k][1:])) for k,w in weights.items())
                p -= (5445.,365.,-15426.)
                distances = []
                for name,lo,hi in boxes:
                    delta = np.maximum(lo-p,p-hi)
                    dst = np.sqrt((np.maximum(0.,delta)**2).sum(1).min())*10
                    distances.append((dst,name,max(0.,-delta.max(1).min())*10))
                gap, obj, _ = min(distances)
                depth = max(v[2] for v in distances)
                deck = distances[0][0]
                assert depth<=.25, (frame, phase, u, label, depth)
                if label.startswith('glove'):
                    palm.append(deck)
                if label.startswith('boot'):
                    support.append(deck)
                out.writerow([frame,time,u,phase,label,obj,round(gap,3),round(depth,3),round(deck,3)])
            if .50<=u<=.65:
                handoffs.append(min(palm+support))
            if .555<=u<=.90:
                gaps.append(min(support))
    print(log.parent, sorted(seen), len(gaps), 'support samples, worst boot/deck mm',max(gaps or [-1]))
    assert handoffs and max(handoffs)<=5., handoffs
    assert seen.issuperset({'up','down'}) and gaps and max(gaps)<=50.

if __name__=='__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('log', type=Path)
    ap.add_argument('csv', type=Path)
    args = ap.parse_args()
    report(args.log,args.csv)
