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
