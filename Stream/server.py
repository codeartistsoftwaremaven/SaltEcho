"""Loopback-only, one interactive player. No shell or file API."""
import json, os, re, struct, time
from pathlib import Path
from vertical_look import VerticalLook
from actions import Actions
from tornado import ioloop, web, websocket, process, iostream

base=Path(__file__).resolve().parent
root=base.parent/'Saved'/'Stream'
bells=base.parent/'Plugins'/'SaltEcho'/'Resources'
port=int(os.environ.get('SALT_ECHO_PORT','17954'))
hosts={'127.0.0.1:'+str(port),'localhost:'+str(port)}
native=os.environ.get('SALT_ECHO_VIEWPORT')=='1'
trial=os.environ.get('SALT_ECHO_TRIAL')=='1'

def captured_view():
    # UE publishes two lines of state followed by the JPEG via atomic rename.
    try:
        with (root/'view').open('rb') as f:
            if time.time()-os.fstat(f.fileno()).st_mtime>2:return None
            fields=f.read().split(b'\n',2)
            if len(fields)==3 and fields[0] and fields[2].startswith(b'\xff\xd8'):
                return fields
    except OSError:pass
    return None

def latest():
    try:
        p=root/'frame'
        if time.time()-p.stat().st_mtime<2:
            return p.read_bytes().splitlines()
    except OSError: pass
    return None
class Page(web.RequestHandler):
    def get(self,name):
        if self.request.host not in hosts: raise web.HTTPError(403)
        self.set_header('Cache-Control','no-store')
        self.set_header('X-Frame-Options','DENY')
        self.set_header('Referrer-Policy','no-referrer')
        self.set_header('Content-Security-Policy',"default-src 'self'; frame-ancestors 'none'; style-src 'self' 'unsafe-inline'; connect-src 'self' ws://127.0.0.1:{0} ws://localhost:{0}; img-src 'self' blob:".format(port))
        if trial:
            if name not in ('','game.js','firstplay.js','health') and not name.endswith('.wav'):
                raise web.HTTPError(404)
            if not name and self.request.query not in ('firstplay=A','firstplay=B'):
                self.redirect('/?firstplay=B')
                return
        if name=='health':
            self.write(dict(ue=bool(latest()),renderer=bool(captured_view()) if native else renderer.proc.poll() is None,
                            viewport='UE5' if native else 'CPU',connected=bool(player)))
        elif name in ('HarborBell.wav','DistantReply.wav','Inbound.wav','Gravel.wav','Wade.wav','Clasp.wav','Breath.wav','Batten.wav','Cistern.wav'):
            self.set_header('Content-Type','audio/wav')
            self.write((bells/name).read_bytes())
        elif name=='compare':
            self.set_header('Content-Type','text/html; charset=utf-8')
            self.write((base/'compare.html').read_bytes())
        elif name in {'proof/'+scene+'-'+version+'.jpg' for scene in ('harbor','bend','dock','rocks','bearers','kit') for version in ('old','new')}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'030'/name.split('/')[1]).read_bytes())
        elif name in {'proof/'+s+'-'+v+'.jpg' for s in ('chart','signal') for v in ('old','new')}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'031'/name.split('/')[1]).read_bytes())
        elif name in {'proof/'+s+'-'+v+'.jpg' for s in ('shore','pass','hall') for v in ('old','new')}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'040'/name.split('/')[1]).read_bytes())
        elif name in ('route','city','quarter','berth','field','mill','shuttle'):
            self.set_header('Content-Type','text/html; charset=utf-8')
            page=(base/'route.html').read_text(encoding='utf-8')
            info=('失落之城','盐面以下一百四十五米','050/opening','走出裂缝','0.5.0') if name=='city' else (
                '船头测绘','从搁浅船到隐秘航道','041/bow','船头远望','0.4.1')
            if name=='shuttle':
                info=('最后一梭','第九枚菱纹','091/revive','复原工坊','0.9.1')
            if name=='mill':
                info=('文明的残影','织造工坊与第五泊位','090/hall','东岸织造工坊','0.9.0')
            if name=='field':
                info=('考古者','一户人家留下的线索','080/hang','手握断渠','0.8.0')
            if name=='berth':
                info=('第五泊位','看不见的进港船','070/hang','断渠悬挂','0.7.0')
            if name=='quarter':
                info=('沉没的街区','从石梯到第五泊位','060/steps','沿水道下降','0.6.0')
            for key,value in zip(('name','title','first','alt','version'),info):
                page=page.replace('@'+key+'@',value)
            self.write(page)
        elif name in {'proof/091/'+key+'.jpg' for key in 'hall indigo drive textile revive beat manifest ninth'.split()}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'091'/name.split('/')[-1]).read_bytes())
        elif name in {'proof/090/'+key+'.jpg' for key in 'passage hall indigo drive textile revive blue manifest'.split()}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'090'/name.split('/')[-1]).read_bytes())
        elif name in {'proof/080/'+key+'.jpg' for key in 'hang marks jamb kneel whorl brush notes loom'.split()}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'080'/name.split('/')[-1]).read_bytes())
        elif name in {'proof/070/'+key+'.jpg' for key in 'hang marks entry opening tomorrow wake sight inbound'.split()}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'070'/name.split('/')[-1]).read_bytes())
        elif name in {'proof/060/'+key+'.jpg' for key in 'lettering basin steps pull house ledger seal tomorrow'.split()}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'060'/name.split('/')[-1]).read_bytes())
        elif name in {'proof/050/'+key+'.jpg' for key in 'corner fixlow plates1 runes opening gate wave city'.split()}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'050'/name.split('/')[-1]).read_bytes())
        elif name in {'proof/041/'+key+'.jpg' for key in ('flat','boards','mantle','bow','fix','glint','split','reveal')}:
            self.set_header('Content-Type','image/jpeg')
            self.write((base.parent/'Docs'/'Proof'/'041'/name.split('/')[-1]).read_bytes())
        elif name in ('game.js','firstplay.js','compare.js','route.js'):
            self.set_header('Content-Type','application/javascript; charset=utf-8')
            self.write((base/name).read_bytes())
        elif not name:
            self.set_header('Content-Type','text/html; charset=utf-8')
            html=(base/'index.html').read_text(encoding='utf-8')
            if trial:
                html=html.replace('data-private="0"','data-private="1"')
                html=re.sub(r'<div id="tools">.*?<span id="status">','<div id="tools"><span id="status">',html)
                html=re.sub(r'<div id="chapter">.*?</div>','<div id="chapter">第一章　/　最后一班渡船　　 J 日志</div>',html)
                html=html.replace('　/　第一章试玩版','')
            if native:
                html=html.replace('<span id="mode"></span>', ' · UE5 GPU')
            self.write(html)
        else: raise web.HTTPError(404)

player=None
fields=(root/'input').read_text().split()
actions=Actions(fields)
initial_input=list(map(int,fields[:7]))
seq,keys,x,y,bell,reset=initial_input[:6]
seen=initial_input[6] if len(initial_input)>6 else 0
# An idle stream writes sequence 0. Resume from UE's last acknowledgement.
initial=latest()
if not seq and initial:
    seq=int(initial[0].split()[14])
seq=max(1,seq)
look=VerticalLook()
keys=0
def input_frame(active):
    global seq
    if not active:actions.sample(0,0,0,False)
    tmp=root/'input.tmp'
    if active:
        seq=seq%2000000000+1
        look.record(seq,y)
    tmp.write_text('%d %d %d %d %d %d %d %s\n'%(seq if active else 0,keys if active else 0,x,y,bell,reset,seen,actions.suffix()+' '+str(int(actions.held))+' '+str(int(actions.load))+' '+str(int(actions.follow))))
    os.replace(str(tmp),str(root/'input'))
input_frame(False)

class Game(websocket.WebSocketHandler):
    last=0
    pending=0
    active=False
    prev=b''
    sent=0
    def check_origin(self,origin):
        return self.request.host in hosts and origin=='http://'+self.request.host
    def open(self):
        global player
        if not self.check_origin(self.request.headers.get('Origin')):return self.close(4003,'Origin')
        if player and time.monotonic()-player.last<4:return self.close(4001,'Busy')
        if player:player.close()
        player=self
        self.last=time.monotonic()
        self.set_nodelay(True)
    def on_message(self,message):
        global keys,x,y,bell,reset,seen
        if self!=player:return
        # A paused frame can be drawn again after resume or reconnection.
        # Only the next confirmation advances the story. Retries, late frames
        # from a previous run and confirmations during pause are harmless.
        if isinstance(message,str) and re.fullmatch(r'shown [0-9]+ [12]',message):
            if self.active and message=='shown %d %d'%(reset,seen+1):
                seen+=1
                input_frame(True)
            return
        if message=='ack':
            self.pending=max(0,self.pending-1)
            return
        try:
            a=json.loads(message)
            if not isinstance(a,list) or len(a) not in (6,7) or not all(type(n)==int and abs(n)<=1500 for n in a):raise ValueError()
        except (ValueError,TypeError):return self.close(4002,'Input')
        self.last=time.monotonic()
        self.active=bool(a[0])
        keys=a[1]&1023 if self.active else 0
        if self.active:
            actions.sample(keys,a[4],a[5])
            if a[5]:seen=0
            x+=a[2]
            bell+=int(bool(a[4])); reset+=int(bool(a[5]))
            y=look.apply(y,a[3],reset,latest(),center=len(a)==7 and a[6]==1,
                         scope=bool(keys & 64))
        input_frame(self.active)
    def on_close(self):
        global player,keys
        if self==player:
            keys=0
            input_frame(False)
            player=None

def launch():
    return process.Subprocess([str(root/'render')],env=dict(os.environ,OMP_WAIT_POLICY='PASSIVE'),stdin=process.Subprocess.STREAM,stdout=process.Subprocess.STREAM)
renderer=None if native else launch()
# Tornado 5 schedules ticks even while an async subprocess read is pending.
busy=False
async def serve():
    global busy
    if busy:return
    busy=True
    try:
        await next_frame()
    finally:
        busy=False

async def next_frame():
    global renderer
    p=player
    if not p:return
    now=time.monotonic()
    if now-p.last>10:return p.close(4004,'Idle')
    if now-p.last>.42 and p.active:
        p.active=False
        input_frame(False)
    if p.pending>=2:return
    lines=captured_view() if native else latest()
    if not lines:
        if now-p.sent>1:
            p.write_message('wait')
            p.sent=now
        return
    line=lines[0]
    if p.prev==line and now-p.sent<1:return
    meta=line+b'|'+(lines[1] if len(lines)>1 else b'')
    if native:
        frame=lines[2]
    else:
        try:
            await renderer.stdin.write(line+b'\n')
            n=struct.unpack('<I',await renderer.stdout.read_bytes(4))[0]
            frame=await renderer.stdout.read_bytes(n)
        except iostream.StreamClosedError:
            renderer=launch()
            return
    if player!=p:return
    p.prev=line;p.sent=now;p.pending+=1
    try:
        await p.write_message(struct.pack('<H',len(meta))+meta+frame,binary=True)
    except websocket.WebSocketClosedError:pass

# Leave ordinary access logging on for development. The study instance
# needs no history of visits, requests or group assignment.
options={'log_function':lambda handler:None} if trial else {}
app=web.Application([(r'/live',Game),(r'/(.*)',Page)],websocket_max_message_size=256,**options)
app.listen(port,address='127.0.0.1',max_body_size=1024)
ioloop.PeriodicCallback(serve,12).start()
ioloop.IOLoop.current().start()
