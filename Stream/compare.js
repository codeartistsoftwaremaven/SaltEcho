const figure=document.querySelector('figure');
const split=figure.querySelector('input');
split.oninput=()=>figure.style.setProperty('--split',split.value+'%');
const notes={harbor:'拖动分隔线，观察盐壳积水、门拱和系船环。',bend:'回响第 8 秒。注意船帆与水面之间的明暗差异。',dock:'船坞的顶光从钟架上方落下，照亮了沙盘边缘。'};
const tabs=document.querySelectorAll('button[data-place]');
for(const tab of tabs)tab.onclick=()=>{
    const place=tab.dataset.place;
    for(const b of tabs)b.setAttribute('aria-pressed',String(b===tab));
    document.getElementById('caption').textContent=notes[place];
    document.getElementById('old').src='/proof/'+place+'-old.jpg';
    document.getElementById('after').src='/proof/'+place+'-new.jpg';
};
