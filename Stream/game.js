'use strict';
const $=id=>document.getElementById(id);
const view=$('view'),ctx=view.getContext('2d',{alpha:false});
const statusEl=$('status'),go=$('go'),caption=$('caption'),body=document.body;
const keys=new Set(),buttons={KeyW:1,KeyS:2,KeyA:4,KeyD:8,ShiftLeft:16,ShiftRight:16,KeyF:32};
let socket,playing=false,resume=false,dx=0,dy=0,last=null;
let ac,gain,muted=false,bell,reply;
async function loadBell(name){
    const r=await fetch('/'+name+'.wav');
    return ac.decodeAudioData(await r.arrayBuffer());
}
function audio(){
    if(!ac){
        ac=new AudioContext();
        gain=ac.createGain();
        gain.connect(ac.destination);
        gain.gain.value=muted?0:.82;
        Promise.all([loadBell('HarborBell'),loadBell('DistantReply')])
            .then(v=>[bell,reply]=v)
            .catch(()=>{$('mute').textContent='音效不可用';});
    }
    ac.resume().catch(()=>{});
}
const voices=new Set();
function strike(buffer,pan=0){
    if(!buffer || !playing)return;
    const src=ac.createBufferSource();
    src.buffer=buffer;
    if(ac.createStereoPanner && pan){
        const pos=ac.createStereoPanner();
        pos.pan.value=pan;
        src.connect(pos).connect(gain);
    }else src.connect(gain);
    voices.add(src);
    src.onended=()=>voices.delete(src);
    src.start();
}
function cue(f,text){
    const same=last && f[15]===last[15];
    if(!same){
        for(const voice of voices)voice.stop();
        voices.clear();
    }
    if(playing && same){
        if((f[11]>=0 && (last[11]<0 || f[11]<last[11])) ||
           (f[12]>=0 && last[12]<0))strike(bell);
        if(f[17]>last[17])strike(reply,f[17]===1?-.42:.42);
    }
    // Never acknowledge an undecoded, superseded or paused frame.
    if(playing && f[17] && (!same || f[17]!==last[17] || f[12]===last[12]))
        socket.send('shown '+f[15]+' '+f[17]);
    if(playing || !same)last=f;
    caption.textContent=text;
    $('help').textContent=f[12]>=0?
        'F 切换沙盘　·　移动或转向退出　·　R 重来':
        '左键拖动视角　·　E 观察 / 敲钟　·　按住 F 跟船　·　C 平视　·　Esc 暂停';
}
const round=n=>Math.max(-1400,Math.min(1400,Math.round(n)));
function send(e=0,r=0,center=false){
    if(socket?.readyState!==WebSocket.OPEN)return;
    let mask=0;
    for(const code of keys)mask|=buttons[code]||0;
    const packet=[+playing,mask,round(dx),round(dy),e,r];
    if(center)packet.push(1);
    socket.send(JSON.stringify(packet));
    dx=dy=0;
}
function pause(){
    if(!playing)return;
    playing=false;
    keys.clear();dx=dy=0;send();
    endDrag();
    if(ac)ac.suspend().catch(()=>{});
    body.classList.remove('playing');
    go.textContent='继续探索';
}
function begin(){
    if(go.disabled||playing)return;
    playing=resume=true;
    body.classList.add('playing');
    send();
    try{audio();}catch{$('mute').textContent='音效不可用';}
}
go.onclick=begin;
$('full').onclick=async()=>{
    try{
        if(document.fullscreenElement)await document.exitFullscreen();
        else await document.documentElement.requestFullscreen();
    }catch{$('full').textContent='请按 F11';}
};
document.addEventListener('fullscreenchange',()=>{
    $('full').textContent=document.fullscreenElement?'退出全屏':'全屏';
});
$('mute').onclick=()=>{
    muted=!muted;$('mute').textContent=muted?'声音　关':'声音　开';
    if(ac)gain.gain.value=muted?0:.82;
};
// Only a fresh primary press on the canvas may turn the camera. Ignore
// pointer-lock warps, hover, and gestures that started in another window.
let drag=null;
function endDrag(){
    const old=drag;
    drag=null;
    if(old && view.hasPointerCapture(old.id))view.releasePointerCapture(old.id);
}
view.addEventListener('pointerdown',e=>{
    if(!playing || drag || e.button!==0 || !e.isPrimary)return;
    e.preventDefault();
    view.setPointerCapture(e.pointerId);
    drag={id:e.pointerId,x:e.clientX,y:e.clientY,moved:false};
});
view.addEventListener('pointermove',e=>{
    if(!playing || !drag || e.pointerId!==drag.id)return;
    if(!(e.buttons&1))return endDrag();
    const x=e.clientX-drag.x,y=e.clientY-drag.y;
    if(!drag.moved && x*x+y*y<9)return;
    drag.x=e.clientX;drag.y=e.clientY;
    // Rebase on a discontinuity (e.g. switching displays) without a jump.
    if(Math.abs(x)>240 || Math.abs(y)>240)return;
    drag.moved=true;
    keys.delete('KeyF');
    dx+=x*.84;dy-=y*.84;
});
for(const name of ['pointerup','pointercancel','lostpointercapture']){
    view.addEventListener(name,e=>{
        if(!drag || e.pointerId!==drag.id)return;
        endDrag();
        if(name==='pointerup' && playing)send();
        else dx=dy=0;
    });
}
window.addEventListener('blur',pause);
document.addEventListener('visibilitychange',()=>{if(document.hidden)pause();});
window.addEventListener('keydown',e=>{
    if(!playing){
        if(e.code==='Enter'&&!e.repeat&&document.activeElement.tagName!=='BUTTON')begin();
        return;
    }
    if(e.code==='Escape'||e.code==='KeyP')return pause();
    if(e.ctrlKey||e.metaKey||e.altKey)return;
    if(!(buttons[e.code]||e.code.startsWith('Arrow')||['KeyE','KeyR','KeyC'].includes(e.code)))return;
    e.preventDefault();
    // Use actual key events for arrows. Losing keyup must never leave a
    // synthetic rotation running on a timer.
    if(e.code.startsWith('Arrow')){
        keys.delete('KeyF');
        dx+=((e.code==='ArrowRight')-(e.code==='ArrowLeft'))*15;
        dy+=((e.code==='ArrowUp')-(e.code==='ArrowDown'))*11;
        send();return;
    }
    if(e.repeat)return;
    if(e.code==='KeyC'||e.code==='KeyR'){
        keys.delete('KeyF');endDrag();dx=dy=0;
        if(e.code==='KeyC'){send(0,0,true);return;}
    }
    keys.add(e.code);send(+(e.code==='KeyE'),+(e.code==='KeyR'));
});
window.addEventListener('keyup',e=>{if(keys.delete(e.code))send();});
setInterval(()=>{if(playing)send();},33);
setInterval(()=>{if(!playing)send();},1200);
const decode=new TextDecoder();
function connect(){
    const s=socket=new WebSocket('ws://'+location.host+'/live');
    s.binaryType='arraybuffer';
    let received=0,drawn=0;
    s.onopen=()=>send();
    s.onmessage=async event=>{
        if(s!==socket)return;
        if(typeof event.data==='string'){
            pause();go.disabled=true;go.textContent='载入中';
            statusEl.textContent='等待引擎启动';
            body.classList.remove('ready');return;
        }
        const num=++received;
        try{
            const n=new DataView(event.data).getUint16(0,true);
            const [header,text]=decode.decode(new Uint8Array(event.data,2,n)).split('|');
            const frame=header.split(' ').map(Number);
            const img=await createImageBitmap(new Blob([new Uint8Array(event.data,n+2)],{type:'image/jpeg'}));
            if(num>drawn && s===socket && s.readyState===1){
                drawn=num;ctx.drawImage(img,0,0);cue(frame,text);
                if(go.disabled){
                    go.disabled=false;go.textContent=resume?'继续探索':'开始探索';
                    statusEl.textContent='云端已连接';
                    body.classList.add('ready');
                }
            }
            img.close();
        }finally{if(s.readyState===1)s.send('ack');}
    };
    s.onclose=e=>{
        if(s!==socket)return;
        pause();last=null;body.classList.remove('ready');
        go.disabled=true;go.textContent='等待连接';
        statusEl.textContent=e.code===4001?'另一个窗口正在试玩':'正在重连云端';
        setTimeout(connect,e.code===4001?3500:1800);
    };
}
connect();
