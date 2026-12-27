"use strict";
// The observer receives decoded frames only after opt-in. Keep a bounded,
// relative-time summary in this page. No network, cookies or persistent IDs.
class TrialNotes {
    constructor(group){
        this.group=group;
        this.at={};
        this.t=0;
        this.runs=0;
        this.previous=null;
        this.live=false;
    }
    pause(){this.live=false;}
    observeRun(epoch){
        if(epoch===this.epoch)return;
        this.epoch=epoch;
        this.runs++;
        if(this.runs>1 && this.at.restart===undefined)this.at.restart=Math.round(this.t*10)/10;
    }
    sample(f,caption,now){
        if(this.live)this.t+=Math.min(0.65,Math.max(0,(now-this.previous)/1000));
        this.live=true;
        this.previous=now;
        const at=this.at;
        const mark=(key,on)=>{if(on && at[key]===undefined)at[key]=Math.round(this.t*10)/10;};
        this.observeRun(f[15]);
        const deep=!!f[27];
        mark('preview',deep && f[33]);
        if(deep && f[33])return;
        mark('innerBell',!deep && f[12]>=0);
        mark('chart',!deep && f[18]>.95);
        // A dropped card must not be inferred from a later frame of the show.
        mark('surfaceCard',!deep && f[12]>=16.6 && (caption.startsWith('地表测绘完成') ||
            (caption.includes('第一章') && caption.endsWith('完'))));
        mark('firstLiftHint',!deep && caption.includes('升降台'));
        mark('chartExit',!deep && at.chart!==undefined && f[18]===0 && f[12]>=0);
        mark('liftReady',!deep && caption.includes('乘升降台'));
        mark('descent',deep);
        mark('city',deep && f[5]>=23);
        mark('gate',deep && f[29]>=8.1);
        mark('home',deep && f[5]>=61 && f[5]<=74.95 && f[6]<7.55);
        mark('promise',deep && caption.includes('织完这匹布'));
        mark('homeRebuilt',deep && f[55]);
        mark('mill',deep && f[5]>62.6 && f[5]<75 && f[6]>=7.55 && f[6]<19);
        mark('millRebuilt',deep && f[57]);
        mark('bothRebuilt',deep && f[55] && f[57]);
        mark('ledger',deep && f[35]===2);
        mark('signal',deep && f[44]>=0);
        mark('ninthShown',deep && f[61] && caption.includes('第九枚菱纹'));
        mark('ending',deep && caption.includes('本章完'));
        mark('journalAtEnd',deep && f[49] && caption.includes('本章完'));
    }
    report(){
        const {innerBell,descent}=this.at;
        const uninterrupted=this.runs===1 && this.at.preview===undefined;
        const interval=uninterrupted && descent>=innerBell?Math.round((descent-innerBell)*10)/10:null;
        return {version:'0.10.0-preview.1',group:this.group,activeSeconds:Math.round(this.t*10)/10,
            runs:this.runs,uninterrupted,secondsToDescent:interval,firstSeenSeconds:{...this.at}};
    }
}
if(typeof module!=='undefined')module.exports=TrialNotes;
