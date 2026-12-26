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
const steps=[],sources=[];
client.fakeMixer={
    createStereoPanner(){
        const p={pan:{},connect(n){return n;},disconnect(){}};
        sources.push(p);
        return p;
    },
    createBufferSource(){return {playbackRate:{},connect(n){return n;},start(){steps.push(this.buffer);}};},
    createGain(){return {gain:{},connect(){},disconnect(){}};}
};
vm.runInNewContext('ac=fakeMixer;fieldSounds.push(null,1,2,3,4,5,6)',client);
const motion=Array(54).fill(0);
motion[0]=68.75;motion[1]=11;motion[3]=90;motion[41]=-1;
client.cue(motion.slice(),'');
for(let id=1;id<=6;++id){
    motion[50]=motion[51]=id;
    client.cue(motion.slice(),'');
    client.cue(motion.slice(),'');
}
assert.deepEqual(steps,[1,2,3,4,5,6]);
assert.equal(sources.length,2);
assert(Math.abs(sources[0].pan.value)<.001 && sources[1].pan.value<-.8);
console.log('PASS: single playback of all six field sounds on repeated frames');

// The notebook follows the current stream, including a return to the surface.
// A page from the register must not cover the notebook or leak into preview.
const overlays={};
document.getElementById=id=>overlays[id]??={classList:{toggle(){}}};
const pages=Array(62).fill(0);
pages[27]=1;pages[40]=1;pages[35]=2;pages[44]=-1;pages[45]=7;pages[49]=1;
client.cue(pages.slice(),'');
assert.equal(overlays.fieldnotes.hidden,false);
assert.equal(overlays.book.hidden,true);
assert.match(overlays.record.textContent,/按住 Q/);
assert.doesNotMatch(overlays.record.textContent,/一名儿童/);
pages[54]=7;pages[55]=1;pages[57]=1;pages[58]=1;
client.cue(pages.slice(),'');
assert.match(overlays.record.textContent,/一名成人和一名儿童/);
assert.match(overlays.record.textContent,/◆ 半幅布/);
assert.doesNotMatch(overlays.record.textContent,/第九枚/);
pages[61]=1;pages[44]=7;
client.cue(pages.slice(),'');
assert.equal(overlays.fieldnotes.hidden,true);
pages[44]=15.2;
client.cue(pages.slice(),'');
assert.equal(overlays.fieldnotes.hidden,false);
assert.match(overlays.record.textContent,/第九枚菱纹，只织了一半。\n和工坊里留下的那一排，完全一样。/);
pages[44]=-1;pages[49]=0;
client.cue(pages.slice(),'');
assert.equal(overlays.fieldnotes.hidden,true);
assert.equal(overlays.book.hidden,false);
console.log('PASS: notebook clues, provenance and register exclusion');

const canal=Array(62).fill(0);
canal[27]=1;canal[5]=53;canal[6]=3.8;canal[41]=canal[44]=-1;
for(const t of [21.8,22.1,22.1,32.9,33.1,43.8,44,55]){
    canal[29]=t;canal[49]=+(t===33.1);
    client.cue(canal.slice(),'');
}
assert.deepEqual(sounds,[3,4,4]);
console.log('PASS: canal ambience, journal silence, stalled and duplicate frames');
