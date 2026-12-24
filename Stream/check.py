"""Keyboard input across the actual stream. Run only with an idle server."""
import json, time, struct
from pathlib import Path
from tornado import websocket as ws, httpclient as http, ioloop, gen
async def check():
    origin='http://127.0.0.1:17954'
    c=await ws.websocket_connect(http.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    def move(key=0,e=0,r=0,x=0,y=0):
        c.write_message(json.dumps([1,key,x,y,e,r]))
    frames=0
    start=time.monotonic()
    async def read(still=None):
        nonlocal frames
        packet=await gen.with_timeout(ioloop.IOLoop.current().time()+4,c.read_message())
        assert isinstance(packet,bytes),str(packet)
        n=struct.unpack('<H',packet[:2])[0]
        fields,cue=packet[2:2+n].decode('utf8').split('|')
        f=list(map(float,fields.split()))
        jpg=packet[2+n:]
        assert jpg[:2]==b'\xff\xd8'
        if still:(Path(__file__).resolve().parent.parent/'Saved'/'Stream'/(still+'.jpg')).write_bytes(jpg)
        frames+=1
        c.write_message('ack')
        if frames%16==1 or still:print(frames,tuple(f[5:8]),tuple(f[11:13]),cue,still)
        return f
    try:
        f=await read('start')
        move(r=1)
        await gen.sleep(.26)
        for i in range(160):
            move(17)
            f=await read()
            if f[5]>23.9:break
        move()
        await gen.sleep(.27)
        f=await read('bell')
        print('walk fps',round(frames/(time.monotonic()-start),2))
        assert abs(f[5]-27)<3.8 and abs(f[6])<1.5
        move(e=1)
        for i in range(100):
            move()
            f=await read()
            if f[11]>2.6:break
        assert f[11]>2.6
        await read('boat')
        assert f[4]>20
        move(x=360,y=-140)
        await gen.sleep(.25)
        f=await read()
        f=await read('look')
        assert f[3]>45
        # Follow the ferry's bend with keyboard input, without a teleport.
        move(x=round(-f[3]/.155),y=round((4-f[4])/.145))
        for _ in range(4):move();f=await read()
        for x,y in [(48,0),(48,37),(62,37),(62,31),(92,31)]:
            for i in range(180):
                a=x-f[5];b=y-f[6]
                if max(abs(a),abs(b))<.83:break
                key=(1 if a>0 else 2) if abs(a)>abs(b) else (8 if b>0 else 4)
                move(key+(16 if max(abs(a),abs(b))>1.8 else 0))
                f=await read()
            else:raise AssertionError(('route',x,y,f))
            for _ in range(3):move();f=await read()
        f=await read('dock')
        assert abs(f[5]-94)<3.8
        move(e=1)
        cues=set()
        for i in range(285):
            move()
            f=await read()
            if 1.6<=f[12]<2.45:cues.add('one')
            if 2.45<=f[12]<4.45:cues.add('two')
            if f[12]>8.4:break
        assert len(cues)==2 and f[12]>8.3
        move(r=1)
        for _ in range(6):move();f=await read()
        assert abs(f[5]-5.3)<.2 and f[11]==f[12]==-1
        print('PASS: keyboard route, both bells, two replies, chapter end, reset')
    finally:
        move(r=1)
        await gen.sleep(.3)
        c.write_message('[0,0,0,0,0,0]')
        await gen.sleep(.1)
        c.close()
ioloop.IOLoop.current().run_sync(check)
