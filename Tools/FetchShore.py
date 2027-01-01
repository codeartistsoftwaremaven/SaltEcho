"""Fetch the exact CC0 originals in the project manifest into the local source cache."""
from pathlib import Path
from urllib.request import Request, urlopen
import concurrent.futures, hashlib, json, sys

root=Path(__file__).resolve().parents[1] / 'Art' / 'Shore'
manifest=json.loads((root/'manifest.json').read_text(encoding='utf-8'))['assets']

def get(spec):
    url=spec['url']
    if not url.startswith('https://dl.polyhaven.org/file/ph-assets/'):
        raise ValueError('Unexpected asset source')
    dest=root/url.rsplit('/',1)[1]
    def matches(data):
        return len(data)==spec['bytes'] and hashlib.sha256(data).hexdigest()==spec['sha256']
    if dest.is_file() and matches(dest.read_bytes()):
        return
    if '--offline' in sys.argv:
        raise ValueError('Missing or changed '+dest.name)
    request=Request(url, headers={'User-Agent':'SaltEcho/0.10 independent archaeology game art import'})
    with urlopen(request,timeout=90) as response:
        data=response.read(spec['bytes']+1)
    if not matches(data):
        raise ValueError('Digest mismatch for '+dest.name)
    tmp=dest.with_suffix(dest.suffix+'.part')
    tmp.write_bytes(data)
    tmp.replace(dest)

if __name__=='__main__':
    if '--ready' in sys.argv:
        content=root.parents[1]/'Content'/'Harbor'/'Shore'
        expected=['M_Evaporite','M_Film019']
        for key,entry in manifest.items():
            if key!='dry_ground_01':
                expected.append('M_'+key)
            for kind in entry['files']:
                channel={'Diffuse':'diff','Rough':'rough'}.get(kind,kind)
                expected.append('SM_'+key if kind=='fbx' else 'T_'+key+'_'+channel)
        sys.exit(int(any(not p.is_file() or not p.stat().st_size
                         for p in (content/(n+'.uasset') for n in expected))))
    files=[f for entry in manifest.values() for f in entry['files'].values()]
    with concurrent.futures.ThreadPoolExecutor(4) as workers:
        list(workers.map(get,files))
    print('Verified',len(files),'Poly Haven sources')
