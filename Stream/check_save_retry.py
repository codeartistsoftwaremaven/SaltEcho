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
    async def tick():
        send()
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
        # Release only the empty directory created by --seed. No new inputs.
        temp.rmdir()
        while f[60]:
            f=await tick()
            assert time.monotonic()<limit,f
        assert save.read_text()=='Salt09 2 1 7 1 1 0 0',save.read_text()
        print('PASS: quick L, legacy save, failed write preserves disk, idle retry, no automatic match')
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
