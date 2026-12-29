"""Fetch only manifest-pinned CC0 sources; verify both the inputs and cooked editor cache."""
import argparse,base64,hashlib,json,os,subprocess,sys,urllib.request,zipfile
from pathlib import Path

base=Path(__file__).resolve().parents[1]
art=base/'Art/Surveyor'
out=base/'Saved/Surveyor'
catalog=art/'manifest.json'
items=json.loads(catalog.read_text())
fit_inputs=sorted(k for k in items if k=='base.obj' or k.endswith('.target.gz') or 'member' in items[k])
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest() if p.is_file() else None

def fetch(path,rec,offline):
    if sha(path)==rec['sha256']:return
    if offline:raise SystemExit("Missing or changed: "+str(path))
    url=rec['download']
    assert rec['license']=='CC0-1.0' and url.startswith('https://')
    req=urllib.request.Request(url,headers={'User-Agent':'SaltEchoSurvey/0.11'})
    if 'member' in rec:
        # One pinned upstream archive, never extract arbitrary archive paths.
        cache=out/(rec['archive_sha256']+'.zip')
        if not cache.is_file() or sha(cache)!=rec['archive_sha256']:
            with urllib.request.urlopen(req,timeout=150) as res:data=res.read()
            if hashlib.sha256(data).hexdigest()!=rec['archive_sha256']:
                raise SystemExit("Archive changed: "+url)
            cache.write_bytes(data)
        with zipfile.ZipFile(str(cache)) as pack:data=pack.read(rec['member'])
    else:
        with urllib.request.urlopen(req,timeout=90) as res:data=res.read()
    if '/git/blobs/' in url:data=base64.b64decode(json.loads(data)['content'])
    if len(data)!=rec['bytes'] or hashlib.sha256(data).hexdigest()!=rec['sha256']:
        raise SystemExit("Hash mismatch: "+str(path))
    tmp=path.with_suffix('.part')
    tmp.write_bytes(data)
    tmp.replace(path)

def pattern():
    files=[base/'Tools/Tailor.py',art/'Gusset.json']+sorted((base/'Art/Field12').glob('*.obj'))
    data={str(p.relative_to(base)):sha(p) for p in files}
    data.update({k:items[k]['sha256'] for k in fit_inputs})
    data['strengths']={k:items[k].get('strength') for k in fit_inputs}
    return data

def tailor(offline):
    # The 0.12 interchange files are an archive. Never import a 36-bone
    # mesh into the 40-bone pose driver or overwrite the previous originals.
    stamp=out/'pattern.json'
    sources=pattern()
    def state():
        return {'pattern':sources, 'model':sha(out/'Lin.fbx'), 'edit':sha(out/'Lin.blend')}
    if stamp.exists() and all((out/n).is_file() for n in ('Lin.fbx','Lin.blend')):
        if json.loads(stamp.read_text())==state():return
    for name in fit_inputs:fetch(art/name,items[name],offline)
    try:
        subprocess.check_call([os.environ.get('BLENDER','blender'),'-b','-t','4','--factory-startup',
            '--python-exit-code','1','-P',str(base/'Tools/Tailor.py')],cwd=str(base))
    except FileNotFoundError:
        raise SystemExit('Set BLENDER to the Blender 2.93.18 executable for the 0.16 fitting step.')
    subprocess.check_call([sys.executable,str(base/'Tools/InspectLin.py')],cwd=str(base))
    result=state()
    if not result['model'] or not result['edit']:raise SystemExit('Incomplete Lin export')
    stamp.write_text(json.dumps(result,sort_keys=True))

def signature():
    files=[catalog,art/'Gusset.json',out/'Lin.fbx',base/'Tools/LinImport.py',base/'Tools/Tailor.py']
    files.extend(sorted((base/'Art/Field12').glob('*.obj')))
    files.extend(base/'Art/Field12'/('copper_'+c+'_1k.jpg') for c in ['diff','nor_dx','rough'])
    files.append(base/'Art/Shore/manifest.json')
    for part,labels in [('Surveyor',['SK_Lin','SK_Lin_Skeleton','M_Shell','M_Canvas','M_Metal','M_Hide','M_Hair','M_Skin','M_Brow','M_Lash','M_Eye','T_Hair','T_Brow','T_Lash','T_hessian_230_nor_dx','T_hessian_230_rough']),
                        ('PortKit',['M_Ashlar','M_Coursed','M_Infill','M_Copper','T_copper_diff','T_copper_nor_dx','T_copper_rough'])]:
        for key in items:
            if not key.endswith('.jpg'):continue
            if (key.startswith(('brown_leather','terlenka')))==(part=='Surveyor'):
                labels.append('T_'+key[:-7])
        files.extend(base/'Content/Harbor'/part/(name+'.uasset') for name in labels)
    return {str(p.relative_to(base)):sha(p) for p in files}

def main():
    ap=argparse.ArgumentParser()
    for key in ('offline','ready','seal','fit'):ap.add_argument('--'+key,action='store_true')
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
    tailor(opt.offline)
    if not opt.fit:
        for key,rec in items.items():fetch(art/key,rec,opt.offline)
if __name__=='__main__':main()
