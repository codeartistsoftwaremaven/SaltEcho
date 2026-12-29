'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const js=fs.readFileSync(__dirname+'/game.js','utf8');
const library=fs.readFileSync(__dirname+'/index.html','utf8');
const count=(library.match(/<div id="tools">.*?<span id="status">/)[0].match(/<a /g)||[]).length;
assert(count>0 && library.includes('<div id="eyebrow">SALT ECHO'));
const ending='第一章  ·  最后一班渡船     完',map='F　切换沙盘视角',lift='E　乘升降台下行　·　F　查看沙盘';
for(const search of ['','?firstplay=A','?firstplay=B','?firstplay=other']){
    const elements={},element={addEventListener(){},getContext(){},classList:{add(){},remove(){}}};
    const links=Array.from({length:count},()=>({remove(){this.removed=true;}}));
    const title=library.match(/<div id="eyebrow">([^<]+)/)[1]+' · UE5 GPU';
    const document={...element,body:element,getElementById:id=>elements[id]??={...element,firstChild:{nodeValue:title}},
        querySelectorAll(selector){assert.equal(selector,'#tools a');return links;}};
    const client={document,window:element,WebSocket:class{},location:{search},setInterval(){},TextDecoder};
    vm.runInNewContext(js,client);
    const guided=search==='?firstplay=B',blind=guided||search==='?firstplay=A';
    assert.equal(links.filter(l=>l.removed).length,blind?count:0);
    if(blind){
        assert(!/[VL]/.test(elements.chapter.textContent));
        assert(!/最后一梭|第一章试玩版/.test(elements.eyebrow.firstChild.nodeValue));
        assert(elements.eyebrow.firstChild.nodeValue.includes('GPU'));
    }
    const f=Array(62).fill(0);
    f[44]=-1;f[18]=1;
    function show(t,text){
        f[12]=t;client.cue(f.slice(),text);
        return elements.caption.textContent;
    }
    assert.equal(show(4,map),map);
    assert.equal(show(17,ending).includes('升降台'),guided);
    assert.equal(show(60,map).includes('升降台'),guided);
    const survey='地表测绘完成。内钟旁，还有一座通往地下的升降台。';
    const close='F　收起沙盘，查看内钟旁的升降台';
    assert.equal(show(17,survey),search==='?firstplay=A'?ending:survey);
    assert.equal(show(60,close),search==='?firstplay=A'?map:close);
    f[18]=0;assert.equal(show(60,lift),lift);
    f[27]=1;f[18]=1;
    assert.equal(show(60,map),map);
    assert.equal(show(60,'第五泊位　 /　 本章完　　 J　日志　　 V　返回地表'),'第五泊位　 /　 本章完　　 J　日志　　 V　返回地表');
}
console.log('PASS: regular, firstplay A/B and unknown entry. Chart prompts, lift and underground ending.');

const {Blob}=require('node:buffer');
const TrialNotes=require('./firstplay.js');
const notes=new TrialNotes('B');
const frame=Array(62).fill(0);
frame[44]=-1;
notes.sample(frame,'',0);
notes.sample(frame,'升降台',450);
notes.pause();
frame[27]=1;
notes.sample(frame,'',30450);
assert.equal(notes.report().secondsToDescent,.5);
frame[5]=68;frame[6]=4;frame[45]=7;
notes.sample(frame,'',30550);
assert(!('promise' in notes.at));
notes.sample(frame,'「织完这匹布，就带你去看船。」',30650);
frame[55]=1;frame[6]=13;
notes.sample(frame,'',30750);
frame[57]=1;frame[61]=1;frame[44]=1;
notes.sample(frame,'',30850);
assert(!('ninthShown' in notes.at));
notes.sample(frame,'第九枚菱纹，只织了一半。',30950);
frame[49]=1;frame[44]=16;
notes.sample(frame,'第五泊位　 /　 本章完',31050);
assert.deepEqual(Object.keys(notes.at),['innerBell','firstLiftHint','descent','city','home',
    'promise','homeRebuilt','mill','millRebuilt','bothRebuilt','signal','ninthShown','ending','journalAtEnd']);
assert.equal(notes.report().activeSeconds,1.1);
frame[15]++;
notes.sample(frame,'',32000);
assert.equal(notes.report().secondsToDescent,null);
assert.equal(notes.report().uninterrupted,false);
frame[33]=1;
const skipped=new TrialNotes('A');
skipped.sample(frame,'第五泊位　 /　 本章完',500);
assert.deepEqual(skipped.at,{preview:0});
assert.equal(skipped.report().uninterrupted,false);
assert.equal(skipped.report().version,'0.16.0');
assert.deepEqual(Object.keys(skipped.report()),['version','group','activeSeconds','runs',
    'uninterrupted','secondsToDescent','firstSeenSeconds']);
console.log('PASS: frame milestones, opt-in report schema, pause timing, preview and restart exclusion');

for(const [group,card] of [['A',ending],['B','地表测绘完成。内钟旁，还有一座通往地下的升降台。']]){
    const screen=Array(62).fill(0);
    screen[44]=-1;
    const skippedCard=new TrialNotes(group),recorded=new TrialNotes(group);
    screen[12]=16;
    skippedCard.sample(screen,'第五艘船，现在在哪里？',0);
    screen[12]=17;
    recorded.sample(screen,card,100);
    assert.equal(recorded.at.surfaceCard,0);
    screen[12]=22;
    skippedCard.sample(screen,group==='A'?map:'F　收起沙盘，查看内钟旁的升降台',6000);
    assert(!('surfaceCard' in skippedCard.at));
}

async function privateRun(consent){
    let ws,blob,now=321;
    const events={};
    const window={addEventListener(name,fn){events[name]=fn;}};
    const packets=[],nodes={},classes=new Set();
    const element={addEventListener(){},getContext(){return {drawImage(){}};},
        classList:{add(x){classes.add(x);},remove(x){classes.delete(x);},toggle(){}}};
    const document={...element,body:element,querySelectorAll:()=>[],createElement:()=>({click(){}}),
        getElementById:id=>nodes[id]??={...element,hidden:true,dataset:{private:'1'},firstChild:{nodeValue:'SALT ECHO'}}};
    class WebSocket{
        constructor(){ws=this;this.readyState=1;}
        send(x){if(x.startsWith('['))packets.push(JSON.parse(x));}
    }
    WebSocket.OPEN=1;
    const client={location:{search:'?firstplay=B'},window,document,WebSocket,TextDecoder,Blob,
        URL:{createObjectURL(b){blob=b;}},performance:{now:()=>now},setTimeout(){},setInterval(){},
        createImageBitmap:async()=>({width:1280,height:720,close(){}})};
    vm.runInNewContext(fs.readFileSync(__dirname+'/firstplay.js','utf8'),client);
    vm.runInNewContext(js,client);
    async function show(epoch,answer=-1){
        const f=Array(62).fill(0);f[15]=epoch;f[12]=answer;f[44]=-1;
        const data=Buffer.from('  '+f.join(' ')+'|test-only');
        data.writeUInt16LE(data.length-2,0);
        await ws.onmessage({data:Uint8Array.from(data).buffer});
    }
    nodes.go.disabled=true;
    await show(7);
    document.getElementById('consent').checked=consent;
    nodes.go.onclick();
    assert.equal(packets[packets.length-1][5],1);
    await show(7);
    assert(classes.has('waiting'));
    // A pause before the first fresh frame cannot produce a runs=0 export.
    client.pause();
    assert(nodes.export.hidden);
    nodes.export.onclick();
    assert.equal(blob,undefined);
    nodes.go.onclick();
    await show(8);
    assert(!classes.has('waiting'));
    client.pause();
    assert.equal(nodes.export.hidden,!consent);
    nodes.go.onclick();
    assert.equal(packets[packets.length-1][5],0);
    client.pause();
    nodes.export.onclick();
    assert.equal(!!blob,consent);
    if(blob){
        const report=JSON.parse(await blob.text());
        assert.deepEqual(report.firstSeenSeconds,{});
        assert.equal(report.runs,1);
        assert.equal(report.group,'B');
    }

    // R can reach the engine before P, with the new frame arriving after P.
    nodes.go.onclick();
    await show(8,0);
    now+=300;
    await show(8,.3);
    events.keydown({code:'KeyR',preventDefault(){}});
    assert.equal(packets[packets.length-1][5],1);
    events.keydown({code:'KeyP'});
    now+=30000;
    await show(8,.4);
    nodes.export.onclick();
    if(consent)assert.equal(JSON.parse(await blob.text()).runs,1);
    await show(9);
    await show(9);
    nodes.export.onclick();
    if(!consent){assert.equal(blob,undefined);return;}
    const paused=JSON.parse(await blob.text());
    assert.equal(paused.runs,2);
    assert.equal(paused.uninterrupted,false);
    assert.equal(paused.activeSeconds,.3);
    assert.deepEqual(paused.firstSeenSeconds,{innerBell:0,restart:.3});
    nodes.go.onclick();
    await show(9);
    client.pause();
    nodes.export.onclick();
    assert.deepEqual(JSON.parse(await blob.text()),paused);
}
Promise.all([privateRun(true),privateRun(false)]).then(()=>
    console.log('PASS: blind first frame, new session, resume, private JSON export or no data without consent')
).catch(error=>{console.error(error);process.exitCode=1;});

{
    const visit=(obs,epoch,x,y,z,deep=0,preview=0)=>{
        const f=new Array(65).fill(0);
        f[5]=x; f[6]=y; f[7]=z; f[12]=-1; f[15]=epoch; f[27]=deep; f[33]=preview;
        obs.sample(f,'',100);
    };
    const test=new TrialNotes('B');
    visit(test,1,18.75,-32.88,.94);
    visit(test,1,24.25,-32.88,10.49,1);
    assert.equal(test.at.quayDeck,undefined);
    visit(test,1,-4,-29,2.25);
    visit(test,1,18.75,-32.88,10.49);
    visit(test,2,24.25,-32.88,10.49);
    assert.equal(test.at.quayStair,0);
    assert.equal(test.at.quayDeck,0);
    assert.equal(test.at.quayTally,0);
    assert.equal(test.at.quayBowl,undefined);
    const preview=new TrialNotes('A');
    visit(preview,1,0,0,0,1,1);
    visit(preview,1,24.25,-32.88,10.49);
    assert.equal(preview.at.quayBowl,undefined);
}
