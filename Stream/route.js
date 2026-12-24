const sites=[
['flat','退水后的盐湖','从雪山下的巨门往右看。那几根露出盐壳的木头，曾是货船的肋骨。'],
['boards','三道白痕','绕到靠近铜钟的一侧，走近带有三道白痕的断板。按 E 抓住船沿。'],
['mantle','翻上断板','测绘员会沿踏木攀上高出湖床 2.2 米的船头。途中可以转动视角。'],
['bow','船头瞭望','顺着断桅朝前看。水位标就在远处，但它背后的航道仍被石屏挡着。'],
['fix','记录船徽','按住 Q，将十字线移到帆船中央，稳住约半秒。镜圈变成青色后松开 Q，按 E 下船。'],
['glint','渡船转弯','在巨门前按 E 拉钟绳。按住 F 跟船，留意水位标上的船徽何时亮起。'],
['split','旧闸裂缝','绕过石屏后沿航道左侧前进，贴近有船徽的裂口。保持向前移动即可侧身穿过。'],
['reveal','船坞深处','第二口钟就在前方。走近，拉一次钟绳，然后等一等。']
];
const el=id=>document.getElementById(id);
const imagePath=name=>'/proof/041/'+name+'.jpg';
const nav=document.querySelector('nav');
const items=sites.map(([name,label])=>{
    const a=document.createElement('a'),img=new Image();
    img.src=imagePath(name);img.alt='';a.href='#'+name;
    a.append(img,label);nav.append(a);return a;
});
let current=0;
function show(){
    current=Math.max(0,sites.findIndex(s=>s[0]===location.hash.slice(1)));
    const [name,label,note]=sites[current];
    el('link').href=el('photo').src=imagePath(name);
    el('photo').alt=label;
    el('title').textContent=label;
    el('count').textContent='0'+(current+1)+' / 08';
    el('note').textContent=note;
    items.forEach((a,i)=>a.setAttribute('aria-current',String(current===i)));
}
function move(delta){location.hash=sites[(current+delta+sites.length)%sites.length][0];}
el('prev').onclick=()=>move(-1);
el('next').onclick=()=>move(1);
addEventListener('keydown',e=>{
    if(!e.altKey && !e.metaKey && !e.ctrlKey && ['ArrowRight','ArrowLeft'].includes(e.key)){
        e.preventDefault();move(e.key==='ArrowRight'?1:-1);
    }
});
addEventListener('hashchange',show);
show();
