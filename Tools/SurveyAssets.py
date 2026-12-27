"""Fetch only manifest-pinned CC0 sources; verify both the inputs and cooked editor cache."""
import argparse,base64,hashlib,json,os,shutil,sys,urllib.request
from pathlib import Path

base=Path(__file__).resolve().parents[1]
art=base/'Art/Surveyor'
out=base/'Saved/Surveyor'
catalog=art/'manifest.json'
items=json.loads(catalog.read_text())
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None

def fetch(path,rec,offline):
    if sha(path)==rec['sha256']:return
    if offline:raise SystemExit("Missing or changed: "+str(path))
    url=rec['download']
    assert rec['license']=='CC0-1.0' and url.startswith('https://')
    req=urllib.request.Request(url,headers={'User-Agent':'SaltEchoSurvey/0.11'})
    with urllib.request.urlopen(req,timeout=90) as res:data=res.read()
    if '/git/blobs/' in url:data=base64.b64decode(json.loads(data)['content'])
    if len(data)!=rec['bytes'] or hashlib.sha256(data).hexdigest()!=rec['sha256']:
        raise SystemExit("Hash mismatch: "+str(path))
    tmp=path.with_suffix('.part')
    tmp.write_bytes(data)
    tmp.replace(path)

def signature():
    files=[catalog,art/'Lin.fbx',base/'Tools/LinImport.py',base/'Tools/Tailor.py']
    files.extend(base/'Art/Field12'/('copper_'+c+'_1k.jpg') for c in ['diff','nor_dx','rough'])
    files.append(base/'Art/Shore/manifest.json')
    for part,labels in [('Surveyor',['SK_Lin','SK_Lin_Skeleton','M_Shell','M_Canvas','M_Metal','M_Hide','M_Hair','M_Skin','T_hessian_230_nor_dx','T_hessian_230_rough']),
                        ('PortKit',['M_Ashlar','M_Infill','M_Copper','T_copper_diff','T_copper_nor_dx','T_copper_rough'])]:
        for key in items:
            if not key.endswith('.jpg'):continue
            if (key.startswith(('brown_leather','terlenka')))==(part=='Surveyor'):
                labels.append('T_'+key[:-7])
        files.extend(base/'Content/Harbor'/part/(name+'.uasset') for name in labels)
    return {str(p.relative_to(base)):sha(p) for p in files}

def main():
    ap=argparse.ArgumentParser()
    for key in ('offline','ready','seal'):ap.add_argument('--'+key,action='store_true')
    opt=ap.parse_args()
    seal=out/'import.json'
    if opt.ready or opt.seal:
        state=signature()
        missing=[k for k,v in state.items() if not v]
        if missing:raise SystemExit('Missing: '+', '.join(missing))
        text=json.dumps(state,sort_keys=True,indent=2)
        if opt.seal:seal.write_text(text)
        elif not seal.exists() or seal.read_text()!=text:sys.exit(1)
        return
    out.mkdir(parents=True,exist_ok=True)
    for key,rec in items.items():fetch(art/key,rec,opt.offline)
    shutil.copyfile(str(art/'Lin.fbx'),str(out/'Lin.fbx'))
if __name__=='__main__':main()
