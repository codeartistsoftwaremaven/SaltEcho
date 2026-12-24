const figure=document.querySelector('figure');
const split=figure.querySelector('input');
split.oninput=()=>figure.style.setProperty('--split',split.value+'%');
const notes={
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
