"""Keyboard input across the actual stream. Run only with an idle server."""
import json, time, struct, os
from pathlib import Path
from tornado import websocket as ws, httpclient as http, ioloop, gen
async def check():
    origin='http://127.0.0.1:'+str(int(os.environ.get('SALT_ECHO_PORT','17954')))
    c=await ws.websocket_connect(http.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    def move(key=0,e=0,r=0,x=0,y=0,center=0):
        c.write_message(json.dumps([1,key,x,y,e,r,center]))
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
        deadline=time.monotonic()+22
        while time.monotonic()<deadline:
            move(17)
            f=await read()
            if f[5]>23.9:break
        move()
        await gen.sleep(.27)
        f=await read('bell')
        print('walk fps',round(frames/(time.monotonic()-start),2))
        assert abs(f[5]-27)<3.8 and abs(f[6])<1.5
        move(e=1)
        deadline=time.monotonic()+10
        while time.monotonic()<deadline:
            move()
            f=await read()
            if f[11]>2.6:break
        assert f[11]>2.6
        await read('boat')
        assert f[4]>20
        # A single sub-threshold packet used to disable the camera.
        move(x=2,y=-2)
        deadline=time.monotonic()+15
        while time.monotonic()<deadline:
            move()
            f=await read()
            if f[11]>=7.90:break
        f=await read('bend')
        assert 16<f[3]<52 and 5<f[4]<26 and f[11]<8.75,('missed the turn',f)
        print('BEND: jitter ignored and turn framed',f[3:5],f[11])
        move(x=360,y=-24)
        for _ in range(4):move();f=await read()
        assert f[3]>55,('did not hand off',f)
        move(x=round(-f[3]/.155),center=1)
        for _ in range(5):move();f=await read()
        assert abs(f[3])<.2 and abs(f[4])<.2,('camera level',f)
        # Walk under the bell, then reproduce the old through-bell camera pose.
        for target,axis in [(0.,6),(30.,5)]:
            deadline=time.monotonic()+6
            while time.monotonic()<deadline:
                delta=target-f[axis]
                if abs(delta)<.20:break
                move((8 if delta>0 else 4) if axis==6 else (1 if delta>0 else 2))
                f=await read()
            for _ in range(4):move();f=await read()
        assert 29.4<f[5]<30.6 and abs(f[6])<.45,('walk under bell',f)
        for _ in range(6):
            move(y=-180)
            f=await read()
        f=await read('guard')
        print('GUARD:',f[:8])
        assert f[4]<-17.6 and f[0]>27.32 and f[5]-f[0]<3.48,('bell not swept',f)
        move(center=1)
        for _ in range(7):move();f=await read()
        assert f[5]-f[0]>3.6,('camera arm did not recover',f)
        # Approach the exposed pillar at walking height, then keep pushing
        # forward. Crossing its carved face used to hide the whole viewport.
        for x,y in [(48,0),(48,-12.6),(63,-12.6),(48,-12.6),(48,0),
                    (48,37),(62,37),(62,31),(92,31)]:
            deadline=time.monotonic()+18
            while time.monotonic()<deadline:
                a=x-f[5];b=y-f[6]
                if max(abs(a),abs(b))<.83:break
                key=(1 if a>0 else 2) if abs(a)>abs(b) else (8 if b>0 else 4)
                move(key+(16 if max(abs(a),abs(b))>1.8 else 0))
                f=await read()
            else:raise AssertionError(('route',x,y,f))
            for _ in range(3):move();f=await read()
            if x==63:
                for _ in range(24):
                    move(1)
                    f=await read()
                for _ in range(4):
                    move()
                    f=await read()
                f=await read('pillar')
                print('PIER:',f[5:8])
                assert 63.24 < f[5] < 63.61,('pier stop',f)
        f=await read('dock')
        assert abs(f[5]-94)<3.8
        move(e=1)
        cues=set()
        deadline=time.monotonic()+22
        while time.monotonic()<deadline:
            move()
            f=await read()
            if 1.6<=f[12]<2.45:cues.add('one')
            if 2.45<=f[12]<4.45:cues.add('two')
            if f[12]>8.4:break
        assert len(cues)==2 and f[12]>8.3
        move(r=1)
        for _ in range(6):move();f=await read()
        assert abs(f[5]+25)<.2 and abs(f[6]-13)<.2 and f[11]==f[12]==-1
        print('PASS: keyboard route, both bells, two replies, chapter end, reset')
    finally:
        move(r=1)
        await gen.sleep(.3)
        c.write_message('[0,0,0,0,0,0]')
        await gen.sleep(.1)
        c.close()
ioloop.IOLoop.current().run_sync(check)
