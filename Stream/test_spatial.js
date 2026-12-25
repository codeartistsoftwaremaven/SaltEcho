'use strict';
// Exercise the browser mixer at the two in-world reply positions.
const vm=require('node:vm'),fs=require('node:fs'),assert=require('node:assert/strict');
const element={addEventListener(){},getContext(){},classList:{add(){},remove(){}}};
const document={...element,body:element,getElementById:()=>element};
const client={document,window:element,WebSocket:class{},location:{},setInterval(){},TextDecoder};
vm.runInNewContext(fs.readFileSync(__dirname+'/game.js','utf8'),client);
const sample=(yaw,x=94,y=31)=>[0,0,0,yaw,0,x,y];
const {placement}=client;
const left=placement(sample(0),118,21,28),right=placement(sample(0),118,41,28);
assert(left.pan<-.30 && right.pan>.30 && Math.abs(left.pan+right.pan)<1e-7);
for(const y of [21,41]){
    const a=placement(sample(-180),118,y,28);
    assert(Math.abs(placement(sample(0),118,y,28).pan+a.pan)<1e-6);
    let last=a.pan;
    for(let yaw=-179;yaw<=180;yaw++){
        const {pan,level}=placement(sample(yaw),118,y,28);
        assert(Math.abs(pan-last)<.016 && level===1);
        last=pan;
    }
    assert(Math.abs(last-a.pan)<1e-6);
}
assert.equal(placement(sample(15),94,31,5).pan,0);
assert(placement(sample(90,0,31),94,31,5).level<.07);
console.log('PASS: two galleries, inverted heading, seamless yaw, centre and distance');

// The frame clock may skip the exact horn time or present it twice.
const sounds=[];
client.strike=(buffer,frame,index)=>sounds.push(index);
vm.runInNewContext('playing=true',client);
const f=Array(45).fill(0);
f[27]=1;
for(const t of [-1,1.61,3.24,3.91,3.91,4.3]){
    f[41]=t;
    client.cue(f.slice(),'');
}
assert.deepEqual(sounds,[3]);
const pier=sample(0,93.6,3.65);
assert(placement(pier,91.5,15.9,14).pan>.8);
assert(Math.abs(placement(sample(100,93.6,3.65),91.5,15.9,14).pan)<.02);
console.log('PASS: one horn across delayed frames, right-side arrival and turn to face it');

// Duplicate decoded frames must not replay a footfall, clasp or exhalation.
const steps=[];
client.fakeMixer={
    createBufferSource(){return {playbackRate:{},connect(n){return n;},start(){steps.push(this.buffer);}};},
    createGain(){return {gain:{},connect(){},disconnect(){}};}
};
vm.runInNewContext('ac=fakeMixer;fieldSounds.push(null,1,2,3,4)',client);
const motion=Array(54).fill(0);
motion[41]=-1;
client.cue(motion.slice(),'');
for(let id=1;id<=4;++id){
    motion[50]=motion[51]=id;
    client.cue(motion.slice(),'');
    client.cue(motion.slice(),'');
}
assert.deepEqual(steps,[1,2,3,4]);
console.log('PASS: single playback of all four field sounds on repeated frames');
