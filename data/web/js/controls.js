/* SPDX-License-Identifier: GPL-3.0-or-later
   Local form controls. No CDN, native picker popups or window dialogs. */
'use strict';
const uiEscape=v=>String(v??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[c]);
const uiChevron='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="m7 10 5 5 5-5"/></svg>';
const uiCheck='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="m5 12 4 4L19 6"/></svg>';
const uiPad=n=>String(n).padStart(2,'0');
let uiOpen=null;
function uiSelectMarkup(id,opts,selected,label){
  const found=opts.find(o=>String(o[0])===String(selected)),chosen=found||opts[0]||['','—'];
  return '<span class="select-shell"><select id="'+uiEscape(id)+'" name="'+uiEscape(id)+'" hidden tabindex="-1" aria-hidden="true">'+opts.map(([v,n])=>'<option value="'+uiEscape(v)+'" '+(String(v)===String(chosen[0])?'selected':'')+'>'+uiEscape(n)+'</option>').join('')+'</select><button id="'+uiEscape(id)+'-control" type="button" class="select-trigger" data-select="'+uiEscape(id)+'" aria-label="'+uiEscape(label)+'" aria-haspopup="listbox" aria-expanded="false"><span class="select-label">'+uiEscape(chosen[1])+'</span>'+uiChevron+'</button></span>';
}
function uiSetValue(id,v,notify=true){
  const el=document.getElementById(id);if(!el)return;
  if(el.type==='checkbox')el.checked=!!v;else el.value=String(v);
  if(notify){el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}))}
  uiSyncControl(el);
}
function uiSyncControl(el){
  const trigger=document.querySelector('[data-select="'+CSS.escape(el.id)+'"]');
  if(trigger){trigger.querySelector('.select-label').textContent=el.selectedOptions?.[0]?.textContent||'—';trigger.setAttribute('aria-description',el.selectedOptions?.[0]?.textContent||'—');trigger.disabled=el.disabled||!!el.closest('fieldset[disabled]')}
  const swatch=document.querySelector('[data-color="'+CSS.escape(el.id)+'"]');
  if(swatch){const c=/^#[0-9a-f]{6}$/i.test(el.value)?el.value:'#91b8ff';swatch.querySelector('.swatch').style.setProperty('--swatch',c);swatch.querySelector('.color-value').textContent=c.toUpperCase()}
}
function uiCompositeMarkup(id,type,v,label){
  if(type==='time'){
    const [h,m]=String(v||'00:00').split(':').map(Number);
    const hours=Array.from({length:24},(_,n)=>[n,uiPad(n)]),minutes=Array.from({length:60},(_,n)=>[n,uiPad(n)]);
    return '<div class="composite-control" data-composite="'+id+'" data-kind="time"><input type="hidden" id="'+id+'" name="'+id+'" value="'+uiPad(h||0)+':'+uiPad(m||0)+'"><div><small>Часы</small>'+uiSelectMarkup(id+'-h',hours,h||0,label+' — часы')+'</div><span class="composite-sep">:</span><div><small>Минуты</small>'+uiSelectMarkup(id+'-m',minutes,m||0,label+' — минуты')+'</div></div>';
  }
  const raw=/^\d{4}-\d{2}-\d{2}$/.test(v||'')?v:'2027-01-01',[y,m,d]=raw.split('-').map(Number);
  const years=Array.from({length:130},(_,i)=>[1970+i,String(1970+i)]),months=Array.from({length:12},(_,i)=>[i+1,uiPad(i+1)]),days=Array.from({length:new Date(Date.UTC(y,m,0)).getUTCDate()},(_,i)=>[i+1,uiPad(i+1)]);
  if(!years.some(r=>r[0]===y))years.unshift([y,String(y)]);
  return '<div class="composite-control date-control" data-composite="'+id+'" data-kind="date"><input type="hidden" id="'+id+'" name="'+id+'" value="'+uiEscape(raw)+'"><div><small>День</small>'+uiSelectMarkup(id+'-d',days,d,label+' — день')+'</div><div><small>Месяц</small>'+uiSelectMarkup(id+'-m',months,m,label+' — месяц')+'</div><div><small>Год</small>'+uiSelectMarkup(id+'-y',years,y,label+' — год')+'</div></div>';
}
function uiCompositeChange(root){
  const id=root.dataset.composite,kind=root.dataset.kind,h=document.getElementById(id);
  const get=s=>document.getElementById(id+'-'+s);
  if(kind==='time')h.value=uiPad(get('h').value)+':'+uiPad(get('m').value);
  else{
    const y=+get('y').value,m=+get('m').value,day=get('d'),max=new Date(Date.UTC(y,m,0)).getUTCDate(),d=Math.min(max,Math.max(1,+day.value||1));
    if(day.options.length!==max){day.innerHTML=Array.from({length:max},(_,i)=>'<option value="'+(i+1)+'">'+uiPad(i+1)+'</option>').join('')}
    day.value=String(d);uiSyncControl(day);h.value=y+'-'+uiPad(m)+'-'+uiPad(d);
  }
  h.dispatchEvent(new Event('input',{bubbles:true}));h.dispatchEvent(new Event('change',{bubbles:true}));
}
function uiSetComposite(id,val){
  const root=document.querySelector('[data-composite="'+CSS.escape(id)+'"]');if(!root)return uiSetValue(id,val);
  if(root.dataset.kind==='time'){
    const [h,m]=String(val).split(':').map(Number);uiSetValue(id+'-h',h,false);uiSetValue(id+'-m',m,false)
  }else{
    const [y,m,d]=String(val).split('-').map(Number);uiSetValue(id+'-y',y,false);uiSetValue(id+'-m',m,false);uiCompositeChange(root);uiSetValue(id+'-d',d,false)
  }uiCompositeChange(root)
}
function uiCloseDropdown(focus=false){
  if(!uiOpen)return;const d=uiOpen;uiOpen=null;d.trigger.setAttribute('aria-expanded','false');d.trigger.removeAttribute('aria-controls');d.popup.remove();if(focus&&d.trigger.isConnected)d.trigger.focus();
}
function uiPosition(){
  if(!uiOpen)return;const {trigger,popup}=uiOpen;if(!trigger.isConnected){uiCloseDropdown();return}
  const r=trigger.getBoundingClientRect(),width=Math.min(Math.max(r.width,164),window.innerWidth-24),left=Math.max(12,Math.min(r.left,window.innerWidth-width-12));
  const below=window.innerHeight-r.bottom-12,above=r.top-12,goUp=below<180&&above>below,maxHeight=Math.max(90,Math.min(290,goUp?above:below));
  Object.assign(popup.style,{left:left+'px',width:width+'px',maxHeight:maxHeight+'px',top:goUp?'auto':(r.bottom+6)+'px',bottom:goUp?(window.innerHeight-r.top+6)+'px':'auto'});
}
function uiMoveOption(index,scroll=true){
  const d=uiOpen;if(!d)return;const buttons=[...d.popup.querySelectorAll('[role=option]')];if(!buttons.length)return;
  d.index=Math.max(0,Math.min(buttons.length-1,index));buttons.forEach((b,i)=>b.tabIndex=i===d.index?0:-1);buttons[d.index].focus({preventScroll:true});if(scroll)buttons[d.index].scrollIntoView({block:'nearest'});
}
function uiChoose(index){
  const d=uiOpen;if(!d)return;const o=d.select.options[index];if(!o||o.disabled)return;
  d.select.value=o.value;uiCloseDropdown(true);d.select.dispatchEvent(new Event('input',{bubbles:true}));d.select.dispatchEvent(new Event('change',{bubbles:true}));uiSyncControl(d.select);
}
function uiOpenDropdown(trigger){
  if(uiOpen?.trigger===trigger){uiCloseDropdown(true);return}uiCloseDropdown();
  const select=document.getElementById(trigger.dataset.select);if(!select||trigger.disabled||select.disabled)return;
  const popup=document.createElement('div');popup.className='select-popup';popup.setAttribute('role','listbox');popup.id=select.id+'-list';popup.setAttribute('aria-label',trigger.getAttribute('aria-label')||'Выберите значение');
  popup.innerHTML=[...select.options].map((o,i)=>'<button type="button" role="option" aria-selected="'+o.selected+'" data-index="'+i+'" tabindex="-1" '+(o.disabled?'disabled':'')+'><span>'+uiEscape(o.textContent)+'</span>'+(o.selected?uiCheck:'')+'</button>').join('');
  document.body.append(popup);uiOpen={trigger,select,popup,index:Math.max(0,select.selectedIndex),search:'',searchAt:0};trigger.setAttribute('aria-expanded','true');trigger.setAttribute('aria-controls',popup.id);uiPosition();uiMoveOption(uiOpen.index);
  popup.addEventListener('click',e=>{const b=e.target.closest('[data-index]');if(b)uiChoose(+b.dataset.index)});
  popup.addEventListener('keydown',e=>{
    if(!uiOpen)return;const d=uiOpen,idx=d.index;
    if(e.key==='ArrowDown'||e.key==='ArrowUp'||e.key==='Home'||e.key==='End'){e.preventDefault();uiMoveOption(e.key==='Home'?0:e.key==='End'?d.select.options.length-1:idx+(e.key==='ArrowDown'?1:-1));return}
    if(e.key==='Enter'||e.key===' '){e.preventDefault();uiChoose(idx);return}
    if(e.key==='Escape'){e.preventDefault();uiCloseDropdown(true);return}
    if(e.key==='Tab'){const trigger=d.trigger,all=[...document.querySelectorAll('a[href],button,input,textarea,[tabindex]')].filter(el=>!el.closest('.select-popup')&&!el.hidden&&!el.disabled&&el.tabIndex>=0&&el.getClientRects().length);const pos=all.indexOf(trigger);uiCloseDropdown(true);if(pos>=0&&all[pos+(e.shiftKey?-1:1)]){e.preventDefault();all[pos+(e.shiftKey?-1:1)].focus()}return}
    if(e.key.length===1&&!e.ctrlKey&&!e.metaKey&&!e.altKey){e.preventDefault();const now=performance.now();d.search=(now-d.searchAt>650?'':d.search)+e.key.toLocaleLowerCase('ru');d.searchAt=now;let j=[...d.select.options].findIndex(o=>o.textContent.toLocaleLowerCase('ru').startsWith(d.search));if(j<0&&d.search.length>1){d.search=e.key.toLocaleLowerCase('ru');j=[...d.select.options].findIndex(o=>o.textContent.toLocaleLowerCase('ru').startsWith(d.search))}if(j>=0)uiMoveOption(j)}
  })
}
function uiBindControls(root=document){
  root.querySelectorAll('[data-select]').forEach(trigger=>{
    const select=document.getElementById(trigger.dataset.select);if(!select)return;uiSyncControl(select);
    trigger.onclick=()=>uiOpenDropdown(trigger);
    trigger.onkeydown=e=>{if(['ArrowDown','ArrowUp'].includes(e.key)){e.preventDefault();uiOpenDropdown(trigger)}};
    select.addEventListener('change',()=>uiSyncControl(select));
  });
  root.querySelectorAll('[data-composite]').forEach(x=>x.querySelectorAll('select').forEach(el=>el.addEventListener('change',()=>uiCompositeChange(x))));
  root.querySelectorAll('[data-color]').forEach(btn=>{const input=document.getElementById(btn.dataset.color);if(!input)return;uiSyncControl(input);btn.onclick=()=>uiColorDialog(input,btn);input.addEventListener('change',()=>uiSyncControl(input))});
}
document.addEventListener('pointerdown',e=>{if(uiOpen&&!uiOpen.popup.contains(e.target)&&!uiOpen.trigger.contains(e.target))uiCloseDropdown()});
window.addEventListener('resize',uiPosition);window.addEventListener('scroll',uiPosition,true);
function uiColorMarkup(id,v,label){const c=/^#[0-9a-f]{6}$/i.test(v)?v:'#91b8ff';return '<div class="color-shell"><input type="hidden" name="'+uiEscape(id)+'" id="'+uiEscape(id)+'" value="'+c+'"><button id="'+uiEscape(id)+'-control" type="button" class="color-trigger" aria-label="'+uiEscape(label)+'" data-color="'+uiEscape(id)+'"><span class="swatch" style="--swatch:'+c+'"></span><span class="color-value">'+c.toUpperCase()+'</span>'+uiChevron+'</button></div>'}
function uiHexToHSV(hex){const r=parseInt(hex.slice(1,3),16)/255,g=parseInt(hex.slice(3,5),16)/255,b=parseInt(hex.slice(5,7),16)/255,max=Math.max(r,g,b),min=Math.min(r,g,b),d=max-min;let h=0;if(d){h=max===r?((g-b)/d+6)%6:max===g?(b-r)/d+2:(r-g)/d+4;h*=60}return [Math.round(h),Math.round((max?d/max:0)*100),Math.round(max*100)]}
function uiHSVToHex(h,s,v){s/=100;v/=100;const f=n=>{const k=(n+h/60)%6;return Math.round((v-v*s*Math.max(0,Math.min(k,4-k,1)))*255).toString(16).padStart(2,'0')};return '#'+f(5)+f(3)+f(1)}
const uiColors=['#EDF2FA','#91B8FF','#8FD8FF','#65DDD3','#73D4B0','#8CE275','#EDDB75','#FFBE70','#F49A65','#FF8296','#C99AFF','#9CA4B7','#FFFFFF','#B9DBFF','#7C8BA7','#30394D','#151A22','#000000'];
function uiModal(title,body,okLabel,cancelLabel='Отмена',danger=false){
  uiCloseDropdown();const d=document.createElement('dialog');d.className='ui-dialog';d.setAttribute('aria-label',title);const prior=document.activeElement;
  d.innerHTML='<header><div><div class="eyebrow">XCODEON</div><h2>'+uiEscape(title)+'</h2></div><button type="button" class="icon-btn ui-dialog-close" aria-label="Закрыть"><svg viewBox="0 0 24 24" stroke="currentColor" fill="none" stroke-width="1.8"><path d="m6 6 12 12M18 6 6 18"/></svg></button></header><div class="ui-dialog-body">'+body+'</div><footer><button class="button ghost ui-dialog-cancel" type="button">'+uiEscape(cancelLabel)+'</button><button class="button '+(danger?'danger':'primary')+' ui-dialog-ok" type="button">'+uiEscape(okLabel)+'</button></footer>';
  document.body.append(d);d.addEventListener('close',()=>{d.remove();if(prior&&prior.isConnected)prior.focus()});
  d.querySelector('.ui-dialog-close').onclick=()=>d.close('cancel');d.querySelector('.ui-dialog-cancel').onclick=()=>d.close('cancel');
  d.addEventListener('cancel',e=>{e.preventDefault();d.close('cancel')});
  d.addEventListener('click',e=>{if(e.target===d){const r=d.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)d.close('cancel')}});
  d.showModal();return d
}
function uiConfirm(message){
  return new Promise(resolve=>{const d=uiModal('Подтвердите действие','<p class="ui-confirm-message">'+uiEscape(message)+'</p>','Подтвердить','Отмена',true);d.querySelector('.ui-dialog-ok').onclick=()=>d.close('ok');d.addEventListener('close',()=>resolve(d.returnValue==='ok'),{once:true});d.querySelector('.ui-dialog-cancel').focus()})
}
function uiAskText(title,label,initial='',validate=()=>true){
  return new Promise(resolve=>{
    const d=uiModal(title,'<label class="field-label" for="ui-modal-text">'+uiEscape(label)+'</label><input id="ui-modal-text" type="text" value="'+uiEscape(initial)+'" maxlength="64"><p class="ui-modal-error tiny" role="status"></p>','Сохранить');
    let accepted=null;const input=d.querySelector('#ui-modal-text'),save=()=>{const v=input.value.trim(),result=validate(v);if(result!==true){d.querySelector('.ui-modal-error').textContent=result||'Проверьте значение';input.focus();return}accepted=v;d.close('ok')};
    d.querySelector('.ui-dialog-ok').onclick=save;input.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();save()}});d.addEventListener('close',()=>resolve(accepted),{once:true});input.focus();input.select()
  })
}
function uiColorDialog(input,button){
  const original=/^#[0-9a-f]{6}$/i.test(input.value)?input.value:'#91b8ff',hsv=uiHexToHSV(original);
  const d=uiModal(button.getAttribute('aria-label')||'Цвет','<div class="palette-swatches">'+uiColors.map(c=>'<button type="button" aria-label="Цвет '+c+'" title="'+c+'" data-swatch="'+c+'" style="--swatch:'+c+'"><span></span></button>').join('')+'</div><div class="color-editor"><div class="color-sample" aria-hidden="true"></div><label class="field">HEX<input class="hex-input" type="text" maxlength="7" value="'+original.toUpperCase()+'"></label></div><div class="color-sliders">'+[['h','Оттенок',359,hsv[0]],['s','Насыщенность',100,hsv[1]],['v','Яркость',100,hsv[2]]].map(([n,l,max,v])=>'<label class="field"><span>'+l+' <output>'+v+'</output></span><input type="range" min="0" max="'+max+'" value="'+v+'" data-hsv="'+n+'" aria-label="'+l+'"></label>').join('')+'</div><p class="ui-modal-error tiny" role="status"></p>','Применить цвет');
  const hex=d.querySelector('.hex-input'),sample=d.querySelector('.color-sample'),ranges=[...d.querySelectorAll('[data-hsv]')];
  function update(c){if(!/^#[0-9a-f]{6}$/i.test(c))return false;hex.value=c.toUpperCase();sample.style.setProperty('--swatch',c);const v=uiHexToHSV(c);ranges.forEach((r,i)=>{r.value=v[i];r.previousElementSibling.querySelector('output').value=v[i]});d.querySelector('.ui-modal-error').textContent='';return true}
  function fromRanges(){const values=ranges.map(r=>+r.value);ranges.forEach(r=>r.previousElementSibling.querySelector('output').value=r.value);const c=uiHSVToHex(...values);hex.value=c.toUpperCase();sample.style.setProperty('--swatch',c)}
  update(original);ranges.forEach(r=>r.oninput=fromRanges);d.querySelectorAll('[data-swatch]').forEach(b=>b.onclick=()=>update(b.dataset.swatch));hex.onchange=()=>{if(!update(hex.value))d.querySelector('.ui-modal-error').textContent='Введите HEX #RRGGBB'};
  d.querySelector('.ui-dialog-ok').onclick=()=>{if(!/^#[0-9a-f]{6}$/i.test(hex.value)){d.querySelector('.ui-modal-error').textContent='Введите HEX #RRGGBB';hex.focus();return}uiSetValue(input.id,hex.value);d.close('ok')};
}
