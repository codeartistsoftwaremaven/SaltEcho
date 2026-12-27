"""Sample delivery intervals from an idle disposable GPU session. Resets the run."""
import json, os, statistics, struct, time
from pathlib import Path
from tornado import websocket, httpclient, ioloop, gen

async def capture():
    port=int(os.environ['SALT_ECHO_PORT'])
    origin='http://127.0.0.1:%d'%port
    out=Path(__file__).resolve().parents[1]/'Saved'/'Stream'
    out.mkdir(parents=True, exist_ok=True)
    ws=await websocket.websocket_connect(httpclient.HTTPRequest(
        'ws'+origin[4:]+'/live', headers={'Origin':origin}))
    async def step(key=0,reset=0,shot=None):
        ws.write_message(json.dumps([1,key,0,0,0,reset]))
        data=await gen.with_timeout(ioloop.IOLoop.current().time()+5,ws.read_message())
        assert isinstance(data,bytes)
        n=struct.unpack('<H',data[:2])[0]
        fields=list(map(float,data[2:n+2].split(b'|')[0].split()))
        ws.write_message('ack')
        if shot:
            (out/(shot+'.jpg')).write_bytes(data[n+2:])
            print(shot,fields[:8])
        return fields
    try:
        for i in range(2):
            await step(reset=1)
            for _ in range(30):await step()
            f=await step(shot='shore')
            assert f[5:7]==[-25.,13.] and not f[27]
            times=[]
            while f[5]<22.:
                t=time.monotonic()
                f=await step(17)
                times.append(1000*(time.monotonic()-t))
                assert len(times)<600
            if i:
                times.sort()
                print('DELIVERY n=%d median=%.2f p95=%.2f ms'%(len(times),statistics.median(times),times[int(len(times)*.95)]))
    finally:
        await step(reset=1)
        ws.write_message('[0,0,0,0,0,0]')
        ws.close()

ioloop.IOLoop.current().run_sync(capture)
