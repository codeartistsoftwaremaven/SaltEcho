"""Review legacy and current optical states on the optional standalone CPU renderer."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]/'Saved'/'Stream'
images=[]
for name,fix,end in [('drawing',.25,-1),('locked',1,0),('title',1,7.5),('ninth',1,7.2),('mill',0,-1)]:
    state=[0]*53
    state[:8]=[94,5.74,-149.67,103.82,-16.36,93.6,3.65,-150.68]
    state[11:13]=[-1,-1]
    state[19]=60
    state[27:30]=[1,2,62]
    state[36]=1
    state[41:45]=[7,1,fix,end]
    if name in ('ninth','mill'):
        state.extend([0]*9)
        state[54:62]=[7,1,0,1,1,0,0,1]
        state[:5]=[90.18,13.16,-153.09,90.,0.]
        state[19]=64
    if name=='mill':
        state[:5]=[71.1,8.78,-151.42,127.49,-1.31]
        state[19]=94
        state[41:45]=[-1,0,0,-1]
        state[54:62]=[7,1,1,1,0,.42,0,0]
    buffer=subprocess.check_output([str(root/'render'),'one'],
        input=(' '.join(map(str,state))+'\n').encode(),timeout=40)
    assert buffer.startswith(b'\xff\xd8') and len(buffer)>3500
    (root/('cpu'+name+'.jpg')).write_bytes(buffer)
    images.append(buffer)
assert len(set(images))==5
print('PASS: CPU optical progress, lock, ending, ninth motif and workshop frames differ')
