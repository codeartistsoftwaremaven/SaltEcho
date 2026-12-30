"""Keyboard input across the actual stream. Run only with an idle server."""
import json, time, struct, os
from pathlib import Path
from tornado import websocket as ws, httpclient as http, ioloop, gen
async def check():
    output=Path(__file__).resolve().parent.parent/'Saved'/'Stream'
    output.mkdir(exist_ok=True,parents=True)
    origin='http://127.0.0.1:'+str(int(os.environ.get('SALT_ECHO_PORT','17954')))
    c=await ws.websocket_connect(http.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    def move(key=0,e=0,r=0,x=0,y=0,center=0):
        c.write_message(json.dumps([1,key,x,y,e,r,center]))
    frames=0
    start=time.monotonic()
    shown=0
    cue=''
    async def read(still=None):
        nonlocal frames,cue
        packet=await gen.with_timeout(ioloop.IOLoop.current().time()+4,c.read_message())
        assert isinstance(packet,bytes),str(packet)
        n=struct.unpack('<H',packet[:2])[0]
        fields,cue=packet[2:2+n].decode('utf8').split('|')
        f=list(map(float,fields.split()))
        jpg=packet[2+n:]
        assert jpg[:2]==b'\xff\xd8'
        if still:(output/(still+'.jpg')).write_bytes(jpg)
        frames+=1
        c.write_message('ack')
        if frames%16==1 or still:print(frames,tuple(f[5:8]),tuple(f[11:13]),cue,still)
        return f
    try:
        f=await read('start')
        move(r=1)
        await gen.sleep(.26)
        if len(f)>=40:
            # Solve the trial, return to the salt flat, and play through the
            # first chapter without resetting. The lift must still be dark.
            async def light():
                move(128)
                move()
                for _ in range(9):move();await read()
                v=await read()
                assert v[27] and v[33] and v[29]<0.,v
                limit=time.monotonic()+18
                while v[5]<30.4:
                    move(1);v=await read()
                    assert time.monotonic()<limit,v
                for _ in range(6):move();v=await read()
                move(e=1);move(e=1);move()
                limit=time.monotonic()+6
                while v[29]<0.:
                    move(32);v=await read()
                    assert time.monotonic()<limit and '水压' not in cue,v
                move(128);move()
                for _ in range(8):move();v=await read()
                assert v[27]==0 and v[29]<0 and v[5]<-24.,v
                print('PASS: trial solved before chapter, no reset')
            await light()
        record=False
        noted=False
        deadline=time.monotonic()+22
        offset=None
        while time.monotonic()<deadline:
            move(17)
            f=await read()
            if f[5]<-22:offset=[f[i]-f[i+5] for i in range(3)]
            if -21<f[5]<15:
                assert offset and max(abs(f[i]-f[i+5]-offset[i]) for i in range(3))<.005,('arm drift',f)
                assert abs(f[3]+14.036)<.01 and abs(f[4]-5.)<.01,('walk rotation',f)
            if not record and '观察搬运' in cue:
                record=True
                move(17,e=1)
            if '五槽' in cue:noted=True
            if f[5]>23.9:break
        assert record and noted, 'missed relief on direct approach'
        move()
        await gen.sleep(.27)
        f=await read('bell')
        print('walk fps',round(frames/(time.monotonic()-start),2))
        assert abs(f[5]-27)<3.8 and abs(f[6])<1.5
        # No key or automatic camera adjustment may alter the view while
        # walking across the old zoom zone. The collision arm remains live.
        assert abs(f[3]+14.036)<.01 and abs(f[4]-5.)<.01,('walk drift',f)
        rest=f[3:5]
        move(e=1)
        deadline=time.monotonic()+28
        ticks=0
        while time.monotonic()<deadline:
            move()
            f=await read()
            assert f[3:5]==rest,('idle or bell takeover',f)
            ticks+=1
            if f[11]>=18:break
        assert f[11]>=18,('voyage never finished',f)
        print('MANUAL: entire unassisted voyage, fixed yaw/pitch',rest,ticks)
        # F is a hold, not a toggle. Releasing it freezes the view even
        # before the turn. A later explicit hold can pick up the same ferry.
        move(32,e=1)
        deadline=time.monotonic()+10
        while time.monotonic()<deadline:
            move(32)
            f=await read()
            if 2.6<f[11]<8:break
        assert 2.6<f[11]<8 and f[4]>20,('no follow on F',f)
        await read('boat')
        for _ in range(5):move();f=await read()
        frozen=f[3:5]
        deadline=time.monotonic()+6
        while time.monotonic()<deadline and f[11]<4.5:
            move()
            f=await read()
            assert f[3:5]==frozen,('F release drift',f)
        assert 4.5<=f[11]<5.8
        print('RELEASE: held steady through 4.31 seconds',frozen)
        move(32,x=2,y=-2)
        deadline=time.monotonic()+12
        while time.monotonic()<deadline:
            move(32)
            f=await read()
            if f[11]>=7.90:break
        f=await read('bend')
        assert 16<f[3]<52 and 5<f[4]<26 and f[11]<8.75,('missed the turn',f)
        print('BEND: jitter ignored and turn framed',f[3:5],f[11])
        move(32,x=360,y=-24)
        for _ in range(4):move();f=await read()
        assert f[3]>55,('did not hand off',f)
        move(x=round(-f[3]/.155),center=1)
        for _ in range(5):move();f=await read()
        assert abs(f[3])<.2 and abs(f[4])<.2,('camera level',f)
        # Walk under the bell, then reproduce the old through-bell camera pose.
        for target,axis in [(0.,6),(30.,5)]:
            deadline=time.monotonic()+8
            while time.monotonic()<deadline:
                delta=target-f[axis]
                if abs(delta)<.17:break
                move((8 if delta>0 else 4) if axis==6 else (1 if delta>0 else 2))
                f=await read()
                # Settle small steering corrections before reversing direction.
                if abs(delta)<.65:
                    for _ in range(9):move();f=await read()
            for _ in range(9):move();f=await read()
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
        gauge=False
        for x,y in [(48,0),(48,-12.6),(63,-12.6),(48,-12.6),(48,0),
                    (48,37),(62,37),(62,31),(92,31)]:
            deadline=time.monotonic()+18
            while time.monotonic()<deadline:
                a=x-f[5];b=y-f[6]
                if max(abs(a),abs(b))<.83:break
                key=(1 if a>0 else 2) if abs(a)>abs(b) else (8 if b>0 else 4)
                move(key+(16 if max(abs(a),abs(b))>2.65 else 0))
                f=await read()
                if not gauge and '辨认水位标' in cue:
                    move(key,e=1)
                if '和铜片上' in cue:gauge=True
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
        # Position the boom directly under the clapper before ringing the
        # inner bell. A straight vertical lift would pass through the bronze.
        deadline=time.monotonic()+4
        while f[5]>90.82 and time.monotonic()<deadline:
            move(2)
            f=await read()
        for _ in range(6):
            move()
            f=await read()
        # A delayed stop can leave the camera below the bell but the
        # player's capsule just outside its 3.8 m interaction radius.
        for _ in range(5):
            if f[5]>=90.46: break
            move(1)
            f=await read()
            for _ in range(6):
                move()
                f=await read()
        assert (f[5]-94)**2+(f[6]-31)**2<=3.8**2,('cannot reach bell',f)
        back=round((180-f[3])/.155)
        move(x=back)
        for _ in range(5):
            move()
            f=await read()
        assert (f[0]-94)**2+(f[1]-31)**2<.85**2 and f[2]<2.1,('back-facing setup', f)
        print('BENEATH: back to bell',f[:5])
        move(e=1)
        assert gauge,'missing second note'
        start_a=None
        marks=set()
        rise_samples=0
        deadline=time.monotonic()+36
        while time.monotonic()<deadline:
            move()
            f=await read()
            now=time.monotonic()
            t=f[12]
            if f[17]==1 and not shown:
                assert t==1.60 and '第一声' in cue,('ran past first reply',f,cue)
                if start_a is None:start_a=now
                if now-start_a<1.1:continue
                start_b=now
                shown=1
                c.write_message('shown %d 1'%f[15])
                # A second decoded frame can still show the first reply.
                c.write_message('shown %d 1'%f[15])
            if f[17]==2 and shown==1:
                assert t==2.45 and '第二声' in cue and now-start_b>.77,(f,cue,now-start_b)
                print('STALL: first frame held for 1.1 s; second after ACK',now-start_b)
                shown=2
                c.write_message('shown %d 2'%f[15])
            if 3.67<t<4.04 and 'slot' not in marks:
                assert '货架' in cue and not f[18],(f,cue)
                marks.add('slot')
                await read('slot')
                # Reproduce a resume on an already acknowledged second reply.
                # A late acknowledgement can also arrive while paused or after reset.
                c.write_message('[0,0,0,0,0,0]')
                c.write_message('shown %d 2'%f[15])
                await gen.sleep(.28)
                move()
                c.write_message('shown %d 2'%f[15])
                c.write_message('shown %d 1'%(f[15]-1))
                for _ in range(6):
                    move()
                    resumed=await read()
                assert resumed[12]>t and resumed[15]==f[15] and resumed[17]==2,resumed
                print('RESUME: second reply, duplicate and stale confirmations',t,resumed[12])
            if 4.04<t<6.60:
                rise_samples+=1
                assert not (abs(f[0]-94)<1. and abs(f[1]-31)<2.45 and 2.06<f[2]<4.68),('bell hit',f)
                move(x=2 if rise_samples%2 else -2)
                if 4.39<t<4.58 and 'lift' not in marks:
                    await read('lift')
                    marks.add('lift')
            if 9.10<t<9.60 and 'dock-end' not in marks:
                marks.add('dock-end')
                await read('dock-end')
            if t>7.1:
                assert f[4]<-85 and f[18]==1 and abs(f[0]-98.35)<.02,('missed chart',f)
            if '第五艘船' in cue and 'question' not in marks:
                marks.add('question')
                await read('chart')
            assert '第一章' not in cue and '本章完' not in cue,cue
            if '地表测绘完成' in cue:break
        print('CRANE:',rise_samples,'samples with two-unit pointer jitter')
        assert rise_samples>=12 and shown==2 and len(marks)==4 and '升降台' in cue,(marks,cue)
        # Leave the chart open past the old credit cutoff. F is actionable
        # from the overhead shot. E should not be offered until it closes.
        wait_until=60. if os.environ.get('SALT_ECHO_HOLD_CHART')=='1' else 21.
        deadline=time.monotonic()+wait_until+15.
        while f[12]<wait_until:
            move()
            f=await read()
            assert f[18]==1 and '升降台' in cue and '第一章' not in cue,(f,cue)
            if f[12]>20.65:assert 'F' in cue and '收起沙盘' in cue,cue
            assert time.monotonic()<deadline,f
        print('PASS: still overhead',f[12],cue)
        move(x=100-back,y=22)
        for _ in range(6):move();f=await read()
        assert not f[18] and 13<f[3]<18 and 0<f[4]<4,('manual return',f)
        move(32)
        for _ in range(5):move(32);f=await read()
        deadline=time.monotonic()+5
        while f[18]<1 and time.monotonic()<deadline:
            move()
            f=await read()
        assert f[18]==1 and f[4]<-85,('reopen',f)
        move(32)
        deadline=time.monotonic()+5.
        while f[18] and time.monotonic()<deadline:
            move();f=await read()
        assert not f[18] and 'E' in cue and '乘升降台' in cue,('F then E',f,cue)
        move(32)
        for _ in range(6):move(32);f=await read()
        assert f[18]>0,f
        move(1)
        for _ in range(5):move(1);f=await read()
        assert not f[18] and f[4]>-18,('walk exit',f)
        if len(f)>=32:
            deadline=time.monotonic()+12
            while f[12]<20.85 and time.monotonic()<deadline:
                move();f=await read()
            assert '升降台' in cue and f[27]==0,(cue,f)
            # The 60 s hold makes the walking exit immediately eligible
            # for lift use. Sample the departure *after* key-up and braking.
            for _ in range(10):
                move();f=await read()
            old=f[5:7]
            print('lift departure',old)
            move(e=1)
            for _ in range(10):move();f=await read()
            assert f[27]==1 and f[7]<-143.,('lift',f)
            if len(f)>=40:
                assert not f[33] and f[29]<0 and f[28]==0 and f[35]==0,f
                limit=time.monotonic()+20
                while f[5]<30.4:
                    move(1);f=await read()
                    assert time.monotonic()<limit,f
                for _ in range(6):move();f=await read()
                move(e=1);move(e=1);move()
                limit=time.monotonic()+7
                while f[29]<0:
                    move(32);f=await read()
                    assert time.monotonic()<limit,f
                move(128);move()
                for _ in range(10):move();f=await read()
                assert not f[27],f
                move(e=1)
                for _ in range(10):move();f=await read()
                assert f[27] and f[29]>=0 and f[28]==2 and not f[33],f
                if len(f)>=45:
                    assert f[29]==0.,f
                    limit=time.monotonic()+21
                    while f[5]<28.:
                        move(1);f=await read()
                        if f[5]<24.9:assert f[29]==0.,f
                        assert time.monotonic()<limit,f
                    assert 0.<f[29]<6.,f
                    print('PASS: interrupted lighting replays in sight of the city')
                print('PASS: trial isolated, chapter puzzle solved, kept on second visit')
                if os.environ.get('SALT_ECHO_FINALE')=='1':
                    from check_quarter import inspect
                    await inspect(berth=True,chapter=c,field=True)
                    print('PASS: surface bells through the inbound signal in one session')
            move(128)
            for _ in range(6):move(128);f=await read()
            for _ in range(6):move();f=await read()
            print('lift return',f[5:7])
            assert not f[27] and max(abs(a-b) for a,b in zip(old,f[5:7]))<.2,(old,f[5:8],f[27])
            print('PASS: surface lift to the cistern and return to bell')
        move(r=1)
        for _ in range(6):move();f=await read()
        assert abs(f[5]+25)<.2 and abs(f[6]-13)<.2 and f[11]==f[12]==-1
        if os.environ.get('SALT_ECHO_FINALE')=='1':
            if os.environ.get('SALT_ECHO_TRIAL')=='1':
                assert not f[52],f
                print('PASS: trial complete, no checkpoints')
                return
            assert f[52],f
            move(512);move()  # key-up can reach the mailbox before a single UE tick
            for _ in range(7):move();f=await read()
            assert f[27] and not f[33] and f[45]==7 and f[36]==1 and 87.<f[5]<90.,f
            assert f[54:59]==[7,1,0,1,1] and f[61],f
            print('PASS: quick L restores ledger, six finds, both reconstructions, manifest and ninth motif')
            move(r=1)
            for _ in range(6):move();f=await read()
        print('PASS: keyboard route, both bells, two replies, chapter end, reset')
    finally:
        move(r=1)
        await gen.sleep(.3)
        c.write_message('[0,0,0,0,0,0]')
        await gen.sleep(.1)
        c.close()
ioloop.IOLoop.current().run_sync(check)
