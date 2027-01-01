"""Exercise the optional survey route using real keys on an isolated stream."""
import json, os, struct, time, math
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
        assert len(f)>=25,fields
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
    try:
        await step()
        await step(r=1)
        await settle()
        snap('flat')
        await step(x=163,y=-68)
        await settle()
        deadline=time.monotonic()+7
        while f[5]<-13 and time.monotonic()<deadline:await step(17)
        await settle()
        snap('boards')
        assert '铜边' in cue
        yaw,pitch=f[3:5]
        await step(e=1)
        frozen=False; hauled=False
        deadline=time.monotonic()+8
        while time.monotonic()<deadline and f[20]!=2:
            await step()
            if f[20]==1 and .35<f[24]<.52 and not frozen:
                snap('mantle')
                # Input is asynchronous: a pair of pictures can already be on
                # the socket, with another readback on the GPU. Drain first.
                pause_start=time.monotonic()
                began=f[24]
                for _ in range(8):await step(active=0)
                assert f[20]==1 and began<=f[24]<=began+.12,(began,f)
                pos=f[5:8]+[f[24]]
                await gen.sleep(.43)
                for _ in range(6):
                    await step(active=0)
                    assert f[5:8]+[f[24]]==pos,(f,pos)
                print('Frozen for 430ms plus six frames at',pos,'request at',began)
                # Identical paused pictures are throttled to one per second.
                deadline+=time.monotonic()-pause_start
                frozen=True
            if f[20]==1 and f[24]>.76 and not hauled:
                snap('over');hauled=True
        await settle()
        snap('bow')
        assert frozen and hauled and f[20]==2 and abs(f[7]-3.1415)<.01,f
        await settle(64)
        snap('lens')
        assert f[19]==12 and f[21]==0 and abs(f[2]-3.85)<.005
        await step(64,x=-77,y=-86)
        await settle(64,34)
        snap('fix')
        assert f[21]==1 and f[22]==1 and '记录' in cue
        await settle()
        assert f[19]==78 and f[3:5]==[yaw,pitch],f
        await step(e=1)
        deadline=time.monotonic()+5.
        while f[20]!=0 and time.monotonic()<deadline:await step()
        await settle()
        snap('down')
        assert f[7]<1. and f[21]==1 and f[20]==0
        await step(x=-round(f[3]/.155))
        await settle()
        await go(-12.4,6)
        await go(24.6,6)
        await go(24.6,0)
        assert '钟绳' in cue,(f,cue)
        await step(e=1)
        await settle(32)
        while f[11]>=0 and f[11]<9.5:await step(32)
        snap('glint')
        assert '船徽亮' in cue
        await settle()
        await step(x=-round(f[3]/.155),y=-500)
        for _ in range(5):
            ws.write_message(json.dumps([1,0,0,0,0,0,1]))
            await step()
        await settle()
        assert abs(f[3])<.2 and abs(f[4])<.2,f
        for x,y in [(48.,0.),(48.,37.),(62.,37.),(62.,31.),(70.,31.)]:
            await go(x,y)
        await go(70.,26.56,.29)
        snap('approach')
        await go(79.3,26.56,.45,True)
        snap('reveal')
        assert f[23]==0.
        await go(79.3,31.)
        await go(91.6,31.)
        assert '船坞的钟' in cue,(f,cue)
        await step(r=1)
        await settle()
        assert f[20:24]==[0.]*4 and f[19]==86.
        print('PASS: bow, freeze, manual optics, register, return, ferry, side passage, dock and reset')
    finally:
        ws.close()
ioloop.IOLoop.current().run_sync(inspect)
