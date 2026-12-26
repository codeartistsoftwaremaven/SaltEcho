"""Check a running private bundle over loopback without taking the WebSocket."""
import json
import os
from urllib import request, error

base = 'http://127.0.0.1:%d/' % int(os.environ.get('SALT_ECHO_PORT', '17970'))
client = request.build_opener(request.ProxyHandler({}))

def read(path):
    with client.open(base+path, timeout=5) as r:
        assert r.geturl()==base+path and r.headers['Cache-Control']=='no-store'
        return r.read()

state = json.loads(read('health'))
assert state['ue'] and state['renderer'] and state['viewport']=='UE5',state
for group in 'AB':
    page = read('?firstplay='+group).decode('utf-8')
    assert all(s in page for s in ['data-private="1"', 'UE5 GPU', '/firstplay.js', '自愿生成', '导出匿名记录'])
    assert not any(s in page for s in ['<a href', 'V 预览', 'L 读档', '最后一梭', ' checked'])
for path in ['city','mill','route','berth','shuttle','compare','field','quarter','Docs/FirstPlay092.md']:
    try:
        read(path)
    except error.HTTPError as exc:
        assert exc.code==404
    else:
        raise AssertionError('Unexpected access to '+path)
assert b'TrialNotes' in read('firstplay.js') and b'firstPlayCaption' in read('game.js')
for name in 'Gravel Wade Clasp Breath Batten Cistern HarborBell DistantReply Inbound'.split():
    assert read(name+'.wav').startswith(b'RIFF')
print('PASS: private A/B views, opt-in control, 9 restricted pages and 9 audio files')
