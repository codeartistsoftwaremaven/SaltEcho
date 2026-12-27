"""Read one native stream packet without taking over the game. Requires Pillow."""
import io
import os
import time
from pathlib import Path
from PIL import Image

def inspect_view(path,now):
    with path.open('rb') as stream:
        if now-os.fstat(stream.fileno()).st_mtime>2:
            raise ValueError('No fresh viewport frame')
        header,caption,jpeg=stream.read().split(b'\n',2)
    state=list(map(float,header.split()))
    if len(state) not in (19,25,27,32,40,45,53,54,61,62):
        raise ValueError('Expected 19, 25, 27, 32, 40, 45, 53, 54, 61 or 62 fields in stream metadata')
    with Image.open(io.BytesIO(jpeg)) as im:
        im.load()
        if im.format!='JPEG' or im.size!=((1920,1080) if os.getenv('SALT_CAPTURE_HD')=='1' else (1280,720)):
            raise ValueError('Unexpected JPEG dimensions')
        # A uniform frame may indicate a missing render target.
        if all(a==b for a,b in im.getextrema()):
            raise ValueError('Empty viewport')
    return caption.decode('utf8'),len(jpeg)

if __name__=='__main__':
    path=Path(__file__).resolve().parent.parent/'Saved'/'Stream'/'view'
    caption,size=inspect_view(path,time.time())
    print('PASS: fresh viewport JPEG,',size,'bytes, caption:',caption)
