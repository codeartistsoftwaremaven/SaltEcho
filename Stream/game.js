'use strict';
const $=id=>document.getElementById(id);
const view=$('view'),ctx=view.getContext('2d',{alpha:false});
const statusEl=$('status'),go=$('go'),caption=$('caption'),body=document.body;
const keys=new Set(),buttons={KeyW:1,KeyS:2,KeyA:4,KeyD:8,ShiftLeft:16,ShiftRight:16};
let socket,playing=false,resume=false,locked=false,dx=0,dy=0,last=null;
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
function strike(buffer,delay=0){
    if(!buffer||!playing)return;
    const src=ac.createBufferSource();
    src.buffer=buffer;src.connect(gain);src.start(ac.currentTime+delay);
}
function cue(f,text){
    if(last && f[15]===last[15]){
        if((f[11]>=0 && (last[11]<0 || f[11]<last[11])) ||
           (f[12]>=0 && last[12]<0))strike(bell);
        const first=f[12]>=1.60 && last[12]<1.60;
        if(first)strike(reply);
        if(f[12]>=2.45 && last[12]<2.45)strike(reply,first?.85:0);
    }
    last=f;
    caption.textContent=text||(f[12]>=13.3?'R　重新踏上盐滩':'');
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
    if(document.pointerLockElement)document.exitPointerLock();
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
    lockMouse();
}
function lockMouse(){
    if(view.requestPointerLock&&!document.pointerLockElement){
        try{view.requestPointerLock()?.catch(()=>{});}catch{}
    }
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
view.onclick=()=>{if(playing)lockMouse();};
document.addEventListener('pointerlockchange',()=>{
    const now=document.pointerLockElement===view;
    if(locked&&!now)pause();
    locked=now;
});
window.addEventListener('blur',pause);
document.addEventListener('visibilitychange',()=>{if(document.hidden)pause();});
document.addEventListener('mousemove',e=>{
    if(playing&&(locked||e.buttons===1)){
        dx+=e.movementX*.84;dy-=e.movementY*.84;
    }
});
window.addEventListener('keydown',e=>{
    if(!playing){
        if(e.code==='Enter'&&!e.repeat&&document.activeElement.tagName!=='BUTTON')begin();
        return;
    }
    if(e.code==='Escape'||e.code==='KeyP')return pause();
    if(e.ctrlKey||e.metaKey||e.altKey)return;
    if(!(buttons[e.code]||e.code.startsWith('Arrow')||['KeyE','KeyR','KeyC'].includes(e.code)))return;
    e.preventDefault();
    if(e.repeat)return;
    if(e.code==='KeyC'){dx=dy=0;send(0,0,true);return;}
    keys.add(e.code);send(+(e.code==='KeyE'),+(e.code==='KeyR'));
});
window.addEventListener('keyup',e=>{if(keys.delete(e.code))send();});
setInterval(()=>{
    if(!playing)return;
    dx+=(keys.has('ArrowRight')-keys.has('ArrowLeft'))*15;
    dy+=(keys.has('ArrowUp')-keys.has('ArrowDown'))*11;
    send();
},33);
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
