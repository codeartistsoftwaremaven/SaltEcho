const figure=document.querySelector('figure');
const split=figure.querySelector('input');
split.oninput=()=>figure.style.setProperty('--split',split.value+'%');
const notes={
    shore:'盐滩起点。向左看断拱，向右看陷在盐壳里的货船。',
    pass:'回响第 8 秒。跟着渡船看右侧岩壁后的旧航道。',
    hall:'走进船坞。墙后的货廊已经坍塌，船徽的第五格依旧空着。',
    signal:'第二声之后，观察右岸船徽下方的空位。',
    chart:'平视与俯视。经过船坞的那段航线，终点还在山里。',
    harbor:'拖动分隔线，比较同一机位的新旧古港。',
    kit:'近看测绘包上的绑带、图筒与探杆。',
    bearers:'两名搬运工，一根扁担。记住右侧的船形。',
    bend:'回响第 8 秒。注意船帆与水面之间的明暗差异。',
    rocks:'沿崖脚寻找带有船徽的水位标。',
    dock:'第二声回应过后，两块船形刻记都亮了。'
};
const tabs=Array.from(document.querySelectorAll('button[data-place]'));
function showPlace(){
    const active=tabs.find(tab=>tab.dataset.place===location.hash.slice(1))||tabs[0];
    const place=active.dataset.place;
    const current=place==='signal' || place==='chart';
    const native=['shore','pass','hall'].includes(place);
    const labels=figure.querySelectorAll('b');
    labels[0].textContent=current?'v0.3.0 · 预览一':'v0.2.2';
    labels[1].textContent=current?'v0.3.1':'v0.3.0 · 预览一';
    document.getElementById('mode').textContent=(place==='chart'?'两种机位':'同机位')+' · CPU 软件预览 · 896 × 504';
    if(native){
        labels[0].textContent='v0.3.1';
        labels[1].textContent='v0.4.0 · 预览';
        document.getElementById('mode').textContent=(place==='shore'?'同机位':'相近机位')+' · UE5 Vulkan · 1280 × 720';
    }
    for(const tab of tabs)tab.setAttribute('aria-pressed',String(tab===active));
    document.getElementById('caption').textContent=notes[place];
    for(const [id,version] of [['old','old'],['after','new']]){
        const img=document.getElementById(id);
        img.alt=active.textContent.slice(2).trim()+(id==='old'?'，旧版':'，新版');
        const src='/proof/'+place+'-'+version+'.jpg';
        if(img.getAttribute('src')!==src)img.src=src;
    }
}
for(const tab of tabs)tab.onclick=()=>{ location.hash=tab.dataset.place; };
window.addEventListener('hashchange',showPlace);
showPlace();
