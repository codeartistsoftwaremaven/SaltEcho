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
    async def aim(yaw,pitch,k=0):
        for _ in range(20):
            a=round(((yaw-f[3]+180)%360-180)/.155)
            b=round((pitch-f[4])/.145)
            if a==0 and b==0:break
            await step(k=k,x=a,y=b)
            await hold(k=k,n=9)
    async def reset():
        await step(r=1)
        await hold(n=18)
    try:
        await reset()
        await step(still='arrival')
        if os.getenv('LIN_ATLAS'):
            await hold(n=42)
            await step(still='atlas')
            return
        if os.getenv('LIN_HARBOR') or os.getenv('LIN_MOOR'):
            record=os.getenv('LIN_FILM')=='1'
            async def turn(yaw,pitch,n=20):
                a=round(((yaw-f[3]+180)%360-180)/.155)
                b=round((pitch-f[4])/.145)
                for i in range(n):
                    await step(x=round((i+1)*a/n)-round(i*a/n),y=round((i+1)*b/n)-round(i*b/n))
                await hold(n=8)
                await aim(yaw,pitch)
            async def leg(axis,goal,yaw,pitch=3):
                await turn(yaw,pitch)
                sign=1 if goal>f[axis] else -1
                gap=lambda:(goal-f[axis])*sign
                if gap()>9:await walk(17,lambda:gap()<3.2,35)
                if gap()>.46:await walk(1,lambda:gap()<.46,24)
                await hold(n=10)
            if os.getenv('LIN_MOOR'):
                for i,y in enumerate([-36.,-34.6,-33.]):
                    await reset()
                    await leg(6,y,-90)
                    await leg(5,-9.3,0)
                    await hold(k=1,n=34)
                    await hold(n=10)
                    await turn(180,0)
                    await step(still='plinth%d'%i)
                    assert -9.01<f[5]<-8.79 and abs(f[6]-y)<.66 and f[0]<-8.45,f
                return
            await hold(n=16)
            await turn(170,3,50)
            await step(still='west')
            await turn(-14,5,56)
            await leg(5,-12.68,0,6)
            await leg(6,15.97,90,-4)
            await turn(3,5)
            await step(still='cleat')
            await step(e=1)
            await walk(0,lambda:f[20]==2,8)
            await turn(-18,6,28)
            await step(still='bow')
            before=f[3:5]
            await hold(n=10)
            await hold(k=32,n=28)
            await step(k=32,still='focus')
            assert abs(f[19]-62)<.1,f
            assert abs(f[4]-3.3)<.12 and abs(f[3]+18.96)<.12,f
            if not record:
                home=f[3:5]
                await step(k=32,x=26,y=-15)
                await hold(k=32,n=10)
                assert abs(f[3]-home[0])>1 and abs(f[4]-home[1])>.6,f
            await hold(n=16)
            assert abs(f[19]-78)<.1 and max(abs(u-v) for u,v in zip(f[3:5],before))<.2,f
            if not record:
                await step(still='free')
                await hold(k=64,n=18)
                await step(k=64,still='scope')
                assert abs(f[19]-12)<.1,f
                await hold(n=17)
                assert abs(f[19]-78)<.1,f
            await turn(6,7,34)
            await step(still='starboard')
            await turn(-17,5,26)
            await step(e=1)
            await walk(0,lambda:f[20]==0,8)
            await leg(5,24.69,-22,4)
            await turn(0,10)
            await step(still='forecourt')
            assert math.hypot(f[5]-27,f[6])<3.7,f[:9]
            await step(e=1)
            until=time.monotonic()+9.3
            while time.monotonic()<until:await step(k=32)
            assert f[11]>5.,f[:14]
            await step(still='turn')
            await leg(6,4.35,90)
            await leg(5,47,0)
            await turn(38,12)
            await step(still='cleft')
            await turn(-155,8,52)
            await step(still='coast')
            await turn(-176,2,20)
            await step(still='return')
            await hold(n=18)
            if record:(film/'timing.json').write_text(json.dumps(times))
            print('PASS bow and echo',len(times))
            return
        if os.getenv('LIN_WALK'):
            # One continuous play, default third-person FOV, no reset, jump
            # or camera override. Each frame is timed on websocket receipt.
            async def pan(yaw,tilt,rate=4.8):
                u,v=f[3:5]
                dy=(yaw-u+180)%360-180
                n=max(8,int(max(abs(dy),abs(tilt-v))/rate))
                last=0
                for i in range(1,n+1):
                    t=i/n
                    ease=t*t*(3-2*t)
                    await step(x=round(dy*ease/.155)-round(dy*last/.155),
                               y=round((tilt-v)*ease/.145)-round((tilt-v)*last/.145))
                    last=ease
                await hold(n=9)
                await aim(yaw,tilt)
            async def leg(axis,target,heading,tilt=4,run=True):
                await pan(heading,tilt)
                direction=1 if f[axis]<target else -1
                ahead=lambda:direction*(target-f[axis])
                if run and ahead()>4:await walk(17,lambda:ahead()<2.4,40)
                if ahead()>.43:await walk(1,lambda:ahead()<.58,20)
                await hold(n=10)
                print('track',round(times[-1][1]-times[0][1],2),f[3:8],flush=True)
            record=True
            await hold(n=14)
            await pan(-6,15,1)
            await leg(6,-28.97,-90,2)
            await leg(5,-8.5,0,10)
            await leg(5,7.8,0,13,False)
            await pan(-1,-17,1.6)
            await hold(n=10)
            await leg(5,18.6,0,9)
            assert f[7]>10.4
            await pan(-76,2)
            await pan(39,8,2.8)
            await hold(n=12)
            await pan(86,-12)
            await pan(153,-3,1.3)
            await hold(n=23)
            await leg(5,-24.9,180,-12)
            assert f[7]<1.2
            await leg(6,12.8,90,2)
            await leg(5,24.65,-14.036,8)
            assert math.hypot(f[5]-27,f[6])<3.7
            await step(e=1)
            await hold(n=12)
            deadline=time.monotonic()+8.4
            while time.monotonic()<deadline:await step(k=32)
            assert f[11]>4.,f[:20]
            record=False
            (film/'timing.json').write_text(json.dumps(times))
            print('PASS continuous',len(times),times[-1][1]-times[0][1],f[:20])
            return
        if os.getenv('LIN_CITY'):
            # Camera marks are in player metres; use the same inputs against
            # both shipping candidates. No free camera or teleport.
            async def frame(label,yaw,tilt):
                await aim(yaw,tilt)
                await hold(n=9)
                await step(still=label)
            await frame('skyline',-7,17)
            await aim(-14.036,5)
            await walk(17,lambda:f[5]>-14.2)
            await hold()
            await frame('wreck',12,2)
            await frame('path',-12,7)
            await aim(-14.036,5)
            await walk(17,lambda:f[5]>23.64)
            await hold(n=14)
            await frame('bell',0,9)
            await frame('gatefront',0,21)
            if os.getenv('LIN_CITY')=='lights':return
            await frame('westward',-53,9)
            await aim(0,4)
            await walk(8,lambda:f[6]>3.91,6)
            await hold()
            await walk(17,lambda:f[5]>49.5,13)
            await hold()
            await frame('under',-10,34)
            await frame('tower',22,31)
            await frame('saltmark',27,12)
            await reset()
            await walk(17,lambda:f[5]>23.6)
            await hold(n=14)
            await step(e=1)
            await hold(n=16)
            await frame('echo',3,22)
            return
        if os.getenv('LIN_UPPER_QUAY') or os.getenv('LIN_STAIRS'):
            # From the real spawn. All walking and turns go over the player socket.
            async def go(axis,goal,run=False):
                for _ in range(7):
                    sign=1 if goal>f[axis] else -1
                    if abs(f[axis]-goal)<.26:return
                    await aim((0 if sign==1 else 180) if axis==5 else sign*90,-6)
                    if run and sign*(goal-f[axis])>4:
                        await walk(17,lambda:sign*(goal-f[axis])<3.2,35)
                    # The asynchronous image can trail input by several ticks.
                    # Coast over the last half metre, then pulse and remeasure.
                    if sign*(goal-f[axis])>.68:
                        await walk(1,lambda:sign*(goal-f[axis])<.54,35)
                    else:
                        await step(1)
                    await hold(n=11)
                assert abs(f[axis]-goal)<.44,(goal,f[:9])
            await go(6,-23.8,True)
            await go(5,-12.7,True)
            await aim(-35,15);await step(still='ring')
            await go(6,-28.97,True)
            await go(5,-11.,True)
            await aim(0,12);await step(still='foot')
            await go(5,5.)
            await aim(0,10);await step(still='rise')
            await go(5,8.6)
            await aim(0,-18)
            await hold(n=9)
            await step(still='planks')
            await go(5,15.4)
            await aim(-26,4);await step(still='landing')
            assert abs(f[7]-10.49)<.09,f[:9]
            for x,name in ((18.75,'tally'),(24.25,'bowl')):
                await go(5,x)
                await aim(-90,0);await step(still=name+'door')
                await go(6,-32.9)
                await aim(-90,-12)
                await step(still=name)
                await aim(-90,3 if name=='tally' else -15)
                if os.getenv('LIN_STAIRS'):
                    await go(6,-29.15)
                    continue
                angles=f[3:5]
                await hold(64,8)
                if name=='bowl':
                    await aim(-90,-33,64)
                    assert abs(f[4]+33)<.22,('short pitch',f[:9])
                await step(k=64,still=name+'detail')
                if name=='bowl':
                    await aim(-90,-45,64)
                    assert -40.01<=f[4]<-39.8,('stop',f[:9])
                    await step(k=64,still='bowlstop')
                    await aim(-90,-33,64)
                    assert abs(f[4]+33)<.22,('reverse',f[:9])
                assert abs(f[2]-f[7]-.70)<.03 and abs(f[1]-f[6])<.03,f[:9]
                await hold()
                assert abs(f[1]-f[6])>.3 and max(abs(m-n) for m,n in zip(angles,f[3:5]))<.25,f[:9]
                assert abs(f[7]-10.49)<.09 and f[6]<-32.5,f[:9]
                if name=='bowl':
                    # Walk to the physical table stop and examine all six rings.
                    await aim(-90,-16)
                    await hold(k=1,n=24)
                    await hold(n=8)
                    assert f[6]<-33.03,('near edge',f[:9])
                    await hold(64,8)
                    await aim(-90,-40,64)
                    await step(k=64,still='bowledge')
                    assert -40.01<=f[4]<-39.8,('near pitch',f[:9])
                    await hold(n=9)
                    assert abs(f[4]+16)<.25,('restore',f[:9])
                await go(6,-29.15)
            await go(5,31.35)
            await aim(-102,4);await step(still='scale')
            await aim(36,10);await step(still='terrace')
            await aim(98,-13);await step(still='lake')
            assert f[1]>-31.65 and abs(f[1]-f[6])>1.6,('lake camera',f[:9])
            await aim(41,-7);await step(still='overlook')
            await aim(146,-4);await hold(n=12)
            await step(still='pan')
            await aim(160,0);await hold(n=12)
            await step(still='sea')
            await aim(-148,16);await hold(n=9)
            await step(still='colonnade')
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
                await hold(n=9)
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
