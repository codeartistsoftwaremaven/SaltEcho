'use strict';
// Exercise the real client through DOM events and inspect its wire packets.
const assert=require('node:assert/strict');
const fs=require('node:fs'),vm=require('node:vm');
const {EventEmitter}=require('node:events');
function target(){
    const t=new EventEmitter();
    t.addEventListener=t.on;
    return t;
}
const view=target(),go={},body={classList:{add(){},remove(){}}};
view.getContext=()=>({});
const window=target(),document=target();
document.body=body;
document.getElementById=id=>({go,view})[id]||{};
let tick,packet,now=0,locks=0;
class WebSocket {
    static OPEN=1;
    readyState=1;
    send(msg){packet=JSON.parse(msg);}
}
function lock(element){
    document.pointerLockElement=element;
    document.emit('pointerlockchange');
}
view.requestPointerLock=()=>{locks++;lock(view);};
document.exitPointerLock=()=>lock(null);
const client={
    window,document,WebSocket,location:{host:'localhost'},TextDecoder,
    performance:{now:()=>now},setInterval(fn,ms){if(ms===33)tick=fn;}
};
vm.runInNewContext(fs.readFileSync(__dirname+'/game.js','utf8'),client);
const move=(x,y)=>document.emit('mousemove',{movementX:x,movementY:y,buttons:0});
const hover=(x,y)=>view.emit('pointermove',{pointerId:1,isPrimary:true,
    pointerType:'mouse',clientX:x,clientY:y,buttons:0});
const key=code=>window.emit('keydown',{code,preventDefault(){}});
function check(x=0,y=0,mask=0){
    tick();
    assert.deepEqual(packet.slice(0,4),[1,mask,x,y]);
}
go.onclick();
assert.equal(locks,1);
move(100,70);
check();
now+=60;
for(const sign of [1,-1]){
    for(let i=0;i<120;i++){
        hover(100+sign*i,50); // dual delivery under lock must not double-count
        move(50*sign,0);
        check(42*sign);
    }
}
move(0,25);check(0,-21);
move(0,-25);check(0,21);
move(900,-600);check();
for(let i=0;i<100;i++)check();
key('KeyW');
move(40,0);
lock(null); // Esc may be handled entirely by the browser
assert.deepEqual(packet,[0,0,0,0,0,0]);
move(40,40);
go.onclick();now+=60;
check();
move(-25,0);check(-21);
window.emit('blur');
assert.equal(document.pointerLockElement,null);
assert.equal(packet[0],0);
view.requestPointerLock=()=>{throw Error('unsupported');};
go.onclick();now+=60;
hover(15,10);check();
hover(65,35);check(42,-21);
view.emit('pointerleave');
hover(300,90);check();
hover(900,90);check();
hover(875,90);check(-21);
window.emit('resize');now+=60;
hover(650,400);check();
key('ArrowRight');
assert.equal(packet[2],15);
key('KeyQ');check(0,0,64);
window.emit('keyup',{code:'KeyQ'});check();
// Keyboard look and recenter keep a continuous F hold in the basin only.
for(const deep of [0,1]){
    const state=Array(62).fill(0);
    state[27]=deep;
    client.cue(state,'');
    for(const code of ['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','KeyC','KeyR']){
        key('KeyF');check(0,0,32);
        key(code);
        window.emit('keyup',{code});
        const mask=deep && code!=='KeyR'?32:0;
        for(let i=0;i<40;i++)check(0,0,mask);
        window.emit('keyup',{code:'KeyF'});check();
    }
}
key('KeyP');
assert.equal(packet[0],0);
console.log('PASS: lock, unpressed turns, no duplicate input, pause/resume, hover fallback, reentry, resize and pressure lock');
