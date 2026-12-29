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
        if os.getenv('LIN_UPPER_QUAY'):
            # From the real spawn. All walking and turns go over the player socket.
            async def go(axis,goal,run=False):
                for _ in range(4):
                    sign=1 if goal>f[axis] else -1
                    if abs(f[axis]-goal)<.26:return
                    await aim((0 if sign==1 else 180) if axis==5 else sign*90,-6)
                    if run and sign*(goal-f[axis])>4:
                        await walk(17,lambda:sign*(goal-f[axis])<3.2,35)
                    await walk(1,lambda:sign*(goal-f[axis])<.27,35)
                    await hold(n=8)
                assert abs(f[axis]-goal)<.44,(goal,f[:9])
            await go(6,-28.97,True)
            await go(5,-11.,True)
            await aim(0,12);await step(still='foot')
            await go(5,5.)
            await aim(0,10);await step(still='rise')
            await go(5,15.4)
            await aim(-26,4);await step(still='landing')
            assert abs(f[7]-10.49)<.09,f[:9]
            for x,name in ((18.75,'tally'),(24.25,'bowl')):
                await go(5,x)
                await aim(-90,0);await step(still=name+'door')
                await go(6,-32.9)
                await aim(-90,-12)
                await step(still=name)
                await aim(-90,3 if name=='tally' else -33)
                angles=f[3:5]
                await hold(64,8)
                await step(k=64,still=name+'detail')
                assert abs(f[2]-f[7]-.70)<.03 and abs(f[1]-f[6])<.03,f[:9]
                await hold()
                assert abs(f[1]-f[6])>.3 and max(abs(m-n) for m,n in zip(angles,f[3:5]))<.25,f[:9]
                assert abs(f[7]-10.49)<.09 and f[6]<-32.5,f[:9]
                await go(6,-29.15)
            await go(5,31.35)
            await aim(41,-7);await step(still='overlook')
            await go(5,15.6)
            await aim(180,-15);await step(still='down')
            await go(5,-9.2)
            await hold(n=10)
            await step(still='returned')
            assert f[7]<1.1 and f[5]<-8.5,f[:9]
            print('PASS: walked up, entered both rooms and returned to the salt')
            return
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
