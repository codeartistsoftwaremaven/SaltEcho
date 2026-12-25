"""Run only on an isolated package. Seed before startup, then run the replay."""
import json
import os
import struct
import sys
import time
from pathlib import Path
from tornado import websocket, httpclient, ioloop, gen

folder=Path(__file__).resolve().parents[1]/'Saved'/'SaveGames'
save=folder/'Field08.txt'
temp=folder/'Field08.txt.tmp'
fixture='Salt08 2 1 7 1 1'

async def replay():
    assert save.read_text()==fixture and temp.is_dir()
    origin='http://127.0.0.1:'+str(int(os.environ['SALT_ECHO_PORT']))
    ws=await websocket.websocket_connect(httpclient.HTTPRequest('ws'+origin[4:]+'/live',headers={'Origin':origin}))
    def send(keys=0,reset=0):
        ws.write_message(json.dumps([1,keys,0,0,0,reset]))
    async def tick(keys=0):
        send(keys)
        packet=await gen.with_timeout(ioloop.IOLoop.current().time()+4,ws.read_message())
        n=struct.unpack('<H',packet[:2])[0]
        state=list(map(float,packet[2:n+2].decode().split('|')[0].split()))
        ws.write_message('ack')
        return state
    try:
        send(reset=1)
        for _ in range(9):f=await tick()
        assert f[52] and not f[27],f
        send(512)
        send()
        limit=time.monotonic()+6.
        while not f[60]:
            f=await tick()
            assert time.monotonic()<limit,f
        assert f[27] and f[35]==1 and f[45]==7 and not any(f[54:59]),f
        assert save.read_text()==fixture
        async def until(condition,keys=0):
            limit=time.monotonic()+6.
            while True:
                state=await tick(keys)
                if condition(state):return state
                assert time.monotonic()<limit,state
        # Advance while the disk is still blocked, leave immediately and
        # quick-load again. L must prefer the snapshot over Salt08 on disk.
        f=await until(lambda row:row[55],64)
        send(128)
        f=await until(lambda row:not row[27])
        assert f[60] and f[55] and save.read_text()==fixture,f
        send(512)
        f=await until(lambda row:row[27])
        assert f[55] and not f[33] and f[60],f
        send(128)
        f=await until(lambda row:not row[27])
        assert f[60] and save.read_text()==fixture
        # Release only the empty directory created by --seed. Remain outside.
        limit=time.monotonic()+6.
        temp.rmdir()
        while f[60]:
            f=await tick()
            assert time.monotonic()<limit,f
        assert not f[27] and save.read_text()=='Salt091 2 1 7 1 1 0 1 0',save.read_text()
        send(128)
        f=await until(lambda row:row[27])
        assert f[33] and not any(f[54:59]) and not f[61],f
        assert save.read_text()=='Salt091 2 1 7 1 1 0 1 0'
        print('PASS: quick L, legacy save, V under write failure, pending L, retry outside, preview isolation, no automatic match')
    finally:
        send(reset=1)
        for _ in range(6):await tick()
        ws.close()

if __name__=='__main__':
    if os.environ.get('SALT_ECHO_SAVE_TEST')!='1':
        raise SystemExit('Use a disposable package and set SALT_ECHO_SAVE_TEST=1')
    if sys.argv[1:]==['--seed']:
        folder.mkdir(parents=True,exist_ok=True)
        with save.open('x') as out:out.write(fixture)
        temp.mkdir()
    else:
        ioloop.IOLoop.current().run_sync(replay)
