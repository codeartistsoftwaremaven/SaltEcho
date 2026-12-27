"""Audit the input files in a fresh checkout, including OBJ author tags and motion clips."""
import hashlib,json,struct
from pathlib import Path

base=Path(__file__).resolve().parents[1]
root=base/'Art/Field12'
manifest=json.loads((root/'manifest.json').read_text())
for key,rec in manifest.items():
    data=(root/key).read_bytes()
    assert rec['license']=='CC0-1.0' and rec['download'].startswith('https://')
    assert rec['bytes']==len(data) and rec['sha256']==hashlib.sha256(data).hexdigest(),key
    if key.endswith('.obj'):
        assert b'# license CC0' in data[:512] and b'# author MRT' in data[:512]
    if key.endswith('.glb'):
        assert data[:4]==b'glTF'
        scene=json.loads(data[20:20+struct.unpack_from('<I',data,12)[0]])
        assert {'Idle_Loop','Walk_Loop','Jog_Fwd_Loop'}<={a['name'] for a in scene['animations']}
print('Field kit:',len(manifest),'licensed inputs, three retarget sources')
