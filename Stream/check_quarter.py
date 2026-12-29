"""Visit the cistern in a disposable, idle UE5 stream."""
import json, os, struct, time
from pathlib import Path
from tornado import websocket, httpclient, ioloop, gen

async def inspect(berth=False,chapter=None,field=False):
    out=Path(__file__).resolve().parent.parent/'Saved'/'Stream'
    origin='http://127.0.0.1:'+str(int(os.environ['SALT_ECHO_PORT']))
    ws=chapter or await websocket.websocket_connect(httpclient.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    f=[]; cue=''; picture=b''
    profile=bool(os.environ.get('SALT_ECHO_CLIMB_PROFILE'))
    poses=iter((.055,.14,.24,.32,.40,.51,.55,.61,.71,.81,.93))
    next_pose=next(poses)
    film=out/'mantle'
    capture=profile and os.environ.get('SALT_ECHO_CLIMB_MOVIE')=='1'
    frames=[]
    study=out/'squat'
    filming=False
    takes=[]
    if os.getenv('SALT_STUDY_MOVIE'):study.mkdir(exist_ok=True)
    if capture:film.mkdir(exist_ok=True)
    async def step(k=0,e=0,r=0,x=0,y=0,active=1):
        nonlocal f,cue,picture,next_pose
        ws.write_message(json.dumps([active,k,x,y,e,r]))
        packet=await gen.with_timeout(ioloop.IOLoop.current().time()+4,ws.read_message())
        assert isinstance(packet,bytes),str(packet)
        n=struct.unpack('<H',packet[:2])[0]
        fields,cue=packet[2:n+2].decode().split('|')
        f=list(map(float,fields.split()))
        assert len(f)>=32,fields
        picture=packet[n+2:]
        ws.write_message('ack')
        if filming:
            filename='%04d.jpg'%len(takes)
            takes.append((filename,time.monotonic(),f[47]))
            (study/filename).write_bytes(picture)
        if capture and len(f)>37 and (frames or f[37]>=0.) and len(frames)<300:
            filename='%04d.jpg'%len(frames)
            frames.append((filename,time.monotonic(),f[37]))
            (film/filename).write_bytes(picture)
        if profile and len(f)>37 and f[37]>=next_pose:
            snap('climb%02d'%round(next_pose*100))
            next_pose=next(poses,2.)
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
            # Near a narrow investigation mark, wait for key-up and braking
            # before reversing. Otherwise late frames cause a limit cycle.
            if eps<.4 and max(abs(a),abs(b))<.76:
                await settle(count=4)
            assert time.monotonic()<deadline,('blocked',x,y,f,cue)
        await settle()
    try:
        await step()
        if chapter is not None:
            assert f[27] and not f[33] and f[29]>=0.,f
            await advance(31.)
            deadline=time.monotonic()+5.
        else:
            await step(r=1)
            await settle()
            if berth:
                await settle(128,8)
                assert f[27] and f[32]==1,f
                await gen.sleep(.69)
                await settle(128,10)
                assert f[27] and f[32]==1,('repeated V',f)
                await settle()
                rapid('VV')
            else:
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
        before=f[50]
        await step(e=1)
        await settle(count=7)
        if field:assert f[51]==3 and f[50]>before,('clasp',f)
        assert f[37]>=0.,f
        if berth and not profile:
            start=f[6]
            await settle(8,15)
            snap('hang')
            assert .32<=f[37]<.355 and f[6]>start+.06,f
            if field:
                for side,limit in ((8,4.81),(4,2.49)):
                    await settle(side,94)
                    assert .32<=f[37]<.355 and abs(f[6]-limit)<.025,f
                    snap('right' if side==8 else 'left')
                    assert 0.<=f[53]<1.,('glove centre off rail in cm',f[53])
                await settle(8,30)
                assert .32<=f[37]<.355,f
        while (0. if profile else .1)<f[37]<.58:await step()
        snap('pull')
        await settle(count=47)
        assert f[5]>55. and f[7]>-154.,f
        if profile and os.environ.get('SALT_ECHO_CLIMB_PROFILE')=='only':
            await step(e=1)
            for i in range(67):
                await step()
                if i in (10,20,30,40):snap('reverse%d'%i)
            assert f[5]<54 and f[7]<-154.6,f
            if capture:
                assert frames and len(frames)<300
                (film/'timing.json').write_text(json.dumps(frames))
            print('PASS: climb profile and descent')
            return
        await step(e=1)
        await settle(count=62)
        assert f[5]<54 and f[7]<-154.6,f
        await step(e=1)
        await settle(count=62)
        await walk(62.,3.65)
        snap('canal')
        if berth:
            snap('marks')
            assert '身高' in cue,(f,cue)
        async def examine(bit,name):
            index=45 if bit<=3 else 54
            expected=int(f[index]) | (1<<((bit-1)%3))
            await step(e=1)
            end=time.monotonic()+4.
            while f[46]!=bit or f[47]<.22:
                await step()
                assert time.monotonic()<end,(bit,f,cue)
            if bit==2:snap('kneel')
            while f[47]<1.06:
                await step()
                assert time.monotonic()<end and f[46],(bit,f,cue)
            snap(name)
            assert f[46]==bit and not int(f[45 if bit<=3 else 54])&(1<<((bit-1)%3)),(f,cue)
            end=time.monotonic()+5.
            while f[46]:
                await step()
                assert time.monotonic()<end,f
            completed=f[29]
            assert int(f[index])==expected,(f,cue)
            assert ('九道','褪色','织完','蓝靛','断口向外','小菱纹')[bit-1] in cue,(bit,cue)
            if expected==7:
                assert 'Q' in cue,(f,cue)
                print('PASS: last find and Q',bit,cue)
            await step(e=1)
            await settle(count=5)
            assert not f[46],('repeat',f,cue)
            return completed
        if field:
            await walk(63.64,3.03,.19)
            await examine(1,'jamb')
            await walk(63.74,3.65,.2)
        await walk(69.,3.65)
        snap('house')
        assert -154.55<f[7]<-154.,f
        await face(-87.)
        snap('shelf')
        if field:
            await face(0.)
            await walk(69.,2.43,.19)
            await face(-77.)
            filming=bool(os.getenv('SALT_STUDY_MOVIE'))
            await examine(2,'whorl')
            if filming:
                filming=False
                (study/'timing.json').write_text(json.dumps(takes))
                print('PASS: low inspection',len(takes))
                if os.getenv('SALT_STUDY_MOVIE')=='only':return
            await face(0.)
            await walk(69.,3.65,.18)
            await walk(71.9,4.66,.19)
            await face(84.)
            await examine(3,'brush')
            snap('script')
            await settle(256,10)
            assert f[49]
            snap('notes')
            await face(0.)
            await walk(69.,3.82,.24)
            await face(-93.)
            await settle(64,10)
            assert f[48]
            snap('loom')
            await settle()
            assert not f[48] and f[55]
            await face(0.)
            await walk(68.75,3.77,.14)
            await face(90.)
            snap('passage')
            await face(0.)
            await walk(68.75,11.37,.2)
            await face(90.)
            await step(y=65)
            await settle()
            snap('hall')
            await step(y=-65)
            await face(0.)
            await walk(71.25,11.4,.19)
            await examine(4,'indigo')
            # Use a different final object in the independent V preview.
            if chapter is not None:
                await walk(66.07,11.44,.18)
                await examine(5,'drive')
            await walk(68.77,11.49,.18)
            await walk(68.77,14.58,.23)
            await examine(6,'textile')
            if chapter is None:
                await walk(68.77,11.49,.18)
                await walk(66.07,11.44,.18)
                completed=await examine(5,'drive')
                # Cross the edge of the wheel hotspot continuously. Measuring
                # after the waypoint controller settles may exceed the 4.5 s TTL.
                while f[5]<67.25:
                    await step(1)
                    assert f[29]-completed<4.45,(f[29]-completed,f,cue)
                    assert '断口向外' in cue and 'Q' in cue,cue
                print('PASS: wheel line outside hotspot after',f[29]-completed,f[5],cue)
                await walk(68.77,11.49,.35)
                while f[29]-completed<4.65:await step()
                assert '断口向外' not in cue and 'Q' in cue,cue
            await settle(64,13)
            snap('revive')
            assert f[56] and f[57] and f[59]>0 and f[51]==5,f
            before=f[50]
            until=time.monotonic()+5.
            while f[50]==before:
                await step(64)
                assert time.monotonic()<until,f
            assert f[51]==5,f
            await settle(64,4)
            snap('beat')
            await settle()
            assert not f[56] and f[57]
            assert '东岸登记所' in cue and '旧居' not in cue,cue
            await walk(68.75,4.02,.2)
            assert '东岸登记所' in cue and '工坊' not in cue,cue
            print('PASS: both rooms now point to registry')
            await walk(69.4,3.64,.15)
            print('PASS: workshop round trip, three finds, no duplicate shots, moving shuttle')
        await face(0.)
        await walk(80.,3.65)
        snap('archive')
        await face(-72.)
        await step(y=-119)
        await settle()
        snap('copper')
        await step(e=1);await settle()
        assert f[35]==1 and '六千' in cue,(f,cue)
        if berth:
            await face(0.)
            await walk(82.71,3.72,.19)
            snap('entry')
            assert f[40]==1 and '翻到末页' in cue,(f,cue)
        await step(e=1);await settle()
        snap('ledger')
        assert f[35]==2 and not f[39],(f,cue)
        assert (f[40]==2 and '闸锁' in cue and '明天' in cue) if berth else '明天' in cue,(f,cue)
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
        if field:
            await walk(91.,3.65)
            assert '向右' in cue and f[41]<0,(f,cue)
            await walk(93.6,3.65)
            await settle(count=41)
            assert f[41]>0.,f
            await walk(91.,3.65)
            assert f[41]<0. and not f[42],f
        await walk(93.6,3.65)
        snap('tomorrow')
        assert '明天' in cue and f[39],(f,cue)
        if berth:
            await face(104.)
            for _ in range(4):await step(y=-96)
            deadline=time.monotonic()+14.
            if field:
                while not f[42]:
                    await step(64)
                    assert f[41]<3.8 and time.monotonic()<deadline,f
                assert f[41]>=3.24,f
                print('PASS: first horn lens',f[41])
                await settle()
            while f[41]<4.5:
                await step()
                assert time.monotonic()<deadline,(f,cue)
            snap('wake')
            assert not f[42] and 'Q' in cue,(f,cue)
            await settle(64,9)
            snap('sight')
            assert f[42] and f[43]==0 and f[19]==60,f
            await settle()
            assert not f[42] and abs(f[3]-104.)<.3,f
            await settle(64,7)
            await step(64,x=151,y=-72)
            await step(64,y=-72)
            await step(64,y=-20)
            deadline=time.monotonic()+6.
            while f[44]<0.:
                await step(64)
                assert time.monotonic()<deadline,(f,cue)
            await settle(count=6)
            snap('blue' if field else 'inbound')
            assert '进港信号' in cue and bool(f[58])==field,(f,cue)
            deadline=time.monotonic()+42.
            if field:
                while f[44]<2.2:
                    await step()
                    assert time.monotonic()<deadline
                assert '东岸住宅区' in cue,(f,cue)
                while f[44]<4.1:
                    await step()
                    assert time.monotonic()<deadline
                snap('manifest')
                assert '一名成人，一名儿童' in cue,(f,cue)
                while f[44]<7.2:
                    await step()
                    assert time.monotonic()<deadline
                snap('ninth')
                assert f[61] and '第九枚菱纹' in cue and '工坊' in cue,(f,cue)
            else:
                assert not f[61],f
            offset=8. if field else 0.
            while f[44]<2.2+offset:
                await step()
                assert time.monotonic()<deadline,f
            snap('countdown')
            assert '23 小时 59 分' in cue,(f,cue)
            while f[44]<7.1+offset:
                await step()
                assert time.monotonic()<deadline,f
            snap('ending')
            assert '本章完' in cue,(f,cue)
            if chapter is not None:return
        rapid('V')
        await settle()
        assert not f[27] and abs(f[5]+25)<.2,f
        rapid('V')
        await settle()
        assert f[27] and f[33] and not f[39] and f[29]<0 and f[35]==0 and f[38]==0
        if field:assert not any(f[54:59]) and f[45]==0 and f[46]==0
        print('PASS: V/E bursts, rune, rear, stair, mantle both ways, flood, ledger, gate, berth, preview isolation')
    finally:
        if chapter is None:
            await step(r=1)
            await settle()
            ws.close()
if __name__=='__main__':
    ioloop.IOLoop.current().run_sync(inspect)
