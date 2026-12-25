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
        print(name, f[:9], f[19:], cue)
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
            assert time.monotonic()-start<13.,('blocked',x,f)
        await settle()
    try:
        await step()
        await step(r=1)
        await settle()
        await step(128)
        await settle(128,3)
        await settle()
        snap('shaft')
        assert f[27] and abs(f[7]+144.06)<.06,f
        await advance(9.)
        assert f[23]>.95
        snap('cleft')
        await face(-90.)
        await settle()
        snap('runes')
        await face(0.)
        await advance(17.)
        snap('opening')
        await advance(25.)
        await settle(count=30)
        snap('dark')
        await advance(31.)
        await settle(count=24)
        snap('gate')
        assert f[30]>.8 and f[29]<0 and f[28]==0.
        await settle(32,8)
        assert '水压' in cue and f[29]<0.,f
        for level in (1,2):
            await step(e=1)
            deadline=time.monotonic()+4
            while abs(f[28]-level)>.01:
                await step()
                assert time.monotonic()<deadline,f
        snap('level')
        deadline=time.monotonic()+6.
        while f[29]<0.:
            await step(32)
            assert time.monotonic()<deadline,f
        for name,at in [('wave',3.2),('city',9.1)]:
            while f[29]<at:
                await step()
                assert time.monotonic()<deadline+17,f
            snap(name)
        await settle(17,28)
        assert f[5]<33.21 and abs(f[7]+144.06)<.06,f
        await step(128)
        await settle()
        assert not f[27] and abs(f[5]+25.)<.2 and abs(f[3]+14.036)<.1
        await step(r=1)
        await settle()
        assert f[29]==-1 and not f[27] and f[28]==0.
        print('PASS: deep lift, lettering, overlook, false latch, lock, lights, edge, return, reset')
    finally:
        ws.close()
ioloop.IOLoop.current().run_sync(inspect)
