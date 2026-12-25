"""Visit the cistern in a disposable, idle UE5 stream."""
import json, os, struct, time
from pathlib import Path
from tornado import websocket, httpclient, ioloop, gen

async def inspect():
    out=Path(__file__).resolve().parent.parent/'Saved'/'Stream'
    origin='http://127.0.0.1:'+str(int(os.environ['SALT_ECHO_PORT']))
    ws=await websocket.websocket_connect(httpclient.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    f=[]; cue=''; picture=b''
    async def step(k=0,e=0,r=0,x=0,y=0,active=1):
        nonlocal f,cue,picture
        ws.write_message(json.dumps([active,k,x,y,e,r]))
        packet=await gen.with_timeout(ioloop.IOLoop.current().time()+4,ws.read_message())
        assert isinstance(packet,bytes),str(packet)
        n=struct.unpack('<H',packet[:2])[0]
        fields,cue=packet[2:n+2].decode().split('|')
        f=list(map(float,fields.split()))
        assert len(f)>=32,fields
        picture=packet[n+2:]
        ws.write_message('ack')
    def snap(name):
        (out/(name+'.jpg')).write_bytes(picture)
        print(name, f[5:8],f[27:30],f[32:],cue)
    async def settle(k=0,count=7):
        for _ in range(count):await step(k)
    async def face(angle):
        for attempt in range(3):
            error=(angle-f[3]+180)%360-180
            if abs(error)<.15:return
            await step(x=round(error/.155))
            await settle(count=5)
        assert abs((angle-f[3]+180)%360-180)<.24,f
    async def advance(x):
        start=time.monotonic()
        while f[5]<x:
            await step(1)
            assert time.monotonic()-start<20.,('blocked',x,f)
        await settle()
    def rapid(events):
        for edge in events:
            ws.write_message(json.dumps([1,128 if edge=='V' else 0,0,0,int(edge=='E'),0]))
            ws.write_message('[1,0,0,0,0,0]')
    async def walk(x,y,eps=.43):
        deadline=time.monotonic()+max(abs(x-f[5]),abs(y-f[6]))*1.15+6.
        while True:
            a=x-f[5];b=y-f[6]
            if max(abs(a),abs(b))<eps:break
            mask=(1 if a>0 else 2) if abs(a)>abs(b) else (8 if b>0 else 4)
            await step(mask)
            assert time.monotonic()<deadline,('blocked',x,y,f,cue)
        await settle()
    try:
        await step()
        await step(r=1)
        await settle()
        rapid('VVV')
        await settle(count=14)
        assert f[27] and f[33] and f[32]==3,f
        await advance(9.)
        await settle(count=20)
        assert not f[34] and '三道' not in cue
        await face(-90.)
        for _ in range(2):await step(y=-100)
        await settle(count=29)
        snap('lettering')
        assert f[34] and '三道' in cue
        await face(0.)
        for _ in range(2):await step(y=100)
        await advance(31.)
        await settle(count=29)
        await face(179.)
        snap('rear')
        await face(0.)
        rapid('EEEEEE')
        await settle(count=10)
        assert f[38]==2 and f[32]==9,(f,cue)
        deadline=time.monotonic()+5.
        while f[29]<0.:
            await step(32)
            assert '水压' not in cue and time.monotonic()<deadline,(f,cue)
        while f[29]<9.:
            await step()
            assert time.monotonic()<deadline+15
        snap('basin')
        await walk(31.,3.64,.24)
        await step(y=-98)
        await settle()
        snap('stair')
        await walk(44.,3.65)
        snap('steps')
        await step(y=98)
        await walk(53.47,3.65)
        snap('reach')
        await step(e=1)
        await settle(count=7)
        assert f[37]>=0.,f
        while .1<f[37]<.58:await step()
        snap('pull')
        await settle(count=47)
        assert f[5]>55. and f[7]>-154.,f
        await step(e=1)
        await settle(count=62)
        assert f[5]<54 and f[7]<-154.6,f
        await step(e=1)
        await settle(count=62)
        await walk(62.,3.65)
        snap('canal')
        await walk(69.,3.65)
        snap('house')
        assert -154.55<f[7]<-154.,f
        await face(-87.)
        snap('shelf')
        await face(0.)
        await walk(80.,3.65)
        snap('archive')
        await face(-72.)
        await step(y=-119)
        await settle()
        snap('copper')
        await step(e=1);await settle()
        assert f[35]==1 and '六千' in cue,(f,cue)
        await step(e=1);await settle()
        snap('ledger')
        assert f[35]==2 and '明天' in cue and not f[39],(f,cue)
        await face(0.)
        await step(y=119)
        await walk(83.57,4.04,.19)
        snap('seal')
        await step(e=1)
        await settle(count=23)
        snap('opening')
        deadline=time.monotonic()+5
        while f[36]<1:
            await step()
            assert time.monotonic()<deadline,(f,cue)
        await walk(93.6,3.65)
        snap('tomorrow')
        assert '明天' in cue and f[39],(f,cue)
        rapid('V')
        await settle()
        assert not f[27] and abs(f[5]+25)<.2,f
        rapid('V')
        await settle()
        assert f[27] and f[33] and not f[39] and f[29]<0 and f[35]==0 and f[38]==0
        print('PASS: V/E bursts, rune, rear, stair, mantle both ways, flood, ledger, gate, berth, preview isolation')
    finally:
        await step(r=1)
        await settle()
        ws.close()
ioloop.IOLoop.current().run_sync(inspect)
