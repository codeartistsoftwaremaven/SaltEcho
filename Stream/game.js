'use strict';
const $=id=>document.getElementById(id);
const view=$('view'),ctx=view.getContext('2d',{alpha:false});
const statusEl=$('status'),go=$('go'),caption=$('caption'),body=document.body;
// Both variants hide route links. Private trial packages start a fresh
// run on first click, never on pause/resume or a routine reconnection.
const firstPlay=location.search;
const blind=firstPlay==='?firstplay=A' || firstPlay==='?firstplay=B';
const isolated=blind && $('stage').dataset?.private==='1';
let notes=null,waitReset=null;
if(blind){
    if(isolated)$('stage').classList.add('waiting');
    $('trial').hidden=false;
    $('export').onclick=()=>{
        if(!notes?.runs)return;
        const link=document.createElement('a');
        const blob=new Blob([JSON.stringify(notes.report(),null,2)],{type:'application/json'});
        link.href=URL.createObjectURL(blob);
        link.download='SaltEcho-firstplay.json';
        link.click();
        setTimeout(()=>URL.revokeObjectURL(link.href),1000);
    };
    document.querySelectorAll('#tools a').forEach(link=>link.remove());
    $('chapter').textContent='第一章　/　最后一班渡船　　 J 日志';
    const title=$('eyebrow').firstChild;
    title.nodeValue=title.nodeValue.replace(/　\/　(最后一梭|第一章试玩版)/,'');
}
function firstPlayCaption(f,text){
    if(!blind || f[27] || !(f[12]>=0))return text;
    // Native 0.9.2 already contains the revised hints. Restore the 0.9.1
    // captions only for A. B can also run on the original 0.9.1 binary.
    if(firstPlay==='?firstplay=A'){
        if(text.startsWith('地表测绘完成'))return '第一章  ·  最后一班渡船     完';
        if(f[18]>0 && text.includes('收起沙盘'))return 'F　切换沙盘视角';
        return text;
    }
    if(text.includes('第一章') && text.endsWith('完'))
        return '地表测绘完成。内钟旁，还有一座通往地下的升降台。';
    if(f[12]>=20.6 && f[18]>0 && text==='F　切换沙盘视角')
        return 'F　收起沙盘，查看内钟旁的升降台';
    return text;
}
const keys=new Set(),buttons={KeyW:1,KeyS:2,KeyA:4,KeyD:8,ShiftLeft:16,ShiftRight:16,KeyF:32,KeyQ:64,KeyV:128,KeyJ:256,KeyL:512};
let socket,playing=false,resume=false,dx=0,dy=0,last=null;
const fieldSounds=[];
let ac,gain,muted=false,bell,reply,horn;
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
        ['Gravel','Wade','Clasp','Breath','Batten','Cistern'].forEach((name,i)=>{
            loadBell(name).then(b=>fieldSounds[i+1]=b).catch(()=>{});
        });
        Promise.all([loadBell('HarborBell'),loadBell('DistantReply'),loadBell('Inbound')])
            .then(v=>[bell,reply,horn]=v)
            .catch(()=>{$('mute').textContent='音效不可用';});
    }
    ac.resume().catch(()=>{});
}
// World coordinates match ASaltEchoHarbor::Strike. Pan against the camera
// right-vector, with distance measured at the surveyor, even during the crane.
function placement(f,x,y,reference){
    const yaw=f[3]*Math.PI/180,dx=x-f[5],dy=y-f[6];
    const distance=Math.hypot(dx,dy);
    const pan=.84*(dy*Math.cos(yaw)-dx*Math.sin(yaw))/Math.max(1.2,distance);
    const level=reference/Math.max(reference,distance);
    return {pan,level};
}
const voices=new Map();
function aim(voice,f,initial=false){
    const {pan,level}=placement(f,voice.x,voice.y,voice.reference);
    function apply(param,value){
        if(initial)param.value=value;
        else param.setTargetAtTime(value,ac.currentTime,.042);
    }
    if(voice.panner)apply(voice.panner.pan,pan);
    apply(voice.volume.gain,level*voice.trim);
}
function strike(buffer,f,index){
    if(!buffer || !playing)return;
    const src=ac.createBufferSource();
    src.buffer=buffer;
    const volume=ac.createGain(),panner=ac.createStereoPanner?.();
    if(panner)src.connect(panner).connect(volume);
    else src.connect(volume);
    volume.connect(gain);
    const voice=index===4?
        {x:54.6,y:6.2,reference:4.5,trim:.14,volume,panner,drip:true}:index===3?
        {x:91.5,y:15.9,reference:14,trim:.88,volume,panner,horn:true}:index?
        {x:118,y:index===1?21:41,reference:28,trim:index===1 ? .83 : .94,volume,panner}:
        {x:f[12]>=0?94:27,y:f[12]>=0?31:0,reference:5,trim:.76,volume,panner};
    aim(voice,f,true);
    voices.set(src,voice);
    src.onended=()=>{voices.delete(src);volume.disconnect();};
    src.start();
}
function cue(f,text){
    const same=last && f[15]===last[15];
    if(!same){
        for(const src of voices.keys())src.stop();
        voices.clear();
    }
    if(playing && same){
        for(const v of voices.values())aim(v,f);
        if((f[11]>=0 && (last[11]<0 || f[11]<last[11])) ||
           (f[12]>=0 && last[12]<0))strike(bell,f,0);
        if(f[50]>last[50] && fieldSounds[f[51]]){
            const sound=ac.createBufferSource(),level=ac.createGain();
            sound.buffer=fieldSounds[f[51]];
            level.gain.value=f[51]===6?.22:f[51]===4?.19:.32;
            sound.playbackRate.value=.958+(f[50]%7)*.014;
            // Place the two short workshop transients at the source, including
            // during the Q insert, when the listener moves away from the pawn.
            const pan=f[51]>=5?ac.createStereoPanner?.():null;
            if(pan){
                const eye=f.slice();
                eye[5]=f[0];eye[6]=f[1];
                const spot=f[51]===5?placement(eye,68.75,15.96,7):placement(eye,73.04,11.48,4);
                pan.pan.value=spot.pan;
                level.gain.value*=spot.level;
                sound.connect(pan).connect(level);
            }else sound.connect(level);
            level.connect(gain);
            sound.onended=()=>{pan?.disconnect();level.disconnect();};
            sound.start();
        }
        // The broken canal drips into the water below. Schedule by basin time,
        // never by browser timers, and leave investigation dialogue quiet.
        if(f[27] && last[27] && last[29]>=8.1 && f[29]-last[29]<1 &&
           Math.floor(f[29]/11)>Math.floor(last[29]/11) && f[5]>39 && f[5]<64 &&
           !f[46] && !f[48] && !f[49] && !f[56])strike(fieldSounds[6],f,4);
        if(!f[27])for(const [src,v] of voices)if(v.drip)src.stop();
        if(f[41]>=3.25 && last[41]<3.25)strike(horn,f,3);
        if(!f[27] || f[41]<0)for(const [src,v] of voices)if(v.horn)src.stop();
        if(f[17]>last[17])strike(reply,f,f[17]);
    }
    // Never acknowledge an undecoded, superseded or paused frame.
    if(playing && f[17] && (!same || f[17]!==last[17] || f[12]===last[12]))
        socket.send('shown '+f[15]+' '+f[17]);
    if(playing || !same)last=f;
    caption.textContent=firstPlayCaption(f,text);
    if(playing && notes)notes.sample(f,caption.textContent,performance.now());
    // A reset can be confirmed after pause. Do not start a new log, advance
    // the clock or sample story milestones while the player is paused.
    else if(notes?.runs && !same)notes.observeRun(f[15]);
    const notebook=!!f[49] && (f[44]<0 || f[44]>=(f[61]?15:f[55]?11.8:7));
    $('fieldnotes').hidden=!notebook;
    if(notebook){
        const n=f[45]|0;
        $('record').textContent=[
            f[21]?'船头  ·  已测绘菱形船徽':'船头  ·  待测绘',
            n&1?'门框  ·  九道身高刻痕和一枚小手印':'门框  ·  未拓录',
            n&2?'陶纺轮  ·  轴孔里留着一截蓝线':'陶器  ·  未收录',
            n&4?'石板  ·  织完这匹布，就带你去看船。':'石板  ·  未释读',
            f[55]?'旧居  ·  已复原窗下的织机':n===7?'回到旧居，按住 Q 复原织机。':'',
            f[54]||f[6]>=7.55&&f[27]?'工坊  /  '+['蓝靛','断齿','半幅布'].map((t,i)=>((f[54]>>i)&1?'◆ ':'◇ ')+t).join('　'):'',
            f[57]?'复原  ·  同一根经线上织着两种菱纹':f[54]===7?'在工坊按住 Q 复原传动。':'',
            f[58]?'第五泊位  ·  东岸住宅区，一名成人和一名儿童':'',
            f[61]?'第九枚菱纹，只织了一半。\n和工坊里留下的那一排，完全一样。':''
        ].filter(Boolean).join('\n');
        $('record').classList.toggle('complete',!!f[58]);
    }
    const reading=!notebook && f[40]===1 && f[35]>0;
    $('book').hidden=!reading;
    if(reading){
        $('lastSlip').classList.toggle('veil',f[35]===1);
        $('eta').textContent=f[35]===1?'封存':'明天';
    }
    $('help').textContent=f[60]?'检查点写入失败　·　正在重试':f[44]>=0?'片尾按住 J 查看日志　·　V 返回地表　·　R 重新开始':
        f[42]?'移动鼠标校准　·　松开 Q 收镜':f[27]?(f[29]>=8.1?
        'E 调查 / 攀爬　·　按住 J 查看日志　·　V 返回　·　Esc 暂停':
        'E 调水位　·　按住 F 合闸　·　V 返回　·　Esc 暂停'):f[19]===12?'移动鼠标校准　·　松开 Q 收镜':
        f[20]===2?'按住 Q 测绘　·　E 下船':
        f[23]>.05?'沿裂缝移动　·　可原路返回':
        f[12]>=0?
        'F 切换沙盘　·　移动或转向退出　·　R 重来':
        '移动鼠标环视　·　E 观察 / 敲钟　·　按住 F 跟船　·　C 平视　·　Esc 暂停';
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
    if(notes){notes.pause();$('export').hidden=notes.runs===0;}
    keys.clear();resetLook();send();
    if(document.pointerLockElement===view)document.exitPointerLock();
    if(ac)ac.suspend().catch(()=>{});
    body.classList.remove('playing');
    go.textContent='继续探索';
}
function begin(){
    if(go.disabled||playing)return;
    const fresh=blind && !resume;
    if(fresh){
        if($('consent').checked)notes=new TrialNotes(firstPlay.slice(-1));
        $('choice').hidden=true;
        if(isolated)waitReset=last[15];
    }
    playing=resume=true;
    body.classList.add('playing');
    startLook();
    send(0,+(waitReset!==null));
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
// Start/resume supplies the browser gesture. Use a single source at a time:
// relative mouse motion while locked, canvas coordinates everywhere else.
let point=null,armedAt=0,carryX=0,carryY=0;
function resetLook(){
    point=null;
    dx=dy=carryX=carryY=0;
}
function startLook(){
    resetLook();
    // Ignore the cursor warp some browsers emit when acquiring the lock.
    armedAt=performance.now()+50;
    if(!view.requestPointerLock)return;
    try{
        // Older implementations return void. Denial leaves hover look active.
        view.requestPointerLock()?.catch(()=>{});
    }catch{ /* Embedded browsers may prohibit pointer lock. */ }
}
document.addEventListener('pointerlockchange',()=>{
    resetLook();
    if(document.pointerLockElement===view){
        if(!playing){document.exitPointerLock();return;}
        armedAt=performance.now()+50;
    }else if(playing){
        // Esc is often consumed by the browser before keydown reaches us.
        pause();
    }
});
function look(x,y){
    if(!playing || performance.now()<armedAt)return;
    // Screen switches can generate a single synthetic, screen-sized delta.
    if(!Number.isFinite(x)||!Number.isFinite(y)||Math.abs(x)>240||Math.abs(y)>240)return;
    // Retain sub-unit motion across input ticks. Do not generate any motion
    // from a timer. UE handles small intentional corrections while tracking.
    carryX+=x*.84;
    carryY-=y*.84;
    const ix=Math.trunc(carryX),iy=Math.trunc(carryY);
    carryX-=ix;carryY-=iy;
    dx+=ix;dy+=iy;
}
document.addEventListener('mousemove',e=>{
    if(document.pointerLockElement===view)look(e.movementX,e.movementY);
});
view.addEventListener('pointermove',e=>{
    if(!playing || document.pointerLockElement || !e.isPrimary)return;
    if(e.pointerType!=='mouse' && !(e.buttons&1))return;
    const prev=point;
    point={id:e.pointerId,x:e.clientX,y:e.clientY};
    if(prev && prev.id===e.pointerId)look(e.clientX-prev.x,e.clientY-prev.y);
});
for(const name of ['pointerenter','pointerleave','pointercancel']){
    view.addEventListener(name,()=>{point=null;});
}
window.addEventListener('resize',()=>{
    if(!playing)return;
    resetLook();armedAt=performance.now()+50;
});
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
        // Arrow look can stop a ferry follow, but must not release the pressure lock.
        if(!last?.[27])keys.delete('KeyF');
        dx+=((e.code==='ArrowRight')-(e.code==='ArrowLeft'))*15;
        dy+=((e.code==='ArrowUp')-(e.code==='ArrowDown'))*11;
        send();return;
    }
    if(e.repeat)return;
    if(e.code==='KeyC'||e.code==='KeyR'){
        if(e.code==='KeyR'||!last?.[27])keys.delete('KeyF');
        resetLook();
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
                if(view.width!==img.width || view.height!==img.height){
                    view.width=img.width;view.height=img.height;
                }
                drawn=num;ctx.drawImage(img,0,0);
                if(frame[19]===12 && img.width===896){
                    ctx.save();ctx.translate(448,252);
                    ctx.strokeStyle=frame[21]?'#79e4ce':'#fbd491';
                    ctx.lineWidth=1.5;ctx.beginPath();ctx.arc(0,0,194,0,Math.PI*2);
                    ctx.moveTo(-68,0);ctx.lineTo(68,0);ctx.moveTo(0,-68);ctx.lineTo(0,68);
                    ctx.stroke();ctx.restore();
                }
                // Never show the preceding participant's last frame.
                if(waitReset!==null && frame[15]===waitReset){
                    // Reconnect before the first reset packet reached UE.
                    if(go.disabled){
                        go.disabled=false;go.textContent='继续探索';
                        body.classList.add('ready');
                    }
                    img.close();
                    return;
                }
                if(waitReset!==null){
                    waitReset=null;
                    $('stage').classList.remove('waiting');
                    last=null;
                }
                cue(frame,text);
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
