"""Pinned CC0 inputs for the E master. Existing edited inputs are never replaced."""
import argparse
import hashlib
import json
from pathlib import Path
from urllib.request import urlopen

def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('--offline',action='store_true')
    opt=cli.parse_args()
    root=Path(__file__).resolve().parents[1]/'Art'/'Patina'
    for stem,meta in json.loads((root/'manifest.json').read_text()).items():
        link=meta['url']
        if not stem.isidentifier() or link!='https://dl.polyhaven.org/file/ph-assets/Models/fbx/1k/{0}/{0}_1k.fbx'.format(stem):
            raise ValueError(stem)
        path=root/(stem+'.fbx')
        if not path.exists() and not opt.offline:
            with urlopen(link,timeout=100) as src:
                data=src.read(32*1024*1024)
            if hashlib.sha256(data).hexdigest()!=meta['sha256']:
                raise ValueError('Unverified download '+stem)
            with path.open('xb') as fp:fp.write(data)
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest()!=meta['sha256']:
            raise ValueError('Missing or edited file '+str(path))
        print('Verified',stem,meta['license'])

if __name__=='__main__':main()
