"""Run against a separate, idle Salt Echo stream. Resets the game."""
import json
import os
from math import hypot
from tornado import gen, httpclient, ioloop, websocket


def turn(angle):
    return (angle+180) % 360 - 180


async def check():
    port = int(os.environ['SALT_ECHO_PORT'])
    origin = 'http://127.0.0.1:%d' % port
    client = httpclient.AsyncHTTPClient()
    info = json.loads((await client.fetch(origin+'/health')).body)
    assert info['ue'] and info['renderer'] and not info['connected'], info
    req = httpclient.HTTPRequest('ws'+origin[4:]+'/live', headers={'Origin': origin})
    conn = await websocket.websocket_connect(req)

    async def frame():
        packet = await gen.with_timeout(ioloop.IOLoop.current().time()+4, conn.read_message())
        assert isinstance(packet, bytes)
        size = int.from_bytes(packet[:2], 'little')
        assert packet[2+size:4+size] == b'\xff\xd8'
        conn.write_message('ack')
        return list(map(float, packet[2:2+size].split(b'|')[0].split()))

    async def step(prev, x=0, y=0, reset=0, center=0):
        conn.write_message(json.dumps([1, 0, x, y, 0, reset, center]))
        for _ in range(15):
            cur = await frame()
            if cur[14] != prev[14]:
                return cur
        raise RuntimeError('No new UE input acknowledgement')

    try:
        initial = await frame()
        f = await step(initial, reset=1)
        assert f[15] == initial[15]+1 and abs(f[4]-5) < .01
        # Reset teleports a few centimetres above the salt. Let the capsule land.
        spawn_z = f[7]
        for _ in range(12):
            f = await step(f)
        print('spawn/settled height', spawn_z, f[7])
        start = f[3:5]
        arm = hypot(f[0]-f[5], f[1]-f[6])
        for sign in (1, -1):
            total = 0.
            seams = 0
            for _ in range(96):
                prev = f
                f = await step(prev, x=sign*50)
                raw = f[3]-prev[3]
                delta = turn(raw)
                seams += int(abs(raw)>180)
                total += delta
                assert abs(delta-sign*7.75)<.004, (prev, f)
                assert f[4] == start[1] and f[5:8] == prev[5:8], (prev, f)
                assert abs(hypot(f[0]-f[5], f[1]-f[6])-arm)<.002
                assert hypot(f[0]-prev[0], f[1]-prev[1]) < arm*.14, (prev, f)
            assert seams == 2 and abs(total-sign*744)<.02
            print('yaw', total, 'seams', seams, 'pitch', f[4])
        assert abs(turn(f[3]-start[0])) < .01
        for sign, limit in ((1, 66), (-1, -18)):
            for _ in range(21):
                prev = f
                f = await step(f, y=sign*150)
                assert -.001 <= sign*(f[4]-prev[4]) <= 5.221 and -18 <= f[4] <= 66
            assert abs(f[4]-limit)<.15, f
            prev = f
            f = await step(f, y=-sign*10)
            assert (prev[4]-f[4])*sign > .7
            print('pitch stop', prev[4], 'reversed', f[4])
        f = await step(f, center=1)
        assert abs(f[4])<.08
        rest = f[3:5]
        conn.write_message('[0,0,0,0,0,0]')
        await gen.sleep(.65)
        for _ in range(24):
            f = await step(f)
            assert f[3:5] == rest, ('resume drift', f)
        await step(f, reset=1)
        print('PASS', info.get('viewport'), 'camera orbit, limits, reversal, pause and idle')
    finally:
        conn.close()


if __name__ == '__main__':
    ioloop.IOLoop.current().run_sync(check)
