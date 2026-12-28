"""Record the art pass on an idle disposable packaged instance only. Resets progress."""
import os,time,struct,json,math
from pathlib import Path
from tornado import websocket,httpclient,ioloop,gen

async def sample():
    origin='http://127.0.0.1:'+str(int(os.environ['SALT_ECHO_PORT']))
    ws=await websocket.websocket_connect(httpclient.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    out=Path(__file__).resolve().parents[1]/'Saved/Stream'
    film=out/'motion'
    film.mkdir(exist_ok=True)
    record=False;times=[];f=None
    async def step(k=0,x=0,y=0,r=0,e=0,still=None):
        nonlocal f
        ws.write_message(json.dumps([1,k,x,y,e,r]))
        data=await gen.with_timeout(ioloop.IOLoop.current().time()+6,ws.read_message())
        assert isinstance(data,bytes),data
        n=struct.unpack('<H',data[:2])[0]
        f=list(map(float,data[2:2+n].split(b'|')[0].split()))
        ws.write_message('ack')
        pic=data[n+2:]
        if record:
            name='%05d.jpg'%len(times)
            (film/name).write_bytes(pic)
            times.append((name,time.monotonic(),k))
        if still:
            print(still,f[:9],f[19],flush=True)
            (out/(still+'.jpg')).write_bytes(pic)
    async def walk(k,cond,limit=20):
        t=time.monotonic()
        while not cond():
            await step(k)
            assert time.monotonic()-t<limit,(k,f)
    async def hold(k=0,n=8):
        for _ in range(n):await step(k)
    async def aim(yaw,pitch):
        for _ in range(20):
            a=round(((yaw-f[3]+180)%360-180)/.155)
            b=round((pitch-f[4])/.145)
            if a==0 and b==0:break
            await step(x=a,y=b)
            await hold(n=5)
    async def reset():
        await step(r=1)
        await hold(n=18)
    try:
        await reset()
        await step(still='arrival')
        if os.getenv('LIN_WALL'):
            for yaw in range(170,191):
                await aim(yaw,0)
                await hold(n=4)
                await step(still='wall%d'%yaw)
            return
        if os.getenv('LIN_TURNTABLE'):
            for a,label in [(-47,'hand'),(-145,'portrait'),(-90,'left'),(0,'back'),(45,'rear45'),(90,'side'),(135,'threequarter'),(179.9,'face')]:
                await aim(a+f[8],0)
                await hold(n=8)
                await step(still=label)
                if label=='side':
                    await hold(64,n=26)
                    await step(64,still='lens')
                    await hold(n=17)
            return
        if os.getenv('LIN_MOVIE'):
            record=True
            await hold(n=12);await hold(1,29)
            for _ in range(14):await step(1,x=18)
            await hold(17,27);await hold(n=17)
            await hold(64,26);await hold(n=22)
            record=False
            (film/'timing.json').write_text(json.dumps(times))
            await reset()
        if os.getenv('LIN_PLATES'):
            for p,label in [(16,'bollard'),(21,'gate'),(24,'screen')]:
                for _ in range(12):
                    await step(y=2*min(26,round((p-f[4])/.145)))
                    await hold(n=5)
                    if (p==16 and abs(f[5]-14.)<.02) or (p>16 and abs(f[5]-24.4122)<.01 and f[4]<6 and abs(f[3]-(23 if p==24 else 0))<.2):break
                else:raise RuntimeError((label,f[:9]))
                await hold(n=24)
                await step(still=label)
            return
        await walk(17,lambda:f[5]>4.15)
        await hold();await aim(0,1.1)
        await walk(20,lambda:f[6]<-14.65)
        await hold();await hold(1,8);await hold(n=15)
        await step(still='bollard')
        await reset()
        await walk(17,lambda:f[5]>23.6)
        await hold(n=17);await aim(0,5)
        await step(still='gate')
        await aim(23,5)
        await step(still='screen')
        print('PASS: A B C')
    finally:
        await step(r=1)
        ws.write_message('[0,0,0,0,0,0]')
        ws.close()
ioloop.IOLoop.current().run_sync(sample)
