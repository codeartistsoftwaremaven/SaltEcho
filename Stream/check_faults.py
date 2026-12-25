"""Keyboard regression in a disposable instance for the bow and the lock wall."""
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
    async def go(x,y,margin=.5,side=False):
        deadline=time.monotonic()+13
        seen=False
        while time.monotonic()<deadline:
            a=x-f[5]; b=y-f[6]
            if max(abs(a),abs(b))<margin:break
            key=(1 if a>0 else 2) if abs(a)>abs(b) else (8 if b>0 else 4)
            await step(key+(16 if max(abs(a),abs(b))>2. else 0))
            if side and 73.<f[5]<75. and f[23]>.95 and not seen:
                snap('split'); seen=True
        else:raise AssertionError(('blocked',x,y,f))
        await settle()
        if side:assert seen,('side',f)
    async def face(angle):
        for attempt in range(3):
            error=(angle-f[3]+180)%360-180
            if abs(error)<.15:return
            await step(x=round(error/.155))
            await settle(count=5)
        assert abs((angle-f[3]+180)%360-180)<.24,f
    async def reset():
        await step(r=1);await settle()
        await face(0)
        for _ in range(3):
            ws.write_message(json.dumps([1,0,0,0,0,0,1]))
            await step()
        await settle()
    async def refine(axis,target,epsilon):
        for _ in range(20):
            diff=target-f[axis]
            if abs(diff)<epsilon:return
            k=(1 if diff>0 else 2) if axis==5 else (8 if diff>0 else 4)
            await step(k)
            if abs(diff)>.13:await step(k)
            await settle(count=5)
        assert abs(target-f[axis])<epsilon,('refine',target,f)
    try:
        await step()
        await reset()
        await go(-14.,13.,.42)
        await refine(5,-14.06,.066)
        await go(f[5],16.7,.31)
        await refine(6,16.83,.062)
        snap('corner')
        assert '铜边' in cue and f[6]>16.61
        await step(e=1)
        for _ in range(185):
            await step()
            if f[20]==2:break
        assert f[20]==2,('mount',f)
        for sign in (-1,1):
            for _ in range(24):await step(y=sign*180)
            await settle()
            old=f[4]
            assert abs(old-(-18 if sign<0 else 66))<.17,old
            await settle(64)
            tilt=f[4]
            await step(64,y=sign*92)
            await settle(64)
            assert sign*(f[4]-tilt)>.8,('lens not moving',tilt,f)
            print('Optic free',old,'scope',tilt,'to',f[4])
            if sign==-1:
                await step(64,x=-77);await settle(64,33)
                snap('fixlow')
                assert f[21]==1
            await settle()
            assert f[4]==old and f[19]==78.,f
        await reset()
        for x,y in [(24.,13.),(24.,0.),(48.,0.),(48.,37.),(62.,37.),(62.,31.),(70.,31.)]:
            await go(x,y)
        await go(70.,26.56,.35)
        await refine(6,26.56,.056)
        await go(74.4,26.56,.32)
        await refine(5,74.41,.048)
        await refine(6,26.56,.05)
        snap('ahead')
        assert f[26]==0 and f[25]==1 and '第五格' not in cue
        for n,y in enumerate((26.56,26.73)):
            await refine(6,y,.05)
            await step(x=round((-90-f[3])/.155))
            for _ in range(12):
                if abs(f[3]+90.)<.22 and f[25]==0.:break
                await step()
            snap('plates'+str(n))
            assert f[25]==0. and abs(f[3]+90)<.22,f
            if n==0:assert f[26]==0 and '第五格' not in cue
            await settle(count=39)
            assert f[26]==1 and '第五格' in cue,('no clue',f,cue)
            await face(0.)
            await settle(count=18)
            assert f[25]==1 and '第五格' not in cue
        await reset()
        print('PASS: edge boarding, both pitch limits and both plate views')
    finally:
        ws.close()
ioloop.IOLoop.current().run_sync(inspect)
