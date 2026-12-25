const deep=location.pathname==='/city';
const quarter=location.pathname==='/quarter';
const berth=location.pathname==='/berth';
const field=location.pathname==='/field';
const mill=location.pathname==='/mill';
const shuttle=location.pathname==='/shuttle';
const sites=shuttle?[
['revive','最后一梭','在工坊按住 Q。先看铜轮，再顺着亮起的传动带找到织机上的梭子。'],
['hall','一线靛蓝','穿过旧居侧门。地上的蓝线穿过水洼，一直伸到织机脚下。'],
['indigo','染池','两口池子里只剩下一口还积着蓝水。'],
['drive','断齿','齿轮的断口朝外。它是怎样停下来的？'],
['textile','布边','找到那两枚大小不同的菱纹，再看它们下方的金线。'],
['beat','打纬','梭子抵达另一端，筘往前一拍。听声音，下一梭就要来了。'],
['manifest','东岸的乘客','复原过旧居，再去第五泊位锁定船徽，仪器能读出两条登船记录。'],
['ninth','第九枚菱纹','两处织机都亲自复原过，仪器就能比对布边。按住 J 翻看这次发现。']
]:mill?[
['hall','东岸织造工坊','织机停了，水面上还飘着一截蓝线。'],
['passage','旧居的侧门','在陶罐架对面找一扇镶着铜条的窄门。调查完旧居的三条线索，记得先按住 Q。'],
['indigo','池沿的蓝靛','进入工坊往左看。两口染池，只有一口还留着颜色。'],
['drive','断裂的铜轮','另一侧的传动铜轮缺了几颗齿。断齿散落在脚边。'],
['textile','半幅布','走到巨型织机跟前，记录布边上的两种菱纹。'],
['revive','最后一梭','记录三处证据后，在工坊按住 Q，看看断裂的装置如何重新转动。'],
['blue','蓝色的布','复原过旧居织机，再从泊位观察船身，注意桅杆一侧的布。'],
['manifest','一大一小','锁定进港信号，读完测绘仪的比对记录。']
]:field?[
['hang','握住渠沿','断渠下按 E，在拉起身体前按住 A 或 D。到达两侧墙根会停住，松手翻上去。'],
['marks','水下的住宅','沿引水渠往前，注意左侧的门框。接近后按 E，可以俯身拓录刻痕。'],
['jamb','手印','最上面一道刻痕旁有一只小手。这是第一份调查记录。'],
['kneel','陶器架','走进水中，在左边架子前按 E。调查时移动即可取消，稍后可以再试。'],
['whorl','陶纺轮','小圆片的轴孔里留着一截蓝线。等调查完成，把纺轮收录到考古日志。'],
['brush','石板下的字','走到对面案台旁按 E。盐霜剥落后，看看留下的是谁的约定。'],
['notes','考古日志','按住 J 查看记录。三件线索的调查顺序不限，略过旧居也能抵达泊位。'],
['loom','复原织机','集齐三条记录后，在旧居内按住 Q。窗下出现了一架旧织机。松手回到原视角。']
]:berth?[
['hang','断渠悬挂','在断渠下按 E，抓牢铜边前按住 A 或 D 横移，松手翻上渠顶。'],
['marks','门框上的刻痕','穿过积水前看向门左侧。几道小刻痕一道比一道高，最后一道停在腰间。'],
['entry','返航簿','在登记所左侧按 E 展开铜简。只要还在案台旁，第二次按 E 就能读到末页。'],
['opening','第五枚船牌','读完末页，走到右侧的锁眼前按 E。等水门打开，沿石阶一直往上走。'],
['tomorrow','空泊位','脚下没有船。抬头看巨环，再转向右侧的系船桩。'],
['wake','逆水的浪','注意水纹和两根缆绳。汽笛从地下水道的尽头传来。'],
['sight','测绘镜中的轮廓','按住 Q，移动鼠标把十字线对准桅杆上的金色菱形。松开 Q 能回到原来的视角。'],
['inbound','进港信号','保持稳定，直到镜圈合拢。返航簿上的日期，和测绘仪收到的信号吻合了。']
]:quarter?[
['lettering','手电下的石刻','侧身时转向岩壁，稍稍压低光束，等视野里出现完整的水纹。直行穿过裂缝也可以。'],
['basin','停在黑暗里的城区','调整水位，按住 F 合闸。近岸的灯依次亮起，倾斜的楼群却没有回应。'],
['steps','退水石梯','等最后一圈灯亮，闸台右侧的铜栏会沉入地下。沿石梯向水面走。'],
['pull','翻越断渠','走到白色的盐痕前按 E，测绘员会抓住铜箍翻上引水渠。站到另一侧也能沿原路退回。'],
['house','水中的家','水已经没过门槛。桌子上的陶器散落着，门框上还留着身高的刻痕。'],
['ledger','返航簿','来到登记所左侧的案台。按 E 阅读前四枚船牌，再按一次翻到末页。'],
['seal','铜闸锁','到门右侧寻找船徽。读完末页，按 E 把船牌放进锁眼。'],
['tomorrow','第五泊位','穿过水门走到泊位尽头。抬起头，从这里看清那枚最初在盐湖见过的船徽。']
]:deep?[
['corner','断板外沿','从踏木边靠近铜边，按 E。测绘员会先错开踏木，再抓住船沿。'],
['fixlow','校准测绘镜','按住 Q，把船徽移入十字线。即使上船前一直低头，也可以继续向下微调。'],
['plates1','铜片上的盐痕','在旧闸裂缝转向左墙。光线打在铜面上，最右边那一格却没有反光。'],
['runes','山腹石刻','开场按 V 进入山腹，也可以等第一章字幕结束，在内钟旁按 E 下行。侧身时转向左壁，数一数水纹。'],
['opening','走出裂缝','沿着青色微光往前走。越过最后一道岩壁，镜头会缓缓拉远，你可以随时转头。'],
['gate','崖边的青铜闸','走到闸台前。按 E 逐档调水位，等浮标停稳后，按住 F 尝试合闸。'],
['wave','近岸亮起','最靠近崖边的窗先亮了。沿着水面往深处看，灯火正一排排向前传。'],
['city','失落之城','水面尽头的巨环上，出现了和水位标一样的船徽。按 V 可以回到下行前的位置。']
]:[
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
const imagePath=name=>'/proof/'+(shuttle?'091/':mill?'090/':field?'080/':berth?'070/':quarter?'060/':deep?'050/':'041/')+name+'.jpg';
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
