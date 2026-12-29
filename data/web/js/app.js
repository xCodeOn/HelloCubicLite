/* SPDX-License-Identifier: GPL-3.0-or-later */
'use strict';
const $=s=>document.querySelector(s), $$=s=>[...document.querySelectorAll(s)];
const escapeHTML=v=>String(v??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[c]);
const E=escapeHTML;
const paths={
  grid:'<rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/>',
  monitor:'<rect x="3" y="4" width="18" height="13" rx="2"/><path d="M8 21h8m-4-4v4"/>',
  clock:'<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
  cloud:'<path d="M6.5 18a4.5 4.5 0 0 1-.2-9A6 6 0 0 1 18 10.1 4 4 0 0 1 18 18H6.5Z"/>',
  sun:'<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M4.93 4.93l1.42 1.42m11.3 11.3 1.42 1.42M2 12h2m16 0h2M4.93 19.07l1.42-1.42m11.3-11.3 1.42-1.42"/>',
  partly:'<path d="M11 4V2m6.3 3.7 1.5-1.5M20 11h2M7 5l-1.5-1.5m11.1 5A5 5 0 0 0 8 8"/><path d="M5.5 20a4.5 4.5 0 0 1 0-9 5.3 5.3 0 0 1 10 2A3.5 3.5 0 1 1 16 20Z"/>',
  rain:'<path d="M5 15a4 4 0 0 1 0-8 5.8 5.8 0 0 1 11 1 3.5 3.5 0 1 1 .5 7H5m2 3-1 3m6-3-1 3m6-3-1 3"/>',
  snow:'<path d="M12 2v20M3.3 7l17.4 10M3.3 17 20.7 7M9 4l3 3 3-3M9 20l3-3 3 3"/>',
  bolt:'<path d="m13 2-9 12h7l-1 8 10-12h-8l1-8Z"/>',
  fog:'<path d="M5 9h14M3 13h18M6 17h12"/>',
  image:'<rect x="3" y="3" width="18" height="18" rx="2"/><circle cx="8.5" cy="8" r="1.5"/><path d="m3 17 5-5 4 4 4-5 5 5"/>',
  wifi:'<path d="M3 9a15 15 0 0 1 18 0M6 13a10 10 0 0 1 12 0m-9 4a5 5 0 0 1 6 0"/><circle cx="12" cy="20" r="1" fill="currentColor" stroke="none"/>',
  update:'<path d="M12 16V4m-5 5 5-5 5 5M4 16v3a1 1 0 0 0 1 1h14a1 1 0 0 0 1-1v-3"/>',
  activity:'<path d="M3 12h4l3-8 4 16 3-8h4"/>',
  lock:'<rect x="5" y="10" width="14" height="11" rx="2"/><path d="M8 10V7a4 4 0 1 1 8 0v3m-4 5v2"/>',
  refresh:'<path d="M20 7v5h-5M4 17v-5h5"/><path d="M5.2 9a7.5 7.5 0 0 1 12-3L20 9M4 15l2.8 3a7.5 7.5 0 0 0 12-3"/>',
  'arrow-right':'<path d="M4 12h15m-6-6 6 6-6 6"/>',
  chevron:'<path d="m9 6 6 6-6 6"/>',
  moon:'<path d="M19.8 15.1A8.5 8.5 0 0 1 9 4.2a8.6 8.6 0 1 0 10.8 10.9Z"/>',
  rotate:'<path d="M19 11a7 7 0 1 0-7 7m7-12v5h-5"/><rect x="14" y="14" width="7" height="7" rx="1"/>',
  check:'<path d="m5 12 4 4L19 6"/>',
  power:'<path d="M12 2v10m5-7a8.5 8.5 0 1 1-10 0"/>',
  chip:'<rect x="5" y="5" width="14" height="14" rx="2"/><rect x="9" y="9" width="6" height="6" rx=".5"/><path d="M9 2v3m6-3v3m-6 14v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3"/>',
  storage:'<ellipse cx="12" cy="5.5" rx="8" ry="3.5"/><path d="M4 5.5v13c0 2 3.6 3.5 8 3.5s8-1.5 8-3.5v-13M4 12c0 2 3.6 3.5 8 3.5s8-1.5 8-3.5"/>',
  play:'<path d="m8 5 11 7-11 7Z"/>',stop:'<rect x="6" y="6" width="12" height="12" rx="1"/>',
  trash:'<path d="M4 6h16M9 6V3h6v3m-9 0 1 15h10l1-15m-8 4v7m4-7v7"/>',
  download:'<path d="M12 3v12m-5-5 5 5 5-5M4 17v3h16v-3"/>',
  menu:'<path d="M4 6h16M4 12h16M4 18h16"/>',
  eye:'<path d="M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12Z"/><circle cx="12" cy="12" r="3"/>',
  calendar:'<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M7 3v4m10-4v4M3 10h18"/>',
  palette:'<path d="M12 3a9 9 0 1 0 0 18h1a2 2 0 0 0 1-3.6 1.4 1.4 0 0 1 1-2.4h2a4 4 0 0 0 4-4c0-4-4-8-9-8Z"/><circle cx="7" cy="10" r="1"/><circle cx="11" cy="7" r="1"/><circle cx="16" cy="8" r="1"/>',
  key:'<circle cx="8" cy="9" r="4"/><path d="m11 12 8 8 2-2-2-2 2-2-3-3-3 3"/>',
  alert:'<path d="M12 3 2 21h20L12 3Z"/><path d="M12 9v5m0 3v1"/>'
};
function icon(name){return '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+(paths[name]||paths.monitor)+'</svg>'}
function fillIcons(root=document){root.querySelectorAll('[data-icon]').forEach(x=>{x.innerHTML=icon(x.dataset.icon)})}
const pages=[
 ['overview','Обзор','grid','Устройство'],['display','Экран','monitor'],['screens','Мои экраны','grid'],['clock','Дата и время','clock'],['timer','Таймер и часы','calendar'],['automation','Расписание','clock'],['integrations','Интеграции','activity'],['weather','Погода','cloud'],['media','Медиатека','image'],
 ['network','Wi-Fi','wifi','Система'],['devices','Мои кубы','monitor'],['updates','Обновления','update'],['diagnostics','Диагностика','activity'],['security','Безопасность','lock']
];
const themes=[
 ['weather','Часы и погода','Часы и погода'],['album','Фотоальбом','Фотоальбом'],['clock1','Стиль часов 1','Часы 1'],['clock2','Стиль часов 2','Часы 2'],
 ['clock3','Аналоговые часы (стиль 3)','Аналог'],['countdown','Обратный отсчёт','Отсчёт'],['simple','Минималистичная погода','Простая погода'],['orbit','Орбита','Орбита'],['minimal','Минимализм','Минимализм'],['dynamic','Атмосфера','Атмосфера'],['timer','Таймер','Таймер'],['flip','Перекидные часы','Flip'],['world','Мировое время','Мир'],['widgets','Мой экран','Виджеты'],['calendar','Календарь','Календарь']
];
let S=null,D=null,W=null,M=null,N=null,R=null,L=null,P=null,displayThemeDraft=null,customizePending=false, page='overview', toastTimer, pending=0, generation=0, otaXHR=null;
let screenLibrary=null,screenDraft=null;
let A=null,I=null,U=null,previewRemote=null,previewPoll=false,toolsReadAt=0;
let scanResults=[],deviceReadAt=0,T=null,timerReadAt=0,timerPoll=false; const fmtSize=n=>Number.isFinite(+n)?(+n>=1048576?(+n/1048576).toFixed(2)+' МБ':(+n>=1024?(+n/1024).toFixed(1)+' КБ':+n+' Б')):'—';
const themeName=k=>themes.find(t=>t[0]===k)?.[1]||'—';
// The marker is non-secret. Optional credentials are sent only while protection is enabled.
const LOCAL_HEADER='X-XCodeOn', SESSION_KEY='xcodeon.auth.v3';
let authKnown=false,authEnabled=false,authVerified=false,sessionToken='';
function getSessionToken(){try{return sessionStorage.getItem(SESSION_KEY)||''}catch{return sessionToken}}
function setSessionToken(token){sessionToken=token||'';try{if(sessionToken)sessionStorage.setItem(SESSION_KEY,sessionToken);else sessionStorage.removeItem(SESSION_KEY)}catch{}}
function clearDeviceData(){if(previewMediaURL)URL.revokeObjectURL(previewMediaURL);previewMediaURL='';previewMediaName='';previewMediaImage=null;S=D=W=M=N=R=L=T=P=A=I=U=previewRemote=screenLibrary=screenDraft=null;scanResults=[]}
function syncAuthBanner(){$('#auth-banner').hidden=!(authKnown&&authEnabled&&!authVerified&&page!=='security')}
function lockSession(){weatherWritePending=null;if(weatherVerifyTimer!==null){clearTimeout(weatherVerifyTimer);weatherVerifyTimer=null}weatherSaveNotice='';weatherConfirmedDraft=false;connectionLost=false;cancelReconnect();const retry=$('#connection-retry');if(retry)retry.hidden=true;authKnown=true;authEnabled=true;authVerified=false;setSessionToken('');clearDeviceData();conn('Требуется токен');render()}
function tokenCheck(t){return typeof t==='string'&&/^[!-~]{12,64}$/.test(t)}
async function readAuth(scope=null){
  const initial=await api('/auth/status',{noAuth:true,scope});if(scope!==null&&scope!==generation)throw new StaleRequest();
  if(typeof initial.enabled!=='boolean'||typeof initial.authenticated!=='boolean')throw Error('Не удалось определить состояние защиты.');
  authKnown=true;authEnabled=initial.enabled;authVerified=initial.authenticated;
  if(!authEnabled){setSessionToken('');return}
  const candidate=getSessionToken();
  if(candidate&&tokenCheck(candidate)){
    const status=await api('/auth/status',{explicitToken:candidate,scope});if(scope!==null&&scope!==generation)throw new StaleRequest();
    authEnabled=status.enabled;authVerified=!!status.authenticated;
    if(authEnabled&&authVerified)setSessionToken(candidate);else setSessionToken('');
  }else{authVerified=false;setSessionToken('')}
}

function conn(label,online=false){
  const c=$('#connection');c.classList.toggle('online',online);c.lastElementChild.textContent=label;
}
const messages={
  'file not found':'Файл не найден','invalid json':'Некорректный запрос','missing name':'Не указано имя файла',
  'failed to connect':'Не удалось подключиться','missing ssid':'Укажите имя сети','Invalid JSON':'Некорректный запрос',
  'Failed to save config':'Не удалось сохранить конфигурацию',
  'Logs cleared':'Журнал очищен','Cancel request received':'Запрошена отмена'
};
function localMessage(value,fallback='Операция завершена'){if(!value)return fallback;const str=String(value);if(messages[str])return messages[str];return /[А-Яа-яЁё]/.test(str)?str:fallback+' · '+str}
function weatherDesc(value){const t=String(value||'').toLowerCase();return ({'clear sky':'Ясно','clear':'Ясно','few clouds':'Малооблачно','scattered clouds':'Переменная облачность','broken clouds':'Облачно','overcast clouds':'Пасмурно','cloudy':'Облачно','partly cloudy':'Переменная облачность','light rain':'Небольшой дождь','moderate rain':'Дождь','heavy rain':'Сильный дождь','rain':'Дождь','light snow':'Небольшой снег','snow':'Снег','mist':'Дымка','fog':'Туман','thunderstorm':'Гроза','drizzle':'Морось'})[t]||value||'—'}
function forecastDay(v){const t=String(v??'');return ({mon:'Пн',tue:'Вт',wed:'Ср',thu:'Чт',fri:'Пт',sat:'Сб',sun:'Вс',Monday:'Понедельник',Tuesday:'Вторник',Wednesday:'Среда',Thursday:'Четверг',Friday:'Пятница',Saturday:'Суббота',Sunday:'Воскресенье'})[t]||t}
function flash(message,error=false){
  const t=$('#toast');t.hidden=false;t.textContent=error?localMessage(message,'Ошибка'):String(message);t.classList.toggle('error',error);clearTimeout(toastTimer);toastTimer=setTimeout(()=>{t.hidden=true},error?7000:3600)
}
class ApiError extends Error{constructor(message,status){super(message);this.status=status}}
class StaleRequest extends Error{constructor(){super('Запрос устарел');this.name='StaleRequest'}}
let wireActive=false,wireQueue=[],pageLoading=false,baseReadAt=0,pageDirty=false,editRevision=0,reconnectTimer=null,reconnectStep=0,connectionLost=false,backgroundTimer=null,backgroundBusy=false,previewBackoffUntil=0,lastSuccessfulRequest=0;
function enqueueWire(job,{background=false,scope=null}={}){
  if(scope!==null&&scope!==generation)return Promise.reject(new StaleRequest());
  // Only one HTTP transport at a time: an ESP8266 has a single synchronous webserver.
  if(background&&(wireActive||wireQueue.length||pageLoading||pending||otaXHR))return Promise.reject(new StaleRequest());
  if(wireQueue.length>=12)return Promise.reject(new ApiError('Слишком много запросов. Подождите.',429));
  return new Promise((resolve,reject)=>{wireQueue.push({job,scope,resolve,reject});pumpWire()})
}
async function pumpWire(){
  if(wireActive)return;wireActive=true;
  try{while(wireQueue.length){const entry=wireQueue.shift();if(entry.scope!==null&&entry.scope!==generation){entry.reject(new StaleRequest());continue}try{entry.resolve(await entry.job())}catch(e){entry.reject(e)}}}
  finally{wireActive=false;if(wireQueue.length)pumpWire()}
}
function transportLost(e){return e?.name==='AbortError'||e instanceof TypeError||[0,502,504].includes(e?.status)}
function cancelReconnect(){if(reconnectTimer!==null){clearTimeout(reconnectTimer);reconnectTimer=null}}
function scheduleReconnect(immediate=false){
  if(document.hidden||reconnectTimer!==null||!connectionLost)return;
  const delays=[2000,4000,8000,15000,30000,60000],delay=immediate?0:delays[Math.min(reconnectStep,delays.length-1)];reconnectTimer=setTimeout(async()=>{
    reconnectTimer=null;if(document.hidden||!connectionLost)return;
    if(pageLoading||pending||wireActive||wireQueue.length||otaXHR){scheduleReconnect();return}
    reconnectStep++;await loadPage({recovery:true});if(connectionLost)scheduleReconnect()
  },delay);
}
function markConnectionLost(){
  if(!connectionLost){connectionLost=true;reconnectStep=0}
  conn('Недоступно');const stale=$('#preview-state-label');if(stale)stale.textContent='Связь прервана · последние данные';
  const notice=$('#connection-retry');if(notice)notice.hidden=false;
  scheduleReconnect()
}
function restoreConnection(){
  const wasLost=connectionLost;connectionLost=false;reconnectStep=0;cancelReconnect();
  const notice=$('#connection-retry');if(notice)notice.hidden=true;
  if(wasLost)flash(pageDirty?'Связь восстановлена. Несохранённые изменения сохранены.':'Связь восстановлена')
}
function requestTimeout(url,method,raw){
  if(raw||url.startsWith('/media/file')||url==='/gif'&&method==='POST')return 60000;
  if(url==='/wifi/scan'||url==='/wifi/connect')return 30000;
  return method==='GET'?12000:25000;
}
async function api(url,opts={}){
  const {noAuth=false,explicitToken,raw=false,background=false,scope=null,timeout,...requestOptions}=opts;
  const method=String(requestOptions.method||'GET').toUpperCase();
  return enqueueWire(async()=>{
    const headers=new Headers(requestOptions.headers||{});headers.set(LOCAL_HEADER,'local');
    const bearer=authEnabled&&!noAuth?(explicitToken!==undefined?explicitToken:sessionToken):'';
    if(bearer)headers.set('Authorization','Bearer '+bearer);else headers.delete('Authorization');
    if(requestOptions.body && !(requestOptions.body instanceof FormData) && typeof requestOptions.body!=='string'){headers.set('Content-Type','application/json');requestOptions.body=JSON.stringify(requestOptions.body)}
    const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),timeout||requestTimeout(url,method,raw));
    try{
      const r=await fetch('/api/v1'+url,{...requestOptions,headers,cache:'no-store',mode:'same-origin',credentials:'omit',redirect:'error',referrerPolicy:'same-origin',signal:controller.signal});
      lastSuccessfulRequest=Date.now();
      if(raw){if(!r.ok)throw new ApiError('Ошибка запроса ('+r.status+')',r.status);return await r.blob()}
      let result={};try{result=await r.json()}catch(e){if(transportLost(e))throw e;if(r.ok)throw new ApiError('Некорректный ответ устройства',r.status)}
      if(r.ok&&result===null)throw new ApiError('Пустой ответ устройства',r.status);
      if(!r.ok||String(result?.status||'').toLowerCase()==='error')throw new ApiError(result.message||('Ошибка запроса ('+r.status+')'),r.status);
      return result;
    }catch(e){if(transportLost(e))markConnectionLost();throw e}finally{clearTimeout(timer)}
  },{background,scope})
}
function post(url,body){return api(url,{method:'POST',body})}
async function busy(task,button=null){
  pending++;if(button)button.disabled=true;
  try{return await task()}catch(e){if(e.name==='StaleRequest')return null;if(e.status===401){lockSession()}flash(transportLost(e)?'Нет ответа куба. Запрос не повторён автоматически.':e.message||'Ошибка запроса',true);return null}finally{pending--;if(button&&button.isConnected)button.disabled=false}
}
function action(label,i,style='',attrs=''){return '<button type="button" class="button '+style+'" '+attrs+'>'+icon(i)+'<span>'+label+'</span></button>'}
function submit(label){return '<button class="button primary" type="submit">'+icon('check')+E(label)+'</button>'}
function title(heading,description,actions=''){return '<div class="page-title"><div><div class="eyebrow">HELLOCUBIC LITE</div><h1>'+heading+'</h1><p>'+description+'</p></div>'+(actions?'<div class="page-actions">'+actions+'</div>':'')+'</div>'}
function cardTitle(text,right=''){return '<div class="card-title"><h2>'+text+'</h2>'+right+'</div>'}
function setting(name,desc,i,control){return '<div class="setting"><div class="setting-title"><span class="icon-tile">'+icon(i)+'</span><span class="setting-text"><strong>'+name+'</strong><small>'+desc+'</small></span></div>'+control+'</div>'}
function toggle(name,value,attrs=''){return '<input class="toggle" type="checkbox" aria-label="'+E(name)+'" '+(value?'checked ':'')+attrs+'>'}
function range(id,value,large=false,max=100,min=0){return '<label class="range-wrap'+(large?' large':'')+'"><input id="'+id+'" aria-label="'+E(({brightness:'Яркость',nightBrightness:'Ночная яркость',clockScale:'Размер часов','quick-brightness':'Яркость'})[id]||id)+'" type="range" min="'+min+'" max="'+max+'" value="'+E(value)+'"><output for="'+id+'">'+E(value)+'%</output></label>'}
function metric(name,val,i){return '<div class="metric"><span class="icon-tile">'+icon(i)+'</span><div><small>'+E(name)+'</small><strong>'+E(val??'—')+'</strong></div></div>'}
function field(name,id,type,value,attrs='',hint='',full=false){
  const special=['time','date','color'].includes(type),control=type==='color'?uiColorMarkup(id,value,name):type==='time'||type==='date'?uiCompositeMarkup(id,type,value,name):'<input id="'+id+'" name="'+id+'" type="'+type+'" value="'+E(value)+'" '+attrs+'>';
  return '<div class="field'+(full?' full':'')+'">'+(type==='time'||type==='date'?'<span class="field-label">'+name+'</span>':'<label for="'+id+(special?'-control':'')+'">'+name+'</label>')+control+(hint?'<small>'+hint+'</small>':'')+'</div>'
}
function selectField(name,id,opts,value,hint=''){return '<div class="field"><label for="'+id+'-control">'+name+'</label>'+uiSelectMarkup(id,opts,value,name)+(hint?'<small>'+hint+'</small>':'')+'</div>'}
function value(id){return $('#'+id).value} function number(id){return Number(value(id))}function checked(id){return $('#'+id).checked}
function color(c){return /^#[0-9a-f]{6}$/i.test(c||'')?c:'#91b8ff'}
function readClock(config=S){
  if(!D?.utc||D.utc<1600000000)return null;
  let d=new Date((D.utc+(config?.timezoneAuto&&D.weather?.timezoneAvailable?D.weather.timezoneMinutes:(config?.timezone||0))*60)*1000+Math.max(0,Date.now()-deviceReadAt));
  let h=d.getUTCHours(),m=d.getUTCMinutes(),sec=d.getUTCSeconds();
  return {d,h,m,sec,time:String(config?.hour24===false?(h%12||12):h).padStart(2,'0')+':'+String(m).padStart(2,'0'),ampm:config?.hour24===false?(h<12?'AM':'PM'):''};
}
function weatherIcon(code,description=''){
  // Firmware exposes WMO weather codes from both providers.
  const n=Number(code),desc=String(description).toLowerCase();
  if(code!=null&&Number.isFinite(n)){
    if(n===0)return 'sun';if(n===1||n===2)return 'partly';if(n===3)return 'cloud';
    if(n===45||n===48)return 'fog';if(n>=51&&n<=67)return 'rain';if(n>=71&&n<=77)return 'snow';
    if(n>=80&&n<=82)return 'rain';if(n===85||n===86)return 'snow';if(n>=95)return 'bolt';
  }
  if(desc.includes('дожд')||desc.includes('rain')||desc.includes('drizzle'))return 'rain';
  if(desc.includes('снег')||desc.includes('snow'))return 'snow';if(desc.includes('ясно')||desc.includes('clear'))return 'sun';if(desc.includes('part'))return 'partly';return 'cloud';
}
function temp(t,config=S){if(t===null||t===undefined||!Number.isFinite(+t))return '—';return Math.round(config?.celsius===false?(+t*9/5+32):+t)+'°'+(config?.celsius===false?'F':'C')}
function previewConfig(){
  const cfg={...(S||{})};
  if(['display','screens','clock','weather'].includes(page)){
    for(const k of ['palette','clockScale','cardStyle','weatherLook','accent','hourColor','minuteColor','secondColor','clockFont','clockTitle','dateFormat','timezone','brightness','countdownDate','countdownLabel','hour24','timezoneAuto','showSeconds','showDate','showForecast','showHumidity','showWeatherIcon','screenSleep','animationEnabled','blinkColon','celsius','worldOffset','worldLabel','photoTransition','animationSpeed','nightBrightness','nightEnabled']){
      const el=$('#'+k);if(!el)continue;cfg[k]=el.type==='checkbox'?el.checked:['clockScale','timezone','brightness','worldOffset','animationSpeed','nightBrightness'].includes(k)?Number(el.value):['hour24','celsius'].includes(k)?el.value==='true':el.value;
    }
  }if(page==='display'||page==='screens'){const slots=widgetValues(),rects=widgetRectValues();if(slots&&rects&&validLayout(slots,rects)&&new TextEncoder().encode($('#layoutTitle').value.trim()).length<=24){cfg.layoutSlots=slots;cfg.layoutRects=rects;cfg.layoutTitle=$('#layoutTitle').value.trim()}if(displayThemeDraft||page==='screens')cfg.theme=displayThemeDraft||'widgets'}return cfg;
}
let previewReady=false,previewError=false,previewQueued=false,previewFailed=false;
function refreshPreview(){
  const cfg=previewConfig(),dirty=S&&JSON.stringify(cfg)!==JSON.stringify(S);
  const label=$('#preview-theme-label');if(label)label.textContent=!S?'Нет данных':page!=='screens'&&!displayThemeDraft&&previewRemote?.activeMedia?.name&&!previewRemote.activeMedia.overlay?'Медиапоказ · '+previewRemote.activeMedia.name:themeName(page==='screens'?'widgets':page==='display'&&displayThemeDraft?displayThemeDraft:D?.activeTheme||S?.theme);
  const state=$('#preview-state-label');if(state){state.textContent=dirty?'Предпросмотр изменений':previewFailed?'Снимок недоступен · сохранённые данные':previewRemote?'Активная тема · получено с куба':'Активная тема · данные при подключении';state.classList.toggle('preview-dirty',!!dirty)}
  if(!previewQueued){previewQueued=true;requestAnimationFrame(()=>{previewQueued=false;renderCubeCanvases(true)})}
}
let previewStartRequested=false,previewAttempts=0;
function ensurePreviewRenderer(){
  if(document.hidden||connectionLost||previewReady||previewStartRequested||previewAttempts>=2||!$('#cube-preview'))return;previewStartRequested=true;previewAttempts++;
  const module=window.XCodeOnPreview;if(!module){previewError=true;previewStartRequested=false;renderCubeCanvases(true);return}
  // WASM is a sizeable device response. Queue the module download after the base API reads.
  enqueueWire(()=>module.start?module.start():module.ready).then(ok=>{previewReady=!!ok;previewError=!ok;renderCubeCanvases(true);if(ok)setTimeout(loadPreviewState,150)}).catch(()=>{previewError=true;renderCubeCanvases(true)}).finally(()=>{previewStartRequested=false;if(previewError&&previewAttempts<2&&!connectionLost)setTimeout(ensurePreviewRenderer,3000)})
}
let previewReadAt=0,previewMediaName='',previewMediaImage=null,previewMediaURL='',previewMediaPending=false;
function widgetValues(){const slots=Array.from({length:4},(_,n)=>$('#layoutSlot'+n)?.value);return slots.every(Boolean)?slots:null}
function previewIntegrations(info){if(info.notification&&typeof info.notification==='object')return {notification:info.notification.text||'',metricLabel:info.metric?.label||'',metricValue:info.metric?.value||'',eventTitle:info.event?.title||'',eventAt:info.event?.at||0,generation:info.generation||0};return info}
function previewState(theme,thumb=false){
  const cfg=previewConfig();
  const clock=readClock(cfg);let d=clock?.d;
  const exact=previewRemote?.time;if(exact&&!exact.synced)d=null;else if(exact?.synced&&cfg.timezone===S?.timezone&&cfg.timezoneAuto===S?.timezoneAuto)d=new Date(Date.UTC(exact.year,exact.month-1,exact.day,exact.hour,exact.minute,exact.second)+Math.max(0,performance.now()-previewReadAt));
  const time=d?{year:d.getUTCFullYear(),month:d.getUTCMonth()+1,day:d.getUTCDate(),hour:d.getUTCHours(),minute:d.getUTCMinutes(),second:d.getUTCSeconds(),weekday:d.getUTCDay(),yday:Math.floor((Date.UTC(d.getUTCFullYear(),d.getUTCMonth(),d.getUTCDate())-Date.UTC(d.getUTCFullYear(),0,1))/86400000),synced:true}:{year:2026,month:12,day:25,hour:9,minute:41,second:32,weekday:5,yday:358,synced:false};
  const base=previewRemote?.settings||S||{},dirty=S&&JSON.stringify(cfg)!==JSON.stringify(S);
  const settings=dirty?{...base,...cfg}:{...base};
  settings.theme=theme||(page==='screens'?'widgets':(page==='display'&&displayThemeDraft))||previewRemote?.activeTheme||D?.activeTheme||cfg.theme||'weather';
  if(thumb)settings.screenSleep=false;
  const rt=previewRemote?.tools||U||{},elapsed=rt.state==='running'?Math.floor(Math.max(0,performance.now()-(previewRemote?previewReadAt:toolsReadAt))/1000):0;
  const tools=rt.state==='running'?{...rt,seconds:rt.mode==='stopwatch'?Math.min(86400,(rt.seconds||0)+elapsed):Math.max(0,(rt.seconds||0)-elapsed)}:rt;
  const tr=previewRemote?.timer||T;const timer=tr?{...tr,remainingSeconds:Math.max(0,+tr.remainingSeconds-(tr.state==='running'?Math.floor((performance.now()-previewReadAt)/1000):0))}:{state:'idle',durationSeconds:(settings.timerMin||25)*60,remainingSeconds:(settings.timerMin||25)*60};
  return {settings,time,weather:previewRemote?.weather||D?.weather||{},timer,tools,integrations:previewIntegrations(previewRemote?.integrations||I||{}),ip:previewRemote?.ip||D?.ip||'',now:(previewRemote?.now||0)+Math.floor(Math.max(0,performance.now()-previewReadAt)),fractionMs:Math.floor(Math.max(0,performance.now()-previewReadAt))%1000,brightness:thumb?100:dirty?settings.brightness:previewRemote?.actualBrightness??settings.brightness};
}
async function loadPreviewState(){
  const g=generation;if(!previewReady||previewPoll||document.hidden||pending||pageLoading||wireActive||wireQueue.length||connectionLost||Date.now()<previewBackoffUntil||!S||!$('canvas[data-cube-face]'))return;
  previewPoll=true;
  try{
    const data=await api('/preview',{background:true,scope:g});if(g!==generation)return;
    previewRemote=data;previewFailed=false;previewReadAt=performance.now();if(data.tools){U=data.tools;toolsReadAt=previewReadAt}
    if(data.activeTheme&&D)D.activeTheme=data.activeTheme;
    if(data.weather&&D){D.weather=data.weather;if(weatherUpdatePending&&data.weather.available&&Number(data.weather.updated)>weatherAwaitingRevision)weatherUpdatePending=false;updateWeatherConditions() }
    refreshPreview();
    const name=data.activeMedia?.name||(typeof data.activeMedia?.overlay==='string'?data.activeMedia.overlay:'')||'';
    if(name!==previewMediaName&&!previewMediaPending){
      previewMediaPending=true;
      try{
        if(previewMediaURL)URL.revokeObjectURL(previewMediaURL);previewMediaImage=null;previewMediaURL='';previewMediaName='';
        if(name&&validMediaFilename(name)){
          const blob=await api('/media/file?name='+encodeURIComponent(name),{raw:true,background:true,scope:g});
          if(g!==generation)return;previewMediaURL=URL.createObjectURL(blob);const img=new Image();img.src=previewMediaURL;await img.decode();previewMediaImage=img;previewMediaName=name;
        }
      }finally{previewMediaPending=false}
    }
  }catch(e){if(e.name==='StaleRequest')return;if(e.status===401)lockSession();else{previewFailed=true;if(e.status===503||e.status===429)previewBackoffUntil=Date.now()+60000;const el=$('#preview-state-label');if(el)el.textContent='Снимок недоступен · сохранённые данные'}}finally{previewPoll=false}
}
function renderCubeCanvases(includeThumb){
  if(document.hidden)return;
  for(const canvas of $$('canvas[data-cube-face]')){
    const thumb=canvas.dataset.cubeFace!=='active',label=canvas.nextElementSibling;
    if(thumb&&!includeThumb&&canvas.dataset.drawn==='yes')continue;
    if(!includeThumb&&!thumb&&canvas.dataset.drawn==='yes'){const r=canvas.getBoundingClientRect();if(r.bottom<0||r.top>innerHeight)continue}
    if(!S){canvas.hidden=true;if(label){label.hidden=false;label.textContent='Подключитесь к кубу'}continue}
    if(!previewReady){canvas.hidden=true;if(label){label.hidden=false;label.textContent=previewError?'Предпросмотр недоступен':'Загрузка изображения…'}continue}
    try{
      const state=previewState(thumb?canvas.dataset.cubeFace:null,thumb);const saved=canvas.dataset.screenSlot&&screenLibrary?.screens?.find(v=>String(v.slot)===canvas.dataset.screenSlot&&!v.invalid);if(saved){state.settings={...state.settings,theme:'widgets',layoutSlots:saved.layoutSlots,layoutRects:saved.layoutRects,layoutTitle:saved.layoutTitle,screenSleep:false};}
      const animated=!thumb&&state.settings.animationEnabled!==false&&['weather','orbit','dynamic','flip','timer','minimal'].includes(state.settings.theme),stamp=animated?Math.floor(state.now/125):Math.floor(state.now/1000);if(!includeThumb&&canvas.dataset.drawn==='yes'&&canvas.dataset.stamp===String(stamp))continue;canvas.dataset.stamp=String(stamp);
      if(window.XCodeOnPreview.render(canvas,state,{animate:animated,incremental:false})===false)throw Error('Неверные данные экрана');
      const active=previewRemote?.activeMedia,activeName=active?.name||(typeof active?.overlay==='string'?active.overlay:'')||'';
      if(!thumb&&page!=='screens'&&!displayThemeDraft&&previewMediaImage&&activeName===previewMediaName&&(!active.overlay||state.settings.theme==='weather'&&state.settings.showWeatherIcon!==false)){
        const rect=active.overlay?[144,84,80,80]:[0,0,240,240],ctx=canvas.getContext('2d');const scale=Math.min(1,rect[2]/previewMediaImage.naturalWidth,rect[3]/previewMediaImage.naturalHeight);const w=Math.round(previewMediaImage.naturalWidth*scale),h=Math.round(previewMediaImage.naturalHeight*scale);
        ctx.fillStyle=active.overlay?'#101820':'#000000';ctx.fillRect(...rect);ctx.drawImage(previewMediaImage,Math.floor(rect[0]+(rect[2]-w)/2),Math.floor(rect[1]+(rect[3]-h)/2),w,h);
      }

      canvas.hidden=false;canvas.dataset.drawn='yes';if(label)label.hidden=true;
      canvas.style.opacity=state.settings.screenSleep?'0':String(Math.max(0,Math.min(1,(state.brightness??100)/100)));
    }catch(error){canvas.hidden=true;if(label){label.hidden=false;label.textContent='Предпросмотр недоступен'}}
  }
}
function cubePreview(theme='active',screenSlot=''){return '<div class="raster-face"><canvas width="240" height="240" hidden data-cube-face="'+E(theme)+'" '+(screenSlot?'data-screen-slot="'+E(screenSlot)+'"':'')+' aria-label="Растеризованный экран '+E(theme==='active'?'устройства':themeName(theme))+'"></canvas><span class="raster-status">Загрузка изображения…</span></div>'}
function themeCard(t){
  const [k,full,label]=t,active=S?.theme===k;
  return '<button class="theme'+(active?' active':'')+'" type="button" data-theme="'+k+'" title="'+E(full)+'" aria-pressed="'+active+'" '+(!S?'disabled':'')+'><span class="theme-preview '+k+'">'+cubePreview(k)+'</span><span class="theme-text">'+label+'</span>'+(active?'<span class="theme-check" aria-label="Выбрано">'+icon('check')+'</span>':'')+'</button>';
}
function focusCustomizer(){const target=$('#appearance-editor');if(target){target.scrollIntoView({block:'start',behavior:matchMedia('(prefers-reduced-motion: reduce)').matches?'auto':'smooth'});target.focus({preventScroll:true});target.classList.add('focus-highlight');setTimeout(()=>target.isConnected&&target.classList.remove('focus-highlight'),1000)}}
function previewCard(){return '<div class="card">'+cardTitle('Экран устройства','<span class="badge">'+icon('monitor')+'240 × 240</span>')+'<div class="device-stage"><span class="stage-label">ПРЕДПРОСМОТР ЭКРАНА</span><i class="stage-led'+(D?' online':'')+'"></i><div class="cube-frame" id="cube-preview">'+cubePreview()+'</div><span class="stage-label bottom">РАСТР 240 × 240 · НЕ ФОТО ЭКРАНА</span></div><div class="preview-caption"><div><strong id="preview-theme-label">'+E(themeName(page==='screens'?'widgets':D?.activeTheme||S?.theme))+'</strong><small id="preview-state-label">'+(page==='screens'?'Черновой макет':'Активная тема')+'</small></div><button class="button ghost" type="button" id="customize">Настроить '+icon('chevron')+'</button></div></div>'}
function overview(){
  const s=S||{};
  return title('Обзор','Все настройки вашего куба под рукой.',action('Перезапуск','power','ghost','id="restart"')+'<a class="button primary" href="#display">'+icon('monitor')+'Настройки экрана</a>')+
  '<div class="cards overview-metrics">'+metric('Сеть',W?.connected?'Подключено':D?'Локальная ТД':'—','wifi')+metric('Свободно ОЗУ',D?fmtSize(D.heap):'—','chip')+metric('Прошивка',D?.version||'—','update')+'</div><div class="layout-grid overview-grid">'+previewCard()+'<div class="stack">'+
  '<div class="card settings-card">'+cardTitle('Быстрые настройки','<a class="tiny" href="#display">Все настройки '+icon('chevron')+'</a>')+
  (S?setting('Яркость','Подсветка экрана','sun',range('quick-brightness',s.brightness))+setting('Ночной режим','Автозатемнение','moon',toggle('Ночной режим',s.nightEnabled,'id="quick-night"'))+setting('Ротация тем',s.themeAutoSwitch?'Автопереключение':'Одна активная тема','refresh',toggle('Ротация тем',s.themeAutoSwitch,'id="quick-rotate"'))+setting('Формат часов','Отображение времени','clock',toggle('24-часовой формат',s.hour24,'id="quick-hour"'))+setting('Экран','Погасить подсветку','moon',toggle('Экран выключен',s.screenSleep,'id="quick-sleep"')):'<p class="empty">Подключитесь для загрузки настроек.</p>')+
  '</div><div class="card">'+cardTitle('Подключение','<span class="badge '+(W?.connected?'green':'')+'">'+icon('wifi')+E(W?.connected?'В сети':'Локальный режим')+'</span>')+'<dl class="status-list"><div><dt>Сеть Wi-Fi</dt><dd>'+E(W?.ssid||'—')+'</dd></div><div><dt>IP-адрес</dt><dd>'+E(W?.ip||D?.ip||'—')+'</dd></div></dl></div></div></div>'+
  '<div class="section-head"><h2>Выберите тему экрана</h2><a class="tiny" href="#display">Все параметры '+icon('chevron')+'</a></div><div class="theme-grid">'+themes.map(themeCard).join('')+'</div>';
}
function themeOrder(sequence){
  const valid=sequence.filter(id=>themes.some(t=>t[0]===id)),order=[...new Set([...valid,...themes.map(t=>t[0])])];
  return '<div class="theme-order" id="theme-order">'+order.map(id=>{const t=themes.find(t=>t[0]===id);return '<div class="theme-order-row"><label><input type="checkbox" name="themeSequence" value="'+id+'" '+(valid.includes(id)?'checked':'')+'>'+E(t[2])+'</label><button class="icon-btn" type="button" data-shift="-1" aria-label="Поднять '+E(t[2])+'" title="Поднять"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><path d="m6 15 6-6 6 6"/></svg></button><button class="icon-btn" type="button" data-shift="1" aria-label="Опустить '+E(t[2])+'" title="Опустить"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><path d="m6 9 6 6 6-6"/></svg></button></div>'}).join('')+'</div>';
}
const paletteOptions=[['graphite','Графит'],['black','Чёрный'],['navy','Полночь'],['warm','Тёплый']];
const fontOptions=[['modern','Современный'],['digital','Цифровой'],['thin','Тонкий'],['bold','Жирный']];
const cardOptions=[['rounded','Скруглённые'],['square','Прямоугольные'],['outline','Контурные']];
const weatherLookOptions=[['outline','Контурные'],['filled','Залитые']];
const presets=[
 {name:'Графит',description:'Спокойный контраст',palette:'graphite',accent:'#91B8FF',hourColor:'#EFF4FF',minuteColor:'#EFF4FF',secondColor:'#91B8FF',clockFont:'modern',cardStyle:'rounded',weatherLook:'outline',clockScale:100},
 {name:'Полночь',description:'Глубокий синий',palette:'navy',accent:'#83B7FF',hourColor:'#D8E9FF',minuteColor:'#B5D4FF',secondColor:'#83B7FF',clockFont:'thin',cardStyle:'rounded',weatherLook:'outline',clockScale:105},
 {name:'Аврора',description:'Мятный акцент',palette:'black',accent:'#65DDD3',hourColor:'#EDFFF9',minuteColor:'#BAF8E7',secondColor:'#65DDD3',clockFont:'modern',cardStyle:'outline',weatherLook:'outline',clockScale:100},
 {name:'Тёплый свет',description:'Янтарь и кремовый',palette:'warm',accent:'#FFBE70',hourColor:'#FFF2DC',minuteColor:'#FFE0A6',secondColor:'#FFBE70',clockFont:'bold',cardStyle:'rounded',weatherLook:'filled',clockScale:95},
 {name:'Монохром',description:'Чистая типографика',palette:'black',accent:'#D2DBE7',hourColor:'#FFFFFF',minuteColor:'#E0E7F2',secondColor:'#9CA4B7',clockFont:'thin',cardStyle:'square',weatherLook:'outline',clockScale:110},
 {name:'Рубин',description:'Розовый неон',palette:'graphite',accent:'#FF8296',hourColor:'#FFF0F1',minuteColor:'#FFD1D7',secondColor:'#FF8296',clockFont:'digital',cardStyle:'outline',weatherLook:'filled',clockScale:95}
];
const appearanceFieldsKeys=['palette','clockScale','cardStyle','weatherLook','showHumidity','showWeatherIcon','hourColor','minuteColor','secondColor','clockFont','accent','showDate','showSeconds','showForecast','clockTitle'];
function appearanceStyle(s){
  return '<div class="section-mini"><span class="eyebrow">СТИЛЬ ЭКРАНА</span><h3>Готовые композиции</h3><p class="tiny">Примерьте палитру и шрифт, затем сохраните.</p></div><div class="preset-grid">'+presets.map((p,i)=>'<button class="preset-card" data-preset="'+i+'" type="button" aria-label="Пресет '+E(p.name)+'"><span class="preset-art palette-'+p.palette+'" style="--preset-accent:'+p.accent+'"><span style="color:'+p.hourColor+'">09</span><span style="color:'+p.minuteColor+'">:41</span><i></i></span><strong>'+E(p.name)+'</strong><small>'+E(p.description)+'</small></button>').join('')+'</div>'+
  '<div class="form-grid" style="margin-top:19px">'+selectField('Палитра','palette',paletteOptions,s.palette||'graphite')+selectField('Карточки','cardStyle',cardOptions,s.cardStyle||'rounded')+selectField('Шрифт часов','clockFont',fontOptions,s.clockFont||'modern')+selectField('Иконки погоды','weatherLook',weatherLookOptions,s.weatherLook||'outline')+'</div>'+
  '<div class="field" style="margin-top:16px"><div class="field-label">Размер часов</div>'+range('clockScale',s.clockScale??100,true,110,85)+'</div>';
}
function appearanceDetail(s){
  return '<div class="form-grid">'+field('Акцент','accent','color',color(s.accent))+field('Часы','hourColor','color',color(s.hourColor||'#eff4ff'))+field('Минуты','minuteColor','color',color(s.minuteColor||'#eff4ff'))+field('Секунды','secondColor','color',color(s.secondColor||'#91b8ff'))+'</div>'+
  '<div style="margin-top:16px">'+field('Заголовок часов','clockTitle','text',s.clockTitle||'','maxlength="24"','До 24 байт; пустое поле — стандартный заголовок.')+'</div>'+
  '<div class="custom-toggles">'+[['showDate','Дата'],['showSeconds','Секунды'],['showForecast','Прогноз'],['showHumidity','Влажность'],['showWeatherIcon','Иконка погоды']].map(([id,label])=>'<label class="custom-toggle-item"><span>'+label+'</span>'+toggle(label,s[id]!==false,'id="'+id+'"')+'</label>').join('')+'</div>'+
  '<div class="field-actions">'+action('Сбросить оформление','refresh','ghost','id="reset-style"')+'</div><div class="appearance-mini"><div class="mini-frame"><div id="appearance-mini-preview">'+cubePreview()+'</div></div><div><strong>Живой предпросмотр</strong><small>Изменения видны здесь сразу. Для применения на кубе сохраните экран.</small></div></div>';
}
function appearancePayload(){
  return {palette:value('palette'),clockScale:number('clockScale'),cardStyle:value('cardStyle'),weatherLook:value('weatherLook'),showHumidity:checked('showHumidity'),showWeatherIcon:checked('showWeatherIcon'),hourColor:value('hourColor'),minuteColor:value('minuteColor'),secondColor:value('secondColor'),clockFont:value('clockFont'),accent:value('accent'),showDate:checked('showDate'),showSeconds:checked('showSeconds'),showForecast:checked('showForecast'),clockTitle:value('clockTitle')};
}
function applyPreset(p){for(const k of appearanceFieldsKeys)if(k in p&&$('#'+k))uiSetValue(k,p[k]);refreshPreview()}
function updateThemeSelection(){
  $$('[data-theme]').forEach(b=>{const active=b.dataset.theme===displayThemeDraft;b.classList.toggle('active',active);b.setAttribute('aria-pressed',String(active));let tick=b.querySelector('.theme-check');if(!active&&tick)tick.remove();if(active&&!tick){tick=document.createElement('span');tick.className='theme-check';tick.setAttribute('aria-label','Выбрано');tick.innerHTML=icon('check');b.append(tick)}});
}
const appearanceAllow=['theme','brightness','nightEnabled','nightStart','nightEnd','nightBrightness','accent','hourColor','minuteColor','secondColor','dateFormat','hour24','blinkColon','clockFont','palette','clockScale','cardStyle','weatherLook','showHumidity','showWeatherIcon','animationEnabled','animationSpeed','showSeconds','showDate','showForecast','clockTitle','countdownDate','countdownLabel','themeAutoSwitch','themeInterval','themeSequence','worldOffset','worldLabel','photoTransition','layoutSlots','layoutTitle','layoutRects'];
function appearanceData(s){const o={};for(const k of appearanceAllow)if(Object.prototype.hasOwnProperty.call(s,k))o[k]=s[k];return o}
function profileNameCheck(v){const bytes=new TextEncoder().encode(v).length;return bytes>=1&&bytes<=32&&!/[\x00-\x1f\x7f]/.test(v)?true:'Название: от 1 до 32 байт без управляющих символов.'}
function profilesCard(){
  const profiles=Array.isArray(P?.profiles)?P.profiles:[];
  return '<div class="card">'+cardTitle('Профили оформления','<span class="badge">'+profiles.length+' / 4</span>')+'<p class="tiny" style="margin-bottom:13px">Сохраните текущие настройки внешнего вида на устройстве. Профили не меняют Wi-Fi, местоположение и защиту.</p><div class="profile-list">'+Array.from({length:4},(_,i)=>{const slot=i+1,p=profiles.find(x=>+x.slot===slot),valid=!!P;return '<div class="profile-row"><span class="profile-num">'+String(slot).padStart(2,'0')+'</span><div class="profile-info"><strong>'+E(p?.name||'Свободный слот')+'</strong><small>'+E(p?themeName(p.theme):'Сохраните оформление')+'</small></div><div class="profile-actions"><button type="button" class="icon-btn" data-profile-save="'+slot+'" title="Сохранить текущий профиль" aria-label="Сохранить текущий профиль '+slot+'" '+(!valid?'disabled':'')+'>'+icon('check')+'</button>'+(p?'<button type="button" class="icon-btn" data-profile-apply="'+slot+'" title="Применить профиль" aria-label="Применить профиль '+slot+'">'+icon('play')+'</button><button type="button" class="icon-btn" data-profile-delete="'+slot+'" title="Удалить профиль" aria-label="Удалить профиль '+slot+'">'+icon('trash')+'</button>':'')+'</div></div>'}).join('')+'</div><div class="field-divider"></div><h3 style="font-size:14px;margin-bottom:8px">Перенос оформления</h3><p class="tiny">Экспорт и импорт только внешнего вида, без паролей, ключей и личных файлов.</p><div class="field-actions">'+action('Экспорт JSON','download','ghost','id="appearance-export" '+(!S?'disabled':''))+'<label class="button ghost file-button">'+icon('update')+'Импорт JSON<input type="file" id="appearance-import" accept=".json,application/json" '+(!S?'disabled':'')+'></label></div></div>';
}
function validateAppearance(data){
  if(!data||typeof data!=='object'||Array.isArray(data))throw Error('Неверный формат оформления.');
  const result={},bools=['nightEnabled','hour24','blinkColon','showHumidity','showWeatherIcon','animationEnabled','showSeconds','showDate','showForecast','themeAutoSwitch'];
  const ranges={brightness:[0,100],nightStart:[0,1439],nightEnd:[0,1439],nightBrightness:[0,100],clockScale:[85,110],animationSpeed:[1,3],themeInterval:[5,3600],worldOffset:[-720,840]};
  const enums={theme:themes.map(t=>t[0]),palette:paletteOptions.map(t=>t[0]),clockFont:fontOptions.map(t=>t[0]),cardStyle:cardOptions.map(t=>t[0]),weatherLook:weatherLookOptions.map(t=>t[0]),dateFormat:['DMY','MDY','ISO'],photoTransition:['cut','wipe']};
  const textLimit={clockTitle:24,countdownLabel:28,worldLabel:24,layoutTitle:24};
  for(const [k,v] of Object.entries(data)){
    if(!appearanceAllow.includes(k))throw Error('Файл содержит неподдерживаемый параметр.');
    let valid=false;
    if(bools.includes(k))valid=typeof v==='boolean';else if(ranges[k])valid=Number.isInteger(v)&&v>=ranges[k][0]&&v<=ranges[k][1];else if(enums[k])valid=enums[k].includes(v);
    else if(['accent','hourColor','minuteColor','secondColor'].includes(k))valid=typeof v==='string'&&/^#[0-9a-f]{6}$/i.test(v);
    else if(textLimit[k])valid=typeof v==='string'&&new TextEncoder().encode(v).length<=textLimit[k]&&!/[\x00-\x1f\x7f]/.test(v);
    else if(k==='countdownDate'&&typeof v==='string'&&/^\d{4}-\d{2}-\d{2}$/.test(v)){const [y,m,d]=v.split('-').map(Number);valid=y>=1970&&y<=2099&&m>=1&&m<=12&&d>=1&&d<=new Date(Date.UTC(y,m,0)).getUTCDate()}
    else if(k==='layoutRects')valid=validLayout(data.layoutSlots||S?.layoutSlots||['clock','weather','date','timer'],v);
    else if(k==='layoutSlots')valid=Array.isArray(v)&&v.length===4&&v.every(x=>widgetOptions.some(o=>o[0]===x))&&v.some(x=>x!=='empty');
    else if(k==='themeSequence')valid=Array.isArray(v)&&v.length>=1&&v.length<=themes.length&&new Set(v).size===v.length&&v.every(x=>enums.theme.includes(x));
    if(!valid)throw Error('Недопустимый параметр оформления: '+k);result[k]=v;
  }
  if(!Object.keys(result).length)throw Error('Файл не содержит параметров оформления.');return result;
}
async function profileAction(action,slot,name){const payload={action,slot};if(name!==undefined)payload.name=name;P=await post('/profiles',payload);if(action==='apply'){const ok=await loadPage();flash(ok?'Профиль применён':'Куб принял профиль, повторное чтение недоступно.',!ok)}else{render();flash(action==='save'?'Профиль сохранён':'Профиль удалён')}}
function display(){
  const s=S||{},disable=!S?'disabled':'';
  return title('Экран','Настройте внешний вид экрана и смену оформления.','<button class="button primary" type="submit" form="display-form" '+disable+'>'+icon('check')+'Сохранить экран</button>')+
  '<form id="display-form"><fieldset class="display-fieldset" '+disable+'>'+
  '<div class="display-row">'+previewCard()+'<section class="card theme-library">'+cardTitle('Выбор темы','<span class="badge">'+themes.length+' ТЕМ</span>')+'<div class="theme-grid">'+themes.map(themeCard).join('')+'</div><p class="tiny" style="margin-top:12px">Тема меняется в предпросмотре; сохраните настройки, чтобы применить её на кубе.</p></section></div>'+
  '<div class="display-row"><section class="card" id="appearance-editor" tabindex="-1">'+cardTitle('Оформление')+appearanceStyle(s)+'</section><section class="card">'+cardTitle('Цвета и виджеты')+appearanceDetail(s)+'</section></div>'+
  '<div class="display-row"><section class="card">'+cardTitle('Экран и ориентация')+
  '<div class="field"><div class="field-label">Яркость</div>'+range('brightness',s.brightness??0,true)+'</div>'+
  '<div class="field-row"><div><strong>Экран выключен</strong><small>Погасить подсветку, сохраняя настройки.</small></div>'+toggle('Выключить экран',s.screenSleep,'id="screenSleep"')+'</div>'+
  '<div class="field-row"><div><strong>Анимации</strong><small>Движение и световые эффекты тем.</small></div>'+toggle('Анимации',s.animationEnabled!==false,'id="animationEnabled"')+'</div><div class="form-grid" style="margin-top:16px">'+selectField('Скорость анимаций','animationSpeed',[[1,'Медленно'],[2,'Обычно'],[3,'Быстро']],s.animationSpeed??2)+selectField('Ориентация экрана','rotation',[[0,'Портрет'],[1,'Альбомная вправо'],[2,'Перевёрнуто'],[3,'Альбомная влево'],[4,'Зеркально, портрет'],[5,'Зеркально, вправо'],[6,'Зеркально, перевёрнуто'],[7,'Зеркально, влево']],R?.rotation??4,'Для куба может требоваться отражение.')+selectField('Переход между фото','photoTransition',[['cut','Мгновенный'],['wipe','Построчное проявление']],s.photoTransition||'cut')+'</div></section>'+
  '<section class="card">'+cardTitle('Ночное расписание')+'<div class="field-row"><div><strong>Ночной режим</strong><small>Автоматическое затемнение по расписанию.</small></div>'+toggle('Ночной режим',s.nightEnabled,'id="nightEnabled"')+'</div><div class="form-grid" style="margin-top:16px">'+field('Начало','nightStart','time',asHHMM(s.nightStart??1320),'required')+field('Конец','nightEnd','time',asHHMM(s.nightEnd??420),'required')+'</div><div class="field" style="margin-top:16px"><div class="field-label">Ночная яркость</div>'+range('nightBrightness',s.nightBrightness??0,true)+'</div></section></div>'+
  '<div class="display-row"><section class="card">'+cardTitle('Мировое время')+'<div class="form-grid">'+field('Город / название','worldLabel','text',s.worldLabel||'Нью-Йорк','maxlength="24"')+selectField('Смещение от UTC','worldOffset',zoneOptions(),s.worldOffset??-300)+'</div><p class="tiny">Ручное смещение второго часового пояса для темы «Мировое время».</p></section>'+widgetEditor(s)+'</div>'+
  '<div class="display-row"><section class="card">'+cardTitle('Автопереключение тем')+'<div class="field-row"><div><strong>Цикл выбранных тем</strong><small>Укажите интервал и темы ниже.</small></div>'+toggle('Автопереключение тем',s.themeAutoSwitch,'id="themeAutoSwitch"')+'</div><div style="margin-top:16px">'+field('Интервал (сек.)','themeInterval','number',s.themeInterval??30,'min="5" max="3600" required')+'</div>'+themeOrder(s.themeSequence||[])+'</section>'+profilesCard()+'</div>'+
  '<div class="card display-save-bar"><div><strong>Применить изменения</strong><p class="tiny">Все настройки сохраняются на устройстве.</p></div><div class="field-actions">'+action('Отменить изменения','refresh','ghost','id="discard-display"')+submit('Сохранить экран')+'</div></div></fieldset></form>';
}
function zoneOptions(){const list=[];for(let n=-720;n<=840;n+=15)list.push([n,'UTC'+(n<0?'−':'+')+asHHMM(Math.abs(n))]);return list}
const widgetOptions=[['clock','Часы'],['date','Дата'],['weather','Погода'],['timer','Таймер'],['countdown','Отсчёт'],['label','Подпись'],['forecast','Прогноз'],['world','Мировое время'],['humidity','Влажность'],['wind','Ветер'],['pressure','Давление'],['uv','УФ-индекс'],['sun','Восход / закат'],['rain','Осадки'],['metric','Показатель'],['event','Событие'],['notification','Уведомление'],['empty','Пусто']];
const defaultRects=[[0,0,2,2],[2,0,2,2],[0,2,2,2],[2,2,2,2]];
function widgetRectValues(){const result=Array.from({length:4},(_,n)=>['x','y','w','h'].map(k=>$('#layoutRect'+n+k)));if(result.some(r=>r.some(e=>!e)))return null;return result.map(r=>r.map(e=>Number(e.value)))}
function validLayout(slots,rects){
  if(!Array.isArray(slots)||slots.length!==4||slots.every(v=>v==='empty')||!Array.isArray(rects)||rects.length!==4)return false;
  for(let i=0;i<4;i++){const r=rects[i];if(!Array.isArray(r)||r.length!==4||!r.every(Number.isInteger))return false;const[x,y,w,h]=r;if(x<0||y<0||w<2||h<2||x+w>4||y+h>4)return false;
    if(slots[i]==='empty')continue;for(let j=0;j<i;j++){if(slots[j]==='empty')continue;const[a,b,c,d]=rects[j];if(x<a+c&&x+w>a&&y<b+d&&y+h>b)return false}
  }return true
}
function widgetEditor(s){
  const slots=s.layoutSlots||['clock','weather','date','timer'],rects=validLayout(slots,s.layoutRects)?s.layoutRects:defaultRects;
  return '<section class="card" '+(page==='screens'?'id="appearance-editor" tabindex="-1"':'')+'>'+cardTitle('Конструктор экрана','<span class="badge">4 × 4</span>')+'<p class="tiny">Размещайте до четырёх виджетов. Перетаскивайте карточки и меняйте размеры за нижний угол; минимальный размер 2 × 2 клетки.</p>'+field('Название экрана','layoutTitle','text',s.layoutTitle||'','maxlength="24"','До 24 байт.')+'<small class="tiny" id="layout-title-count"></small>'+
    '<div class="layout-board" id="layout-board" aria-label="Сетка расположения виджетов">'+Array.from({length:4},(_,n)=>'<div class="layout-tile" data-layout-tile="'+n+'"><button class="layout-move" type="button" data-layout-move="'+n+'" aria-label="Переместить виджет '+(n+1)+'">'+icon('grid')+'<span>Виджет '+(n+1)+'</span></button><button type="button" class="layout-resize" data-layout-resize="'+n+'" aria-label="Изменить размер виджета '+(n+1)+'"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M7 17h10V7M11 13h2v-2"/></svg></button></div>').join('')+'</div><p class="tiny" id="layout-warning" role="status">Макет готов.</p>'+
    '<div class="layout-presets">'+[['quad','4 карточки'],['hero','Большой верх'],['sides','Две колонки'],['single','Один крупный'],['stack','Большой низ']].map(([k,label])=>'<button type="button" class="button ghost" data-layout-preset="'+k+'">'+label+'</button>').join('')+'</div>'+
    '<div class="widget-grid extended">'+slots.map((kind,n)=>'<div class="widget-item">'+selectField('Виджет '+(n+1),'layoutSlot'+n,widgetOptions,kind||'empty')+'<div class="widget-coordinates">'+['x','y','w','h'].map((k,j)=>selectField((['X','Y','Ширина','Высота'])[j],'layoutRect'+n+k,(j<2?[0,1,2]:[2,3,4]).map(v=>[v,String(v)]),rects[n][j])).join('')+'</div></div>').join('')+'</div><div class="field-actions">'+action('Примерить экран','monitor','ghost','id="widget-preview"')+'</div></section>';
}
function setWidgetRect(n,r){for(const [i,k] of ['x','y','w','h'].entries())uiSetValue('layoutRect'+n+k,r[i],false)}
function updateWidgetBoard(){
  const slots=widgetValues(),rects=widgetRectValues(),board=$('#layout-board');if(!slots||!rects||!board)return;
  const bytes=new TextEncoder().encode(value('layoutTitle').trim()).length,validTitle=bytes<=24;const counter=$('#layout-title-count');if(counter){counter.textContent=bytes+' / 24 байт';counter.classList.toggle('warning-text',!validTitle)}const ok=validLayout(slots,rects);board.classList.toggle('invalid',!ok);
  for(let n=0;n<4;n++){const tile=board.querySelector('[data-layout-tile="'+n+'"]'),[x,y,w,h]=rects[n];tile.hidden=slots[n]==='empty';tile.style.setProperty('--x',x);tile.style.setProperty('--y',y);tile.style.setProperty('--w',w);tile.style.setProperty('--h',h);tile.querySelector('.layout-move span').textContent=widgetOptions.find(v=>v[0]===slots[n])?.[1]||'Виджет'}
  $('#layout-warning').textContent=!validTitle?'Сократите название до 24 байт.':ok?'Макет готов. Предпросмотр использует точный рендерер куба.':'Виджеты пересекаются или выходят за границы. Исправьте макет перед сохранением.';$('#layout-warning').classList.toggle('warning-text',!ok||!validTitle);
}
function widgetPayload(requireName=false){const slots=widgetValues(),layoutRects=widgetRectValues();if(!validLayout(slots,layoutRects))throw Error('Макет: разместите хотя бы один виджет без пересечений в сетке.');const layoutTitle=value('layoutTitle').trim();if(new TextEncoder().encode(layoutTitle).length>24||requireName&&!layoutTitle)throw Error('Введите название экрана: от 1 до 24 байт.');return {layoutSlots:slots,layoutRects,layoutTitle}}
function layoutPreset(kind){
  const base=widgetValues()||['clock','weather','date','timer'],pick=(n)=>base[n]==='empty'?['clock','weather','date','timer'][n]:base[n];let slots,rects;
  if(kind==='hero'){slots=[pick(0),pick(1),pick(2),'empty'];rects=[[0,0,4,2],[0,2,2,2],[2,2,2,2],[0,0,2,2]]}
  else if(kind==='sides'){slots=[pick(0),pick(1),'empty','empty'];rects=[[0,0,2,4],[2,0,2,4],[0,0,2,2],[2,2,2,2]]}
  else if(kind==='single'){slots=[pick(0),'empty','empty','empty'];rects=[[0,0,4,4],[2,0,2,2],[0,2,2,2],[2,2,2,2]]}
  else if(kind==='stack'){slots=[pick(0),pick(1),pick(2),'empty'];rects=[[0,0,2,2],[2,0,2,2],[0,2,4,2],[0,0,2,2]]}
  else {slots=base.map((_,n)=>pick(n));rects=defaultRects}
  slots.forEach((v,n)=>{uiSetValue('layoutSlot'+n,v,false);setWidgetRect(n,rects[n])});pageDirty=true;updateWidgetBoard();refreshPreview();
}
function wireWidgetEditor(){
  const board=$('#layout-board');if(!board)return;updateWidgetBoard();on('layoutTitle','input',updateWidgetBoard);
  for(let n=0;n<4;n++){on('layoutSlot'+n,'change',updateWidgetBoard);for(const k of ['x','y','w','h'])on('layoutRect'+n+k,'change',()=>{const r=widgetRectValues()[n];r[0]=Math.max(0,Math.min(r[0],4-r[2]));r[1]=Math.max(0,Math.min(r[1],4-r[3]));setWidgetRect(n,r);updateWidgetBoard();pageDirty=true;refreshPreview()})}
  $$('[data-layout-preset]').forEach(b=>b.onclick=()=>layoutPreset(b.dataset.layoutPreset));
  let drag=null;board.addEventListener('pointerdown',e=>{const target=e.target.closest('[data-layout-move],[data-layout-resize]');if(!target||e.button!==0)return;const n=Number(target.dataset.layoutMove??target.dataset.layoutResize),rect=widgetRectValues()[n];drag={n,resize:'layoutResize'in target.dataset,rect,x:e.clientX,y:e.clientY,id:e.pointerId,target};target.setPointerCapture(e.pointerId);e.preventDefault()});
  board.addEventListener('pointermove',e=>{if(!drag||drag.id!==e.pointerId)return;const step=board.clientWidth/4,dx=Math.round((e.clientX-drag.x)/step),dy=Math.round((e.clientY-drag.y)/step),r=[...drag.rect];if(drag.resize){r[2]=Math.min(4-r[0],Math.max(2,r[2]+dx));r[3]=Math.min(4-r[1],Math.max(2,r[3]+dy))}else{r[0]=Math.min(4-r[2],Math.max(0,r[0]+dx));r[1]=Math.min(4-r[3],Math.max(0,r[1]+dy))}setWidgetRect(drag.n,r);pageDirty=true;updateWidgetBoard();refreshPreview()});
  function end(e){if(drag&&drag.id===e.pointerId){drag=null;updateWidgetBoard();refreshPreview()}}board.addEventListener('pointerup',end);board.addEventListener('pointercancel',end);
}
function screenLibraryCard(){
  const list=screenLibrary?.screens||[];
  return '<section class="card">'+cardTitle('Коллекция экранов','<span class="badge">'+list.filter(v=>!v.invalid).length+' / 6</span>')+'<p class="tiny">Сохраняйте свои макеты независимо от текущего экрана куба. Нажмите «Редактировать», чтобы изменить копию, или «Применить» для показа на устройстве.</p><div class="saved-screen-grid">'+Array.from({length:6},(_,n)=>{const slot=n+1,v=list.find(x=>+x.slot===slot),valid=v&&!v.invalid;return '<div class="saved-screen">'+(valid?cubePreview('widgets',slot):'<div class="saved-empty">'+icon('monitor')+'<span>'+(v?.invalid?'Повреждён':'Свободно')+'</span></div>')+'<strong>'+E(v?.layoutTitle||v?.name||'Экран '+slot)+'</strong><div class="saved-actions">'+action(valid?'Перезаписать':'Сохранить','check','ghost','data-screen-save="'+slot+'" '+(!screenLibrary?'disabled':''))+(valid?action('Редактировать','palette','ghost','data-screen-edit="'+slot+'"')+action('Применить','play','primary','data-screen-apply="'+slot+'"'):'')+(v?action('Удалить','trash','ghost','data-screen-delete="'+slot+'"'):'')+'</div></div>'}).join('')+'</div></section>';
}
function screensPage(){
  const settings={...(S||{}),...(screenDraft||{})};return title('Мои экраны','Создавайте свои композиции на сетке, сохраняйте и переключайте их.')+'<form id="screen-form"><div class="display-row">'+previewCard()+widgetEditor(settings)+'</div><div class="card display-save-bar"><div><strong>Показать текущий макет на кубе</strong><p class="tiny">Черновик сам по себе не меняет устройство.</p></div><div class="field-actions">'+submit('Применить макет')+'</div></div></form><div style="margin-top:18px">'+screenLibraryCard()+'</div>';
}
function asHHMM(m){m=Number(m);return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')}
function toMinutes(str){const [h,m]=str.split(':').map(Number);return h*60+m}
function clockPage(){
  const s=S||{},disable=!S?'disabled':'';
  const zones=[];for(let n=-720;n<=840;n+=15)zones.push([n,'UTC'+(n<0?'−':'+')+asHHMM(Math.abs(n))]);if(Number.isInteger(s.timezone)&&!zones.some(x=>x[0]===s.timezone))zones.push([s.timezone,'UTC'+(s.timezone<0?'−':'+')+asHHMM(Math.abs(s.timezone))]);
  return title('Дата и время','Настройте местное время, оформление и обратный отсчёт.')+'<div class="layout-grid"><form class="card" id="clock-form"><fieldset style="border:0;padding:0;margin:0" '+disable+'>'+cardTitle('Параметры времени')+
  '<div class="form-grid">'+selectField('Часовой пояс','timezone',zones,s.timezone??0,'Ручное смещение UTC.')+selectField('Формат часов','hour24',[[true,'24-часовой'],[false,'12-часовой']],s.hour24??true)+selectField('Формат даты','dateFormat',[['DMY','DD.MM.YYYY'],['MDY','MM/DD/YYYY'],['ISO','YYYY-MM-DD']],s.dateFormat||'DMY')+selectField('Шрифт часов','clockFont',[['modern','Современный'],['digital','Цифровой'],['thin','Тонкий'],['bold','Жирный']],s.clockFont||'modern')+'</div>'+
  '<div class="field-row"><div><strong>Авточасовой пояс</strong><small>Пояс выбранного города, иначе ручное смещение.</small></div>'+toggle('Авточасовой пояс',s.timezoneAuto,'id="timezoneAuto"')+'</div>'+
  '<div class="field-row"><div><strong>Мигание двоеточия</strong><small>Мигать разделителем каждую секунду.</small></div>'+toggle('Мигание двоеточия',s.blinkColon,'id="blinkColon"')+'</div>'+
  '<div class="field-row"><div><strong>Отображать секунды</strong><small>Управление дополнительным индикатором секунд.</small></div>'+toggle('Секунды',s.showSeconds!==false,'id="showSeconds"')+'</div>'+
  '<div class="field-row"><div><strong>Отображать дату</strong><small>Дата на экране часов.</small></div>'+toggle('Дата',s.showDate!==false,'id="showDate"')+'</div><div style="margin-top:16px">'+field('Заголовок часов','clockTitle','text',s.clockTitle||'','maxlength="24"','До 24 байт; пустое поле — стандартный заголовок.')+'</div>'+
  '<div class="field-divider"></div><h3 style="font-size:14px;margin-bottom:12px">Цвета часов</h3><div style="display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px">'+field('Часы','hourColor','color',color(s.hourColor||'#eff4ff'))+field('Минуты','minuteColor','color',color(s.minuteColor||'#eff4ff'))+field('Секунды','secondColor','color',color(s.secondColor||'#91b8ff'))+'</div>'+
  '<div class="field-divider"></div><h3 style="font-size:14px;margin-bottom:12px">Отсчёт</h3><div class="form-grid">'+field('Целевая дата','countdownDate','date',s.countdownDate||'','required')+field('Название','countdownLabel','text',s.countdownLabel||'','maxlength="28"')+'</div><div class="field-actions">'+submit('Сохранить время')+'</div></fieldset></form><div class="stack">'+previewCard()+
  '<form class="card" id="ntp-form">'+cardTitle('Сетевое время','<span class="badge '+(N?.status?.lastOk?'green':'')+'">'+E(N?.status?.lastOk?'Синхронизировано':'Не синхронизировано')+'</span>')+
  field('Сервер NTP','ntpServer','text',N?.config?.ntp_server||'','required maxlength="128"','Пример: pool.ntp.org')+'<dl class="status-list"><div><dt>Последняя синхронизация</dt><dd>'+E(N?.status?.lastSyncTime?new Date(N.status.lastSyncTime*1000).toLocaleString('ru-RU'):'Никогда')+'</dd></div><div><dt>Статус</dt><dd>'+E(N?.status?.lastStatus?localMessage(N.status.lastStatus,'Состояние'):'—')+'</dd></div></dl><div class="field-actions">'+submit('Сохранить сервер')+action('Синхронизировать','refresh','ghost','id="sync-time"')+'</div></form></div></div>';
}
function timerValue(){
  if(!T)return 0;const r=Number.isFinite(+T.remainingMs)?+T.remainingMs:(+T.remainingSeconds||0)*1000;
  return Math.max(0,r-(T.state==='running'?Math.max(0,performance.now()-timerReadAt):0))
}
function formatTimer(seconds){seconds=Math.ceil(Math.max(0,seconds));return [Math.floor(seconds/3600),Math.floor(seconds/60)%60,seconds%60].map(n=>String(n).padStart(2,'0')).join(':')}
const timerStateLabel=s=>({idle:'Готов к запуску',running:'Отсчёт идёт',paused:'Пауза',finished:'Время вышло'})[s]||'Нет данных';
function smartToolsCard(){
  const u=U||{},mode=u.mode||'timer',state=u.state||'idle';const label=({timer:'Таймер',pomodoro:'Pomodoro',stopwatch:'Секундомер'})[mode]||'—';
  return '<div class="display-row" style="margin-bottom:18px"><form class="card" id="tools-form">'+cardTitle('Режим работы','<span class="badge" id="tools-mode">'+E(label)+'</span>')+selectField('Инструмент','toolsMode',[['timer','Таймер'],['pomodoro','Pomodoro'],['stopwatch','Секундомер']],mode)+'<div class="form-grid" id="tools-minutes-group" style="margin-top:12px">'+field('Таймер (сек.)','toolsDuration','number',Math.max(1,Math.min(10800,u.durationSeconds||1500)),'min="1" max="10800" required')+'</div><div class="form-grid" id="tools-pomo-group" style="margin-top:12px">'+field('Работа (мин.)','pomoWork','number',25,'min="1" max="180" required')+field('Отдых (мин.)','pomoBreak','number',5,'min="1" max="60" required')+'</div><div class="field-actions">'+submit('Запустить режим')+'</div><p class="tiny">При активном режиме отсчёт продолжает работать без браузера; после перезапуска куба состояние сбрасывается.</p></form><section class="card">'+cardTitle('Состояние инструмента','<span class="badge" id="tools-state">'+E(timerStateLabel(state))+'</span>')+'<div class="smart-counter"><span id="tools-phase">'+(u.phase==='break'?'Перерыв':'')+'</span><strong id="tools-seconds">'+E(formatTimer(u.seconds||0))+'</strong></div><div class="field-actions">'+action('Пауза','stop','ghost','id="tools-pause" '+(state!=='running'?'disabled':''))+action('Продолжить','play','ghost','id="tools-resume" '+(state!=='paused'?'disabled':''))+action('Сброс','refresh','ghost','id="tools-reset"')+'</div><div id="tools-alert" class="help warn" '+(!u.alertActive?'hidden':'')+'><span id="tools-alert-label">'+E(u.alertLabel||'Уведомление')+'</span><div class="field-actions">'+action('Закрыть оповещение','check','ghost','id="tools-dismiss"')+'</div></div></section></div>';
}
function setToolsState(data){U=data;toolsReadAt=performance.now()}
function updateToolsVisual(){
  const u=U;if(!u||!$('#tools-seconds'))return;
  const elapsed=u.state==='running'?Math.floor((performance.now()-toolsReadAt)/1000):0,sec=u.mode==='stopwatch'?Math.min(86400,(u.seconds||0)+elapsed):Math.max(0,(u.seconds||0)-elapsed);
  $('#tools-seconds').textContent=formatTimer(sec);
  $('#tools-mode').textContent=({timer:'Таймер',pomodoro:'Pomodoro',stopwatch:'Секундомер'})[u.mode]||'—';
  $('#tools-state').textContent=timerStateLabel(u.state);
  $('#tools-phase').textContent=u.mode==='pomodoro'?(u.phase==='break'?'Перерыв':'Работа'):'';
  $('#tools-pause').disabled=u.state!=='running';$('#tools-resume').disabled=u.state!=='paused';$('#tools-alert').hidden=!u.alertActive;$('#tools-alert-label').textContent=u.alertLabel||'Оповещение';
}
async function toolsAction(payload){
  if(payload.action==='start'&&U?.state==='running'&&!(await confirmAction('Заменить текущий инструмент?')))return;
  const data=await post('/tools',payload);setToolsState(data.mode?data:await api('/tools'));updateToolsVisual();updateTimerVisual();flash('Инструмент обновлён');
}
function timerPage(){
  const duration=T?.durationSeconds||(S?.timerMin||25)*60,remain=Math.ceil(timerValue()/1000),state=T?.state||'idle';
  return title('Таймер и часы','Таймер, Pomodoro и секундомер выполняются на самом кубе.')+smartToolsCard()+
  '<div class="layout-grid"><div class="card timer-card">'+cardTitle('Оставшееся время','<span class="badge" id="timer-state">'+E(timerStateLabel(T?.state))+'</span>')+
  '<div class="timer-dial" id="timer-dial"><div class="timer-inner"><span class="eyebrow">ЧАСЫ : МИНУТЫ : СЕКУНДЫ</span><strong id="timer-value">'+E(formatTimer(remain))+'</strong><span class="muted" id="timer-detail">'+E(timerStateLabel(T?.state))+'</span></div></div>'+
  '<div class="field-actions timer-actions">'+action('Пауза','stop','ghost','id="timer-pause" '+(state!=='running'?'disabled':''))+action('Продолжить','play','primary','id="timer-resume" '+(state!=='paused'?'disabled':''))+action('Сброс','refresh','ghost','id="timer-reset" '+(!T?'disabled':''))+'</div><p class="tiny" style="text-align:center;margin-top:12px">Таймер выполняется на устройстве. После перезагрузки отсчёт сбрасывается.</p></div>'+
  '<form class="card" id="timer-form">'+cardTitle('Новый таймер')+'<div style="display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:11px">'+selectField('Часы','timerHours',Array.from({length:4},(_,n)=>[n,uiPad(n)]),Math.floor(duration/3600))+selectField('Минуты','timerMinutes',Array.from({length:60},(_,n)=>[n,uiPad(n)]),Math.floor(duration/60)%60)+selectField('Секунды','timerSeconds',Array.from({length:60},(_,n)=>[n,uiPad(n)]),duration%60)+'</div><div class="timer-presets">'+[1,5,10,25,45,60].map(n=>'<button class="button ghost" type="button" data-timer-preset="'+n+'">'+n+' мин</button>').join('')+'</div><div class="help" style="margin-top:16px">Длительность от 1 секунды до 3 часов. Откройте страницу в любое время, чтобы проверить отсчёт.</div><div class="field-actions"><button class="button primary" type="submit" '+(!T?'disabled':'')+'>'+icon('play')+'Запустить</button></div><div class="field-divider"></div>'+field('Длительность по умолчанию (мин)','timerMin','number',S?.timerMin??25,'min="1" max="180"','При выборе темы таймера.')+'<div class="field-actions">'+action('Сохранить длительность','check','ghost','id="timer-default"')+'</div></form></div>';
}
function setTimerState(data){T=data;timerReadAt=performance.now()}
function updateTimerVisual(){
  const val=$('#timer-value');if(!val||!T)return;
  const r=timerValue(),duration=+T.durationSeconds||1;
  val.textContent=formatTimer(r/1000);$('#timer-state').textContent=timerStateLabel(T.state);$('#timer-detail').textContent=timerStateLabel(T.state);
  $('#timer-dial').style.setProperty('--timer-progress',Math.max(0,Math.min(100,r/(duration*1000)*100))+'%');
  $('#timer-pause').disabled=T.state!=='running';$('#timer-resume').disabled=T.state!=='paused';$('#timer-reset').disabled=false;
}
async function timerAction(action,durationSeconds){
  if(action==='start'&&T?.state==='running'&&!(await confirmAction('Заменить текущий таймер новым?')))return;
  const payload={action};if(action==='start')payload.durationSeconds=durationSeconds;
  const data=await post('/timer',payload);setTimerState(data.state?data:await api('/timer'));updateTimerVisual();flash('Таймер обновлён');
}
function precipCard(w){if(!Array.isArray(w.hourPrecip)||!w.hourPrecip.length)return '<p class="tiny">Расширенные показатели предоставляются Open-Meteo, если доступны для выбранного города.</p>';return '<div class="field-divider"></div>'+cardTitle('Вероятность осадков')+'<div class="precip-chart">'+w.hourPrecip.slice(0,12).map((v,n)=>'<div><span>'+E(v)+'%</span><i style="height:'+Math.max(0,Math.min(100,+v||0))+'%"></i><small>'+E(Number.isInteger(w.precipStartHour)?String((w.precipStartHour+n)%24).padStart(2,'0')+':00':'+'+(n+1)+'ч')+'</small></div>').join('')+'</div>'}
function weatherConditions(s=S||{},w=D?.weather||{}){return cardTitle('Текущие условия','<span class="badge '+(w.available&&!w.stale&&!weatherUpdatePending?'green':'')+'">'+(weatherUpdatePending?'Обновление':w.available?(w.stale?'Кэш':'Доступно'):'Недоступно')+'</span>')+(weatherUpdatePending||w.stale||w.status?'<p class="tiny" style="margin-top:5px">'+E(w.status||'Ожидаются новые погодные данные')+'</p>':'')+
  '<div style="display:flex;align-items:center;gap:23px;padding:12px 0 21px"><span style="display:flex;color:#a6c4fa;width:65px;height:65px">'+icon(weatherIcon(w.code,w.description)).replace('viewBox','style="width:65px;height:65px" viewBox')+'</span><div><strong style="font-size:44px;font-weight:450;line-height:1">'+E(w.available?temp(w.temp):'—')+'</strong><p style="font-size:13px;color:#aebbd0;margin-top:5px">'+E(w.available?(w.city||s.city||''):'Нет данных о погоде')+'</p></div></div><dl class="status-list"><div><dt>Условия</dt><dd>'+E(w.available?weatherDesc(w.description):'—')+'</dd></div><div><dt>Влажность</dt><dd>'+E(w.available&&Number.isFinite(+w.humidity)?w.humidity+'%':'—')+'</dd></div><div><dt>Ветер</dt><dd>'+E(w.windKph!=null?w.windKph+' км/ч':'—')+'</dd></div><div><dt>Давление</dt><dd>'+E(w.pressureHpa!=null?w.pressureHpa+' гПа':'—')+'</dd></div><div><dt>УФ-индекс</dt><dd>'+E(w.uv??'—')+'</dd></div><div><dt>Восход / закат</dt><dd>'+E((w.sunrise||'—')+' / '+(w.sunset||'—'))+'</dd></div></dl>'+precipCard(w)+'<div class="field-divider"></div>'+cardTitle('Прогноз на 3 дня')+
  (w.available&&Array.isArray(w.forecast)&&w.forecast.length?'<div class="cards">'+w.forecast.slice(0,3).map(f=>metric(forecastDay(f.day),temp(f.temp)+(Number.isFinite(+f.minTemp)&&f.minTemp!==null?' / '+temp(f.minTemp):''),weatherIcon(f.code))).join('')+'</div>':'<p class="muted">Прогноз недоступен.</p>');}
function updateWeatherConditions(){const el=$('#weather-condition-card');if(el)el.innerHTML=weatherConditions()}
function weatherPage(){
  const s=S||{},w=D?.weather||{};
  const gifs=(M?.files||[]).filter(f=>f.valid!==false&&/\.gif$/i.test(f.name)&&f.width>0&&f.height>0&&f.width<=80&&f.height<=80);
  const selected=s.weatherMedia||'';const mediaOptions=[['','Только иконка погоды'],...gifs.map(f=>[f.name,f.name])];if(selected&&!mediaOptions.some(o=>o[0]===selected))mediaOptions.push([selected,selected]);
  return title('Погода','Текущая погода и прогноз на три дня.',action('Обновить погоду','refresh','ghost','id="weather-refresh"'))+'<div class="layout-grid"><form class="card" id="weather-form"><fieldset style="border:0;padding:0;margin:0" '+(!S?'disabled':'')+'>'+cardTitle('Местоположение и единицы')+
  '<div class="form-grid">'+field('Город','city','text',s.city||'','maxlength="80" placeholder="Москва"','Введите название города кириллицей или латиницей.')+field('Код страны (необязательно)','country','text',s.country||'','maxlength="2" placeholder="RU"','Двухбуквенный код страны, например RU.')+selectField('Единица температуры','celsius',[[true,'Цельсий (°C)'],[false,'Фаренгейт (°F)']],s.celsius??true)+'</div><div class="field-divider"></div>'+cardTitle('Источник погоды')+
  selectField('Поставщик данных','weatherProvider',[['meteo','Open-Meteo · бесплатно, без ключа'],['owm','OpenWeather · свой ключ']],s.weatherKeySet?'owm':'meteo')+
  '<p id="weather-meteo-note" class="help" style="margin-top:12px">Введите город и сохраните настройки: ключ не требуется. Погода предоставляется <a href="https://open-meteo.com/" target="_blank" rel="noopener noreferrer" style="text-decoration:underline">Open-Meteo</a> (бесплатный публичный API для личного некоммерческого использования).<span id="weather-clear-warning" '+(!s.weatherKeySet?'hidden':'')+'><br>При сохранении старый ключ OpenWeather будет удалён.</span></p>'+
  '<div id="weather-owm-fields" style="margin-top:12px" '+(!s.weatherKeySet?'hidden':'')+'><div class="form-grid">'+field('ID города (необязательно)','cityId','number',s.cityId||0,'min="0" max="999999999"','Числовой ID OpenWeather. 0 — использовать название города.')+field('API-ключ OpenWeather','weatherKey','password','','maxlength="96" autocomplete="new-password" placeholder="'+(s.weatherKeySet?'Ключ сохранён':'Введите API-ключ')+'"',s.weatherKeySet?'Пустое поле сохраняет текущий ключ.':'Для OpenWeather требуется ваш собственный ключ.')+'</div></div>'+
  '<div class="field-row"><div><strong>Показывать прогноз</strong><small>Прогноз на три дня на экране часов.</small></div>'+toggle('Прогноз',s.showForecast!==false,'id="showForecast"')+'</div><div style="margin-top:14px">'+field('Интервал погоды (мин)','weatherInterval','number',s.weatherInterval??20,'min="20" max="180" required')+'</div>'+
  '<div class="field-divider"></div>'+selectField('Анимация погоды','weatherMedia',mediaOptions,selected,'Выберите загруженный GIF размером до 80 × 80 пикселей.')+
  '<p id="weather-save-state" class="help '+(weatherSaveError?'warn':'')+'" '+(!weatherSaveNotice?'hidden':'')+'>'+E(weatherSaveNotice)+'</p><div class="field-actions">'+submit('Сохранить погоду')+'</div></fieldset></form><div class="stack"><div class="card" id="weather-condition-card">'+weatherConditions(s,w)+'</div>'+previewCard()+'</div></div>';
}
function mediaPage(){
  const s=S||{},m=M||{},files=m.files||[],ratio=m.totalBytes?Math.min(100,m.usedBytes/m.totalBytes*100):0;
  return title('Медиатека','Загружайте фотографии и GIF-анимации.',action('Остановить показ','stop','ghost','id="media-stop"'))+
  '<div class="layout-grid"><div class="stack"><div class="card">'+cardTitle('Медиатека','<span class="badge">'+files.length+' ФАЙЛ'+(files.length%10===1&&files.length%100!==11?'':files.length%10>=2&&files.length%10<=4&&(files.length%100<12||files.length%100>14)?'А':'ОВ')+'</span>')+
  '<div class="metric"><span class="icon-tile">'+icon('storage')+'</span><div style="width:100%"><small>Память устройства</small><strong>'+E(M?fmtSize(m.freeBytes)+' свободно из '+fmtSize(m.totalBytes):'—')+'</strong><div class="storage-bar"><span style="width:'+ratio+'%"></span></div></div></div>'+
  '<div class="list-toolbar">'+field('Поиск','mediaSearch','search','','placeholder="Имя файла"')+selectField('Формат','mediaFilter',[['all','Все'],['gif','GIF'],['jpg','JPG']],'all')+selectField('Сортировка','mediaSort',[['name','По имени'],['size','По размеру'],['default','Как загружено']],'default')+'</div><div class="table-wrap" style="margin-top:12px"><table><thead><tr><th>Файл</th><th>Размер</th><th>Действия</th></tr></thead><tbody id="media-rows">'+
  (files.length?files.map((f,i)=>'<tr data-media-row="'+i+'"><td><span class="network-ssid">'+icon('image')+'<span>'+E(f.name)+(f.name===m.current?' <span class="badge green">Активный</span>':'')+'<small class="tiny" style="display:block">'+E(f.width&&f.height?f.width+' × '+f.height:'')+'</small></span></span></td><td>'+E(fmtSize(f.size))+'</td><td><div class="table-actions"><button class="icon-btn" type="button" data-preview="'+i+'" title="Предпросмотр" aria-label="Предпросмотр '+E(f.name)+'">'+icon('eye')+'</button><button class="icon-btn" type="button" data-play="'+i+'" title="Показать '+E(f.name)+'" aria-label="Показать '+E(f.name)+'">'+icon('play')+'</button><button class="icon-btn" type="button" data-download="'+i+'" title="Скачать" aria-label="Скачать '+E(f.name)+'">'+icon('download')+'</button><button class="icon-btn" type="button" data-rename="'+i+'" title="Переименовать" aria-label="Переименовать '+E(f.name)+'">'+icon('palette')+'</button><button class="icon-btn" type="button" data-delete="'+i+'" title="Удалить '+E(f.name)+'" aria-label="Удалить '+E(f.name)+'">'+icon('trash')+'</button></div></td></tr>').join(''):'<tr><td colspan="3" class="empty">'+(M?'На кубе нет медиафайлов.':'Подключитесь для загрузки файлов.')+'</td></tr>')+
  '</tbody></table></div><div class="field-actions">'+action('Обновить список','refresh','ghost','id="media-refresh"')+action('Удалить всё','trash','danger','id="media-clear" '+(!files.length?'disabled':''))+'</div></div>'+
  '<form class="card" id="album-form"><fieldset style="border:0;padding:0;margin:0" '+(!S?'disabled':'')+'>'+cardTitle('Настройки показа')+
  '<div class="field-row"><div><strong>Автопоказ изображений</strong><small>Перебирать файлы в режиме фотоальбома.</small></div>'+toggle('Автопоказ изображений',s.autoSwitch,'id="autoSwitch"')+'</div><div style="margin-top:16px">'+field('Интервал фото (сек.)','photoSeconds','number',s.photoSeconds??10,'min="1" max="3600" required','Интервал для фото; GIF сохраняют скорость анимации.')+'</div><div class="field-actions">'+submit('Сохранить параметры показа')+'</div></fieldset></form></div><div class="stack"><div class="card">'+cardTitle('Загрузить медиа')+
  '<form id="media-upload-form"><div class="file-drop" id="media-drop">'+icon('update')+'<label for="media-file">Перетащите фото или GIF сюда</label><small>JPG, PNG, WebP, GIF · обработка в браузере</small><input type="file" id="media-file" accept="image/jpeg,image/png,image/webp,image/gif,image/bmp,image/avif,.jpg,.jpeg,.png,.webp,.gif,.bmp,.avif" required></div><div class="form-grid" style="margin-top:14px">'+selectField('Размер','mediaSize',[[240,'240 × 240 · экран'],[80,'80 × 80 · погода']],240)+selectField('Масштабирование','mediaMode',[['fit','Вписать целиком'],['fill','Заполнить / обрезать']], 'fit')+'</div><div class="field" style="margin-top:12px"><div class="field-label">Качество фото</div>'+range('mediaQuality',82,true,95,35)+'</div><div class="field-row"><div><strong>Без преобразования</strong><small>Только совместимый JPG или GIF из готового файла.</small></div>'+toggle('Без преобразования',false,'id="mediaOriginal"')+'</div><div id="converted-preview" class="converted-preview" hidden><img alt="Подготовленный файл"><div><strong id="converted-name"></strong><small id="converted-info"></small></div></div><p class="tiny" id="media-prep-status">Конвертация выполняется на компьютере, не расходуя ОЗУ куба.</p><div class="field-actions">'+action('Подготовить','refresh','ghost','id="media-prepare"')+submit('Загрузить файл')+'</div></form></div>'+previewCard()+'</div></div>';

}
function networkPage(){
  const w=W||{};
  return title('Wi-Fi','Подключите куб к локальной сети 2,4 ГГц.',action('Поиск сетей','refresh','primary','id="wifi-scan"'))+
  '<div class="layout-grid"><div class="card">'+cardTitle('Доступные сети','<span class="badge">'+scanResults.length+' НАЙДЕНО</span>')+
  '<div class="list-toolbar network-toolbar">'+field('Поиск сети','wifiSearch','search','','placeholder="Имя Wi-Fi"')+selectField('Сортировка','wifiSort',[['signal','По сигналу'],['name','По имени'],['channel','По каналу']],'signal')+'</div><div class="table-wrap"><table><thead><tr><th>Сеть</th><th>Сигнал</th><th>Канал</th><th></th></tr></thead><tbody id="wifi-rows">'+
  (scanResults.length?scanResults.map((n,i)=>'<tr data-wifi-row="'+i+'"><td><span class="network-ssid">'+icon('wifi')+'<span>'+E(n.ssid||'(Скрытая сеть)')+'<small class="tiny" style="display:block">'+E((n.enc!==undefined&&Number(n.enc)!==0&&Number(n.enc)!==7)?'Защищена':'Открыта')+'</small></span></span></td><td>'+E(n.rssi)+' dBm</td><td>'+E(n.channel??'—')+'</td><td><button class="button ghost" type="button" data-network="'+i+'">Выбрать</button></td></tr>').join(''):'<tr><td colspan="4" class="empty">Запустите поиск доступных сетей.</td></tr>')+
  '</tbody></table></div></div><div class="stack"><form class="card" id="wifi-form">'+cardTitle('Настройка сети')+
  field('Имя сети (SSID)','ssid','text',w.ssid||'','maxlength="32" required')+'<div style="margin-top:13px">'+field('Пароль','password','password','','maxlength="64" autocomplete="new-password"','Оставьте пустым только для открытой сети.')+'</div><div class="field-row"><span class="tiny">Показать пароль</span>'+toggle('Показать пароль',false,'id="show-wifi-password"')+'</div><p class="help" style="margin-top:14px">После подключения IP-адрес может измениться. Посмотрите новый адрес на экране куба или подключитесь к точке восстановления.</p>'+(!w.connected?'<p class="help" style="margin-top:10px">Подключитесь к точке MagicCube. Заводской пароль Wi-Fi: 88888888. Откройте локальный IP-адрес на экране куба. Пароль известен всем владельцам этой прошивки, поэтому используйте точку только в доверенном месте.</p>':'')+'<p class="tiny" style="margin-top:10px">'+(authEnabled?'Защита токеном включена.':'Управление доступно устройствам в вашей сети.')+' Используйте доверенную Wi-Fi сеть и не открывайте локальную панель в интернет.</p><div class="field-actions">'+submit('Подключиться к Wi-Fi')+action('Очистить поля','refresh','ghost','id="wifi-clear"')+'</div></form>'+
  '<div class="card">'+cardTitle('Состояние сети','<span class="badge '+(w.connected?'green':'')+'">'+E(w.connected?'Подключено':'Не подключено')+'</span>')+'<dl class="status-list"><div><dt>Сеть</dt><dd>'+E(w.ssid||'—')+'</dd></div><div><dt>IP-адрес</dt><dd>'+E(w.ip||D?.ip||'—')+'</dd></div></dl></div></div></div>';
}
function updatesPage(){
  return title('Обновления','Обновляйте прошивку и файловую систему для вашей модели.')+'<div class="layout-grid"><form class="card" id="ota-form">'+cardTitle('Установить обновление')+
  selectField('Тип обновления','otaType',[['firmware','Прошивка (.bin)'],['filesystem','Файловая система (.bin)']],'firmware')+
  '<div class="file-drop" style="margin-top:16px">'+icon('update')+'<label for="ota-file">Выберите BIN-файл</label><small>Используйте только проверенные файлы xCodeOn для HelloCubic Lite.</small><input id="ota-file" type="file" accept=".bin,application/octet-stream" required></div><div class="storage-bar" id="ota-progress"><span style="width:0%"></span></div><p id="ota-status" class="tiny">Готово к установке</p><div class="field-actions">'+submit('Установить обновление')+action('Отмена','stop','danger','id="ota-cancel"')+action('Проверить статус','refresh','ghost','id="ota-query"')+'</div></form><div class="stack"><div class="card">'+cardTitle('Устройство')+'<dl class="status-list"><div><dt>Прошивка</dt><dd>'+E(D?.version||'—')+'</dd></div><div><dt>Модель</dt><dd>HelloCubic Lite</dd></div><div><dt>Платформа</dt><dd>ESP8266 · 4 MB</dd></div></dl></div><div class="card">'+cardTitle('Перед обновлением')+'<div class="help warn">Сначала сохраните полную резервную копию флеш-памяти. Обновление файловой системы неатомарно и заменяет настройки, личные медиа и веб-интерфейс. Не отключайте питание. Используйте файлы и разметку из инструкции.</div><div class="field-actions">'+action('Перезагрузить устройство','power','ghost','id="restart"')+'</div></div></div></div>';
}
function diagnosticsPage(){return title('Диагностика','Информация о подключении, памяти и состоянии устройства.',action('Перезапуск','power','ghost','id="restart"'))+'<div class="cards" style="margin-bottom:18px">'+metric('Свободно ОЗУ',D?fmtSize(D.heap):'—','chip')+metric('IP-адрес',D?.ip||W?.ip||'—','wifi')+metric('Прошивка',D?.version||'—','update')+'</div><div class="card" style="margin-bottom:18px">'+cardTitle('Состояние устройства')+'<dl class="status-list"><div><dt>Время работы</dt><dd>'+E(Number.isFinite(D?.uptimeSeconds)?formatTimer(D.uptimeSeconds):'—')+'</dd></div><div><dt>Сигнал Wi-Fi</dt><dd>'+E(Number.isFinite(D?.rssi)?D.rssi+' dBm':'—')+'</dd></div><div><dt>Крупнейший свободный блок памяти</dt><dd>'+E(D?.heapMaxBlock!=null?fmtSize(D.heapMaxBlock):'—')+'</dd></div><div><dt>Свободная IRAM (GIF / HTTPS)</dt><dd>'+E(D?.iramHeap!=null?fmtSize(D.iramHeap):'—')+'</dd></div><div><dt>Крупнейший блок IRAM</dt><dd>'+E(D?.iramMaxBlock!=null?fmtSize(D.iramMaxBlock):'—')+'</dd></div>'+(D?.gifFps10!=null?'<div><dt>GIF: фактический / целевой FPS</dt><dd>'+E((D.gifFps10/10).toFixed(1)+' / '+(D.gifTargetFps10/10).toFixed(1))+'</dd></div><div><dt>GIF: время кадра / остановки декодера</dt><dd>'+E(D.gifRenderMs+' мс / '+D.gifSuspensions)+'</dd></div>':'')+'<div><dt>Свободное место для обновления</dt><dd>'+E(D?.flashFree!=null?fmtSize(D.flashFree):'—')+'</dd></div><div><dt>Фактическая яркость</dt><dd>'+E(D?.actualBrightness!=null?D.actualBrightness+'%':'—')+'</dd></div><div><dt>Причина перезапуска</dt><dd>'+E(D?.resetReason||'—')+'</dd></div></dl></div>'}
function securityPage(){
  const known=authKnown,on=authEnabled,ready=authVerified;
  const state='<div class="security-state '+(known&&on?'safe':'open')+'"><span class="icon-tile">'+icon('lock')+'</span><div><strong>'+(!known?'Проверка состояния…':on?'Защита токеном включена':'Защита токеном выключена')+'</strong><p>'+(!known?'Подключитесь к устройству.':on?(ready?'Доступ подтверждён в этом браузере.':'Для управления нужен действующий токен.'):'Вход не требуется. Управление доступно устройствам в вашей доверенной локальной сети; сохраняется базовая защита от чужих веб-запросов.')+'</p></div></div>';
  const hint='<p class="help" style="margin-top:16px">Токен хранится на кубе. В браузере он сохраняется только на время сессии, в том числе при обновлении страницы. Не открывайте панель в интернет: локальное соединение HTTP не шифруется.</p>';
  const note='<p class="tiny" style="margin-top:12px">Это отдельная настройка доступа к панели. Пароль Wi-Fi и необязательный ключ погоды не меняются.</p>';
  if(!known)return title('Безопасность','Дополнительная защита управления.')+'<div class="card">'+state+'</div>';
  if(on&&!ready)return title('Безопасность','Введите токен для доступа к устройству.')+'<div class="layout-grid"><form class="card" id="auth-login-form">'+cardTitle('Вход')+state+field('Токен устройства','loginToken','password','','required maxlength="64" autocomplete="current-password"','Введите установленный токен.')+'<div class="field-row"><span class="tiny">Показать токен</span>'+toggle('Показать токен',false,'id="show-login-token"')+'</div><div class="field-actions">'+submit('Войти')+'</div>'+hint+note+'</form></div>';
  const label=on?'Новый токен':'Создать токен';
  return title('Безопасность','Необязательная защита локальной панели токеном.')+'<div class="layout-grid"><form class="card" id="auth-settings-form">'+cardTitle('Защита токеном','<span class="badge '+(on?'green':'')+'">'+(on?'Включена':'Выключена')+'</span>')+state+
  '<div class="field-row" style="margin-bottom:18px"><div><strong>Требовать токен</strong><small>Защищает настройки, показ файлов и обновления.</small></div>'+toggle('Защита токеном',on,'id="require-token"')+'</div>'+
  '<div id="auth-token-fields">'+field(label,'newToken','password','','maxlength="64" autocomplete="new-password"','От 12 до 64 печатных ASCII-символов, без пробелов.')+'<div style="margin-top:12px">'+field('Повторите токен','confirmToken','password','','maxlength="64" autocomplete="new-password"')+'</div><div class="field-row"><span class="tiny">Показать токен</span>'+toggle('Показать токен',false,'id="show-new-token"')+'</div></div>'+
  '<div class="field-actions"><button type="submit" class="button primary">'+icon('check')+'<span id="auth-save-label">'+(on?'Сменить токен':'Включить защиту')+'</span></button>'+(on?action('Выйти из сессии','lock','ghost','id="auth-logout"'):'')+'</div>'+hint+note+'</form><div class="card">'+cardTitle('Как работает защита')+'<dl class="status-list"><div><dt>По умолчанию</dt><dd>Выключена</dd></div><div><dt>Доступ</dt><dd>'+(!on?'Без входа':'Требуется токен')+'</dd></div><div><dt>Сессия</dt><dd>'+(!on?'Не требуется':'Подтверждена')+'</dd></div><div><dt>Изменения токена</dt><dd>Через эту панель</dd></div></dl><p class="help warn" style="margin-top:12px">Сохраните новый токен в безопасном месте. При утрате доступа воспользуйтесь локальным режимом восстановления на устройстве.</p></div></div>';
}
function lockedPage(){return title('Доступ защищён','Устройство требует токен для просмотра и изменения настроек.')+'<div class="card"><div class="security-state safe"><span class="icon-tile">'+icon('lock')+'</span><div><strong>Защита токеном включена</strong><p>Откройте раздел «Безопасность» и подтвердите доступ.</p></div></div><a class="button primary" href="#security">'+icon('key')+'Ввести токен</a></div>'}
function automationPage(){
  const rules=A?.rules||[],alarms=A?.alarms||[];
  const row=(item,n,alarm)=>'<div class="automation-row" data-automation-kind="'+(alarm?'alarm':'rule')+'"><div class="automation-head"><strong>'+(alarm?'Будильник ':'Правило ')+(n+1)+'</strong>'+toggle('Активно',item.enabled!==false,'data-enabled')+action('Удалить','trash','ghost','data-remove-rule')+'</div><div class="form-grid">'+field('Время','sched-'+(alarm?'a':'r')+n,'time',asHHMM(item.minute??420),'required')+(alarm?field('Подпись','alarm-name-'+n,'text',item.label||'','maxlength="24"'):selectField('Тема','rule-theme-'+n,themes.map(t=>[t[0],t[1]]),item.theme||'weather')+field('Яркость (%)','rule-bright-'+n,'number',item.brightness??80,'min="0" max="100" required'))+'</div><div class="week-days">'+['Пн','Вт','Ср','Чт','Пт','Сб','Вс'].map((day,d)=>'<label><input type="checkbox" data-day="'+d+'" '+((item.days??127)&(1<<d)?'checked':'')+'><span>'+day+'</span></label>').join('')+'</div></div>';
  return title('Расписание','Автоматическая смена темы, яркости и визуальные будильники.')+'<form id="automation-form"><div class="layout-grid"><section class="card">'+cardTitle('Правила экрана','<span class="badge">'+rules.length+' / 4</span>')+'<p class="tiny">Применяются по дням недели и местному времени. Яркость 0 гасит экран.</p><div id="automation-rules">'+rules.map((r,n)=>row(r,n,false)).join('')+'</div><div class="field-actions">'+action('Добавить правило','clock','ghost','id="add-rule" '+(!A||rules.length>=4?'disabled':''))+'</div></section><section class="card">'+cardTitle('Будильники','<span class="badge">'+alarms.length+' / 3</span>')+'<p class="tiny">Визуальное оповещение на экране, без обещания звукового сигнала.</p><div id="automation-alarms">'+alarms.map((r,n)=>row(r,n,true)).join('')+'</div><div class="field-actions">'+action('Добавить будильник','calendar','ghost','id="add-alarm" '+(!A||alarms.length>=3?'disabled':''))+'</div></section></div><div class="field-actions">'+submit('Сохранить расписание')+'</div></form>';
}
function readAutomation(){
  const result={rules:[],alarms:[]};
  for(const row of $$('[data-automation-kind]')){
    const alarm=row.dataset.automationKind==='alarm',minute=toMinutes(row.querySelector('[id^="sched-"]').value),days=[...row.querySelectorAll('[data-day]:checked')].reduce((mask,el)=>mask|(1<<Number(el.dataset.day)),0);
    if(!days)throw Error('Выберите дни недели в каждом правиле.');
    const item={days,minute,enabled:row.querySelector('[data-enabled]').checked};
    if(alarm){item.label=row.querySelector('[id^="alarm-name-"]').value;if(new TextEncoder().encode(item.label).length>24)throw Error('Подпись будильника: до 24 байт.');result.alarms.push(item)}
    else{item.theme=row.querySelector('[id^="rule-theme-"]').value;item.brightness=Number(row.querySelector('[id^="rule-bright-"]').value);if(!Number.isInteger(item.brightness)||item.brightness<0||item.brightness>100)throw Error('Яркость: 0–100%.');result.rules.push(item)}
  }return result;
}
function integrationsPage(){
  const st=I||{},m=st.mqtt||{},n=st.notification||{},p=st.metric||{},e=st.event||{};
  return title('Интеграции','Локальные уведомления, данные и события от Home Assistant или MQTT.')+
  '<div class="display-row"><form class="card" id="notify-form">'+cardTitle('Уведомление')+field('Текст','notificationText','text',n.text||'','maxlength="96" required','До 96 байт; кириллица поддерживается.')+field('Показ (сек.)','notificationTTL','number',Math.max(1,n.remaining||60),'min="1" max="900" required')+'<div class="field-actions">'+submit('Показать')+action('Скрыть','stop','ghost','id="notify-clear"')+'</div></form>'+
  '<form class="card" id="metric-form">'+cardTitle('Показатель')+'<div class="form-grid">'+field('Название','metricLabel','text',p.label||'','maxlength="24" required')+field('Значение','metricValue','text',p.value||'','maxlength="24" required')+field('Срок жизни (сек.)','metricTTL','number',Math.max(1,p.remaining||3600),'min="1" max="86400" required')+'</div><div class="field-actions">'+submit('Передать показатель')+action('Очистить','trash','ghost','id="metric-clear"')+'</div><p class="tiny">Например, курс валюты от Home Assistant, температура датчика или число задач. Куб не обращается к биржам самостоятельно.</p></form></div>'+
  '<div class="display-row"><form class="card" id="event-form">'+cardTitle('Событие календаря')+field('Событие','eventTitle','text',e.title||'','maxlength="48" required')+'<div class="form-grid">'+field('Дата','eventDate','date',e.at?new Date(e.at*1000).toISOString().slice(0,10):new Date().toISOString().slice(0,10),'required')+field('Время UTC','eventTime','time',e.at?new Date(e.at*1000).toISOString().slice(11,16):'12:00','required')+'</div><div class="field-actions">'+submit('Сохранить событие')+action('Удалить','trash','ghost','id="event-clear"')+'</div></form>'+
  '<form class="card" id="mqtt-form">'+cardTitle('Локальный MQTT','<span class="badge '+(m.connected?'green':'')+'">'+(m.connected?'Подключён':'Не подключён')+'</span>')+'<div class="field-row"><div><strong>Включить MQTT</strong><small>Подключение к брокеру в той же сети.</small></div>'+toggle('MQTT',m.enabled,'id="mqttEnabled"')+'</div><div class="form-grid">'+field('IP брокера','mqttHost','text',m.host||'','maxlength="15" placeholder="192.168.1.100"')+field('Порт','mqttPort','number',m.port||1883,'min="1" max="65535" required')+field('Префикс темы','mqttTopic','text',m.topic||'xcodeon','maxlength="48" required')+field('Имя пользователя','mqttUsername','text',m.username||'','maxlength="32"')+field('Пароль','mqttPassword','password','','maxlength="64" autocomplete="new-password"',m.passwordSet?'Пустое поле сохраняет пароль.':'Необязательно.')+'</div><label class="custom-toggle-item"><span>Удалить ранее сохранённый пароль</span>'+toggle('Удалить пароль MQTT',false,'id="mqttClearPassword"')+'</label><div class="field-actions">'+submit('Сохранить MQTT')+'</div></form></div>'+
  '<section class="card">'+cardTitle('Home Assistant и локальный API')+'<p class="tiny">Вы можете отправлять данные через HTTP POST на <code>/api/v1/integrations</code> с заголовком <code>X-XCodeOn: local</code>. Если защита включена, требуется ваш токен Authorization: Bearer. MQTT работает только с локальным брокером, команды отправляются в <code>префикс/set</code> (без retained). При включённой защите включите поле token в JSON. Настройте отправку значений и уведомлений в Home Assistant; внешние ключи не хранятся на кубе.</p><div class="help" style="margin-top:12px">Показатель: {"action":"metric","label":"USD","value":"92.15","ttl":3600}</div></section>';
}
function validCubeAddress(v){const oct=v.split('.');if(oct.length!==4||!oct.every(x=>/^(0|[1-9]\d{0,2})$/.test(x)&&+x<=255)||+oct[3]===0||+oct[3]===255)return false;const[a,b]=oct.map(Number);return a===10||a===192&&b===168||a===172&&b>=16&&b<=31||a===169&&b===254}
function getCubes(){try{const data=JSON.parse(localStorage.getItem('xcodeon.cubes.v1')||'[]');return Array.isArray(data)?data.filter(v=>v&&typeof v.name==='string'&&validCubeAddress(v.ip)).slice(0,16):[]}catch{return []}}
function putCubes(list){try{localStorage.setItem('xcodeon.cubes.v1',JSON.stringify(list.slice(0,16)))}catch{throw Error('Браузер не разрешил сохранить список кубов.')}}
function devicesPage(){
  const cubes=getCubes();
  return title('Мои кубы','Список локальных устройств в этом браузере и перенос настроек.')+'<div class="layout-grid"><section class="card">'+cardTitle('Ваши устройства','<span class="badge">'+cubes.length+' / 16</span>')+'<p class="tiny">Список сохраняется только в браузере на адресе текущей панели. Открытие ведёт напрямую на выбранный IP; автоматического сканирования сети и передачи токенов нет.</p><div class="profile-list" style="margin-top:14px">'+(cubes.length?cubes.map((c,n)=>'<div class="profile-row"><span class="icon-tile">'+icon('monitor')+'</span><div class="profile-info"><strong>'+E(c.name)+'</strong><small>'+E(c.ip)+'</small></div><a class="icon-btn" href="http://'+E(c.ip)+'/" target="_blank" rel="noopener noreferrer" aria-label="Открыть '+E(c.name)+'">'+icon('arrow-right')+'</a><button type="button" class="icon-btn" data-remove-cube="'+n+'" aria-label="Удалить '+E(c.name)+'">'+icon('trash')+'</button></div>').join(''):'<p class="empty">Добавьте первый куб.</p>')+'</div><form id="cube-form"><div class="form-grid">'+field('Название','cubeName','text','Мой куб','maxlength="40" required')+field('Локальный IP','cubeIP','text',D?.ip||'','maxlength="15" required')+'</div><div class="field-actions">'+submit('Добавить куб')+'</div></form></section><section class="card">'+cardTitle('Перенос настроек')+'<p class="tiny">Резервная копия внешнего вида и обычных параметров, без токена, паролей Wi-Fi/MQTT, ключа погоды и медиафайлов. Импорт проверяется до записи. Для полного резервного копирования флеш-памяти используйте инструкцию.</p><div class="field-actions">'+action('Экспорт JSON','download','ghost','id="settings-export" '+(!S?'disabled':''))+'<label class="button ghost file-button">'+icon('update')+'Импорт JSON<input type="file" id="settings-import" accept=".json,application/json" '+(!S?'disabled':'')+'></label></div></section></div>';
}
const renderers={overview,display,screens:screensPage,clock:clockPage,timer:timerPage,automation:automationPage,integrations:integrationsPage,weather:weatherPage,media:mediaPage,network:networkPage,devices:devicesPage,updates:updatesPage,diagnostics:diagnosticsPage,security:securityPage};
function nav(){
  $('#nav').innerHTML=pages.map(([id,label,i,group])=>(group?'<div class="nav-group">'+group+'</div>':'')+'<a class="nav-item '+(page===id?'active':'')+'" href="#'+id+'" '+(page===id?'aria-current="page"':'')+'>'+icon(i)+'<span>'+label+'</span></a>').join('');
  $('#crumb').textContent=pages.find(p=>p[0]===page)?.[1]||'Обзор';
}
let mediaPreparedURL='';
function render(){
  pageDirty=false;weatherConfirmedDraft=false;
  if(mediaPreparedURL){URL.revokeObjectURL(mediaPreparedURL);mediaPreparedURL=''}
  uiCloseDropdown();displayThemeDraft=null;nav();syncAuthBanner();$('#page').innerHTML=authKnown&&authEnabled&&!authVerified&&page!=='security'?lockedPage():renderers[page]();wirePage();renderCubeCanvases(true);
}
function on(id,event,fn){const el=$('#'+id);if(el)el.addEventListener(event,fn)}
function task(id,fn){on(id,'click',e=>busy(()=>fn(e),e.currentTarget))}
function form(id,fn){const f=$('#'+id);if(!f)return;f.noValidate=true;on(id,'submit',e=>{e.preventDefault();if(f.dataset.busy)return;const invalid=[...f.elements].find(el=>el.willValidate&&!el.validity.valid);if(invalid){const lab=invalid.labels?.[0]?.textContent||invalid.getAttribute('aria-label')||'Поле';flash('Проверьте значение: '+lab,true);invalid.focus();return}f.dataset.busy='1';busy(()=>fn(e),e.submitter||f.querySelector('button[type=submit]')).finally(()=>{delete f.dataset.busy})})}
function rangeBind(id,fn){on(id,'input',e=>{e.currentTarget.nextElementSibling.value=e.currentTarget.value+'%'});if(fn)on(id,'change',e=>{const v=Number(e.currentTarget.value);busy(()=>fn(v),e.currentTarget)})}
let weatherWritePending=null,weatherSaveNotice='',weatherSaveError=false,weatherUpdatePending=false,weatherAwaitingRevision=0,weatherVerifyTimer=null,weatherConfirmedDraft=false;
function expectedSettings(payload,providerKeySet){
  const values={};for(const [k,v] of Object.entries(payload)){if(k!=='weatherKey')values[k]=v}
  if(providerKeySet!==undefined)values.weatherKeySet=!!providerKeySet;else if('weatherKey'in payload)values.weatherKeySet=payload.weatherKey.length>0;
  return values;
}
function settingsEqual(a,b){if(a===b)return true;if(!a||!b||typeof a!==typeof b||typeof a!=='object'||Array.isArray(a)!==Array.isArray(b))return false;if(Array.isArray(a))return a.length===b.length&&a.every((v,n)=>settingsEqual(v,b[n]));const keys=Object.keys(a);return keys.length===Object.keys(b).length&&keys.every(k=>Object.prototype.hasOwnProperty.call(b,k)&&settingsEqual(a[k],b[k]))}
function mismatchedSettings(expected,actual){
  if(!actual||typeof actual!=='object'||Array.isArray(actual))return Object.keys(expected);
  return Object.keys(expected).filter(k=>{const a=actual[k],v=expected[k];if(['accent','hourColor','minuteColor','secondColor'].includes(k))return typeof a!=='string'||a.toUpperCase()!==String(v).toUpperCase();return !settingsEqual(a,v)})
}
function weatherNotice(text,error=false){weatherSaveNotice=text;weatherSaveError=error;const el=$('#weather-save-state');if(el){el.textContent=text;el.hidden=!text;el.classList.toggle('warn',error)}}
function markWeatherUpdate(sourceChanged=false){weatherUpdatePending=true;weatherAwaitingRevision=Number(D?.weather?.updated)||0;previewBackoffUntil=Math.max(previewBackoffUntil,Date.now()+15000);if(sourceChanged&&D?.weather)D.weather={available:false,stale:true,status:'Ожидание новых данных'};previewRemote=null;updateWeatherConditions()}
function finishPendingWeather(actual){
  const p=weatherWritePending;if(!p)return false;weatherConfirmedDraft=false;const mismatch=mismatchedSettings(p.expected,actual);
  weatherWritePending=null;if(weatherVerifyTimer!==null){clearTimeout(weatherVerifyTimer);weatherVerifyTimer=null}
  if(mismatch.length){weatherNotice('Куб не подтвердил сохранение. Введённые параметры не отправлялись повторно. Проверьте поля и нажмите «Сохранить погоду».',true);return false}
  if(!p.ack&&p.keyReplacement){weatherNotice('Остальные параметры совпали с кубом; замену ключа без ответа подтвердить нельзя. Ключ можно ввести и сохранить вручную.',true);return false}
  weatherNotice('Настройки подтверждены чтением с куба.'+(p.sourceChanged||p.intervalChanged?' Новые погодные данные загружаются отдельно.':''));
  weatherConfirmedDraft=page==='weather'&&p.editRevision===editRevision;if(p.sourceChanged||p.intervalChanged)markWeatherUpdate(p.sourceChanged);return true
}
function scheduleWeatherVerification(){
  if(!weatherWritePending||weatherVerifyTimer!==null)return;
  weatherVerifyTimer=setTimeout(async()=>{
    weatherVerifyTimer=null;if(!weatherWritePending||connectionLost||document.hidden)return;
    if(wireActive||wireQueue.length||pending||pageLoading){scheduleWeatherVerification();return}
    const p=weatherWritePending;try{const fresh=await api('/settings',{background:true});if(weatherWritePending!==p)return;S=fresh;const confirmed=finishPendingWeather(fresh);if(confirmed&&weatherConfirmedDraft)render();else if(confirmed)flash('Настройки погоды подтверждены')}catch(e){if(e.name==='StaleRequest'){scheduleWeatherVerification();return}if(e.status===401){lockSession();return}if(!transportLost(e)){weatherWritePending=null;weatherNotice('Подтверждение записи недоступно. Обновите данные куба, не отправляя настройки повторно.',true)}}
  },5000);
}
async function saveSettings(payload,renderAfter=true,options={}){
  const scope=generation,weather=!!options.weather,expected=expectedSettings(payload,options.providerKeySet);
  if(weather){if(weatherWritePending)throw Error('Дождитесь проверки предыдущего сохранения. Запись не повторяется автоматически.');
    const sourceChanged=['city','country','cityId'].some(k=>k in payload&&payload[k]!==S?.[k])||('weatherKey'in payload&&((!!payload.weatherKey)!==!!S?.weatherKeySet||!!payload.weatherKey));
    weatherWritePending={expected,sourceChanged,intervalChanged:payload.weatherInterval!==S?.weatherInterval,editRevision,ack:false,keyReplacement:!!payload.weatherKey&&!!S?.weatherKeySet};weatherNotice('Сохранение… ожидается подтверждение куба.');previewBackoffUntil=Math.max(previewBackoffUntil,Date.now()+15000)
  }
  let acknowledged=false;
  try{
    const data=await post('/settings',payload);
    if(!['ok','success'].includes(String(data?.status||'').toLowerCase()))throw new ApiError('Куб не подтвердил запись настроек.',200);
    acknowledged=true;if(weather&&weatherWritePending)weatherWritePending.ack=true;
    // The compact ACK follows a durable commit. Give the MCU time to free HTTP JSON and apply state.
    if(weather)await wait(1000);
    const fresh=await api('/settings');const mismatch=mismatchedSettings(expected,fresh);
    if(mismatch.length){if(weather)finishPendingWeather(fresh);throw Error('Куб не вернул запрошенные значения. Настройки не подтверждены; проверьте параметры.')}
    S=fresh;previewRemote=null;baseReadAt=Date.now();
    if(payload.theme!==undefined&&D)D.activeTheme=S.theme;
    if(weather)finishPendingWeather(fresh)
    else setTimeout(loadPreviewState,1000);
    if(!options.silent)flash('Настройки сохранены');if(renderAfter&&scope===generation)render();return fresh;
  }catch(e){
    if(weather&&weatherWritePending){
      if(transportLost(e)||e.status===200||(acknowledged&&(e.status===503||e.status===429))){weatherNotice('Ответ или проверка записи потеряны. Панель проверит параметры после восстановления, ничего не отправляя повторно.',true);if(!connectionLost)scheduleWeatherVerification()}
      else{weatherWritePending=null;weatherNotice('Сохранение не подтверждено. '+localMessage(e.message,'Ошибка'),true)}
    }
    throw e
  }
}
async function readMedia(){M=await api('/gif')}
function confirmAction(msg){return uiConfirm(msg)}
function downloadBlob(blob,name){
  const href=URL.createObjectURL(blob),a=document.createElement('a');a.href=href;a.download=name;document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(href),1000)
}
const crcTable=Uint32Array.from({length:256},(_,i)=>{let c=i;for(let j=0;j<8;j++)c=(c>>>1)^((c&1)?0xedb88320:0);return c>>>0});
async function fileCRC32(file){
  let crc=0xffffffff;
  for(let offset=0;offset<file.size;offset+=65536){const b=new Uint8Array(await file.slice(offset,offset+65536).arrayBuffer());for(const x of b)crc=((crc>>>8)^crcTable[(crc^x)&255])>>>0}
  return ((crc^0xffffffff)>>>0).toString(16).padStart(8,'0')
}
async function openMediaPreview(f){
  const blob=await api('/media/file?name='+encodeURIComponent(f.name),{raw:true}),url=URL.createObjectURL(blob),dlg=document.createElement('dialog');
  dlg.className='media-dialog';dlg.innerHTML='<header><strong>'+E(f.name)+'</strong><button class="button ghost" type="button">Закрыть</button></header><img alt="'+E(f.name)+'"><p class="tiny">Файл из памяти устройства</p>';
  dlg.querySelector('img').src=url;dlg.querySelector('button').onclick=()=>dlg.close();dlg.addEventListener('close',()=>{URL.revokeObjectURL(url);dlg.remove()});
  document.body.appendChild(dlg);dlg.showModal();
}
const wait=ms=>new Promise(r=>setTimeout(r,ms));
function validMediaFilename(name){return /^[A-Za-zА-Яа-яЁё0-9 +_.()\-]+$/.test(name)&&new TextEncoder().encode(name).length<=25&&!/^[. ]/.test(name)&&!name.includes('..')&&/\.(gif|jpe?g)$/i.test(name)}
function mediaFilters(){
  const rows=$('#media-rows');if(!rows)return;const q=(value('mediaSearch')||'').trim().toLocaleLowerCase('ru'),kind=value('mediaFilter'),sort=value('mediaSort'),files=M?.files||[];
  const items=$$('[data-media-row]');items.sort((a,b)=>{const ia=+a.dataset.mediaRow,ib=+b.dataset.mediaRow;return sort==='name'?files[ia].name.localeCompare(files[ib].name,'ru'):sort==='size'?(+files[ib].size)-(+files[ia].size):ia-ib});
  for(const row of items){const f=files[+row.dataset.mediaRow],type=/\.gif$/i.test(f.name)?'gif':'jpg';row.hidden=!(f.name.toLocaleLowerCase('ru').includes(q)&&(kind==='all'||kind===type));rows.append(row)}
  let empty=rows.querySelector('.filter-empty');if(empty)empty.remove();if(items.length&&!items.some(r=>!r.hidden)){empty=document.createElement('tr');empty.className='filter-empty';empty.innerHTML='<td colspan="3" class="empty">Ничего не найдено</td>';rows.append(empty)}
}
function networkFilters(){const rows=$('#wifi-rows');if(!rows)return;const q=value('wifiSearch').trim().toLocaleLowerCase('ru'),sort=value('wifiSort'),items=$$('[data-wifi-row]');items.sort((a,b)=>{const x=scanResults[+a.dataset.wifiRow],y=scanResults[+b.dataset.wifiRow];return sort==='name'?String(x.ssid||'').localeCompare(String(y.ssid||''),'ru'):sort==='channel'?Number(x.channel)-Number(y.channel):Number(y.rssi)-Number(x.rssi)});for(const row of items){row.hidden=!String(scanResults[+row.dataset.wifiRow].ssid||'').toLocaleLowerCase('ru').includes(q);rows.append(row)}let empty=rows.querySelector('.filter-empty');if(empty)empty.remove();if(items.length&&!items.some(r=>!r.hidden)){empty=document.createElement('tr');empty.className='filter-empty';empty.innerHTML='<td colspan="4" class="empty">Ничего не найдено</td>';rows.append(empty)}}
function wirePage(){
  uiBindControls($('#page'));wireWidgetEditor();
  task('widget-preview',async()=>{widgetPayload();pageDirty=true;displayThemeDraft='widgets';updateThemeSelection();refreshPreview();$('#cube-preview')?.scrollIntoView({block:'center',behavior:'smooth'})});
  form('screen-form',async()=>{const payload=widgetPayload();screenDraft=null;await saveSettings({...payload,theme:'widgets'});flash('Макет применён')});
  $$('[data-screen-edit]').forEach(b=>b.onclick=()=>{const v=screenLibrary?.screens?.find(x=>+x.slot===+b.dataset.screenEdit);if(v&&!v.invalid){screenDraft={layoutTitle:v.layoutTitle,layoutSlots:v.layoutSlots,layoutRects:v.layoutRects};render();pageDirty=true;focusCustomizer()}});
  $$('[data-screen-save]').forEach(b=>b.onclick=()=>busy(async()=>{const slot=+b.dataset.screenSave,draft=widgetPayload(true),existing=screenLibrary?.screens?.find(x=>+x.slot===slot);if(existing&&!(await confirmAction('Перезаписать сохранённый экран?')))return;screenLibrary=await post('/screens',{action:'save',slot,...draft});screenDraft=draft;render();flash('Экран сохранён в коллекции')},b));
  $$('[data-screen-apply]').forEach(b=>b.onclick=()=>busy(async()=>{if(!(await confirmAction('Показать сохранённый экран на кубе?')))return;screenLibrary=await post('/screens',{action:'apply',slot:+b.dataset.screenApply});screenDraft=null;const ok=await loadPage();flash(ok?'Экран применён':'Куб принял макет, повторное чтение недоступно.',!ok)},b));
  $$('[data-screen-delete]').forEach(b=>b.onclick=()=>busy(async()=>{if(!(await confirmAction('Удалить экран из коллекции?')))return;const draft={layoutTitle:value('layoutTitle'),layoutSlots:widgetValues(),layoutRects:widgetRectValues()};screenLibrary=await post('/screens',{action:'delete',slot:+b.dataset.screenDelete});screenDraft=draft;render();flash('Экран удалён')},b));
  form('automation-form',async()=>{const draft=readAutomation(),reply=await post('/automation',draft);A=Array.isArray(reply?.rules)&&Array.isArray(reply?.alarms)?reply:await api('/automation');if(!settingsEqual(A.rules,draft.rules)||!settingsEqual(A.alarms,draft.alarms))throw Error('Расписание не подтверждено.');render();flash('Расписание сохранено')});
  for(const [id,key,max] of [['add-rule','rules',4],['add-alarm','alarms',3]])on(id,'click',()=>busy(async()=>{const draft=readAutomation();if(draft[key].length>=max)return;draft[key].push(key==='rules'?{days:127,minute:420,theme:'weather',brightness:80,enabled:true}:{days:127,minute:480,label:'',enabled:true});A=draft;render()},$('#'+id)));
  $$('[data-remove-rule]').forEach(b=>b.onclick=()=>{b.closest('[data-automation-kind]').remove();if($('#add-rule'))$('#add-rule').disabled=$$('[data-automation-kind="rule"]').length>=4;if($('#add-alarm'))$('#add-alarm').disabled=$$('[data-automation-kind="alarm"]').length>=3});
  const sendIntegration=async payload=>{const r=await post('/integrations',payload);I=r?.notification&&r?.metric&&r?.event&&r?.mqtt?r:await api('/integrations');const a=payload.action,ok=a==='notify'?I.notification?.text===payload.text:a==='clear'?!I.notification?.text:a==='metric'?String(I.metric?.label||'')===payload.label&&String(I.metric?.value||'')===payload.value:a==='event'?Number(I.event?.at||0)===payload.at&&String(I.event?.title||'')===payload.title:a==='mqtt'?['enabled','host','port','topic','username'].every(k=>I.mqtt?.[k]===payload[k])&&(!('password'in payload)||I.mqtt?.passwordSet===!!payload.password):false;if(!ok)throw Error('Куб не подтвердил данные интеграции.');render();flash('Данные сохранены')};
  function bytesOK(v,max,allowEmpty=false){return (allowEmpty||v.trim().length>0)&&new TextEncoder().encode(v).length<=max&&!/[\x00-\x1f\x7f]/.test(v)}
  form('notify-form',()=>{const text=value('notificationText');if(!bytesOK(text,96))throw Error('Уведомление: до 96 байт.');return sendIntegration({action:'notify',text,ttl:number('notificationTTL')})});
  task('notify-clear',()=>sendIntegration({action:'clear'}));
  task('metric-clear',()=>sendIntegration({action:'metric',label:'',value:'',ttl:1}));
  form('metric-form',()=>{const label=value('metricLabel'),v=value('metricValue');if(!bytesOK(label,24)||!bytesOK(v,24))throw Error('Название и значение: до 24 байт.');return sendIntegration({action:'metric',label,value:v,ttl:number('metricTTL')})});
  form('event-form',()=>{const title=value('eventTitle'),at=Math.floor(Date.parse(value('eventDate')+'T'+value('eventTime')+':00Z')/1000);if(!bytesOK(title,48)||!Number.isFinite(at)||(at<1600000000||at>2147483647))throw Error('Дата события должна быть с 2020 по 19 января 2038; название до 48 байт.');return sendIntegration({action:'event',title,at})});
  task('event-clear',()=>sendIntegration({action:'event',title:'',at:0}));
  form('mqtt-form',()=>{const enabled=checked('mqttEnabled'),host=value('mqttHost'),topic=value('mqttTopic'),payload={action:'mqtt',enabled,host,port:number('mqttPort'),topic,username:value('mqttUsername')};if(enabled&&!validCubeAddress(host))throw Error('Введите локальный IPv4-адрес брокера.');if(!/^[A-Za-z0-9_/\-]{1,48}$/.test(topic))throw Error('Префикс MQTT: латиница, цифры, / _ -.');if(new TextEncoder().encode(payload.username).length>32)throw Error('Имя пользователя MQTT: до 32 байт.');if(checked('mqttClearPassword'))payload.password='';else if(value('mqttPassword'))payload.password=value('mqttPassword');return sendIntegration(payload)});
  form('cube-form',()=>{const name=value('cubeName').trim(),ip=value('cubeIP').trim(),all=getCubes();if(!name||!validCubeAddress(ip))throw Error('Укажите название и локальный IPv4-адрес.');const old=all.findIndex(c=>c.ip===ip);if(old>=0)all[old]={name,ip};else{if(all.length>=16)throw Error('Список ограничен 16 устройствами.');all.push({name,ip})}putCubes(all);render();flash('Куб добавлен')});
  $$('[data-remove-cube]').forEach(b=>b.onclick=()=>busy(async()=>{const list=getCubes();list.splice(+b.dataset.removeCube,1);putCubes(list);render()},b));
  task('settings-export',async()=>{const data=await api('/backup');downloadBlob(new Blob([JSON.stringify(data,null,2)],{type:'application/json'}),'xcodeon-settings.json')});
  on('settings-import','change',e=>{const input=e.currentTarget,file=input.files[0];if(!file)return;busy(async()=>{try{if(file.size>32768)throw Error('Резервная копия слишком большая.');let data;try{data=JSON.parse(await file.text())}catch{throw Error('Неверный JSON.')}if(data?.schema!==1||!data.settings||typeof data.settings!=='object'||Array.isArray(data.settings)||new TextEncoder().encode(JSON.stringify(data)).length>4096)throw Error('Неверный формат или размер копии.');if(await confirmAction('Применить сохранённые настройки, не меняя пароли и токены?')){await post('/backup',data);const ok=await loadPage();flash(ok?'Настройки восстановлены':'Куб принял копию, повторное чтение недоступно.',!ok)}}finally{input.value=''}},input)});
  on('mediaSearch','input',mediaFilters);on('mediaFilter','change',mediaFilters);on('mediaSort','change',mediaFilters);on('wifiSearch','input',networkFilters);on('wifiSort','change',networkFilters);
  $('#page').oninput=e=>{if(e.target.closest('form')&&!['mediaSearch','wifiSearch'].includes(e.target.id)){pageDirty=true;editRevision++}refreshPreview()};$('#page').onchange=e=>{if(e.target.closest('form')){pageDirty=true;editRevision++}refreshPreview()};
  $$('[data-preset]').forEach(b=>b.onclick=()=>{applyPreset(presets[+b.dataset.preset]);flash('Композиция в предпросмотре. Нажмите «Сохранить экран».')});
  task('reset-style',async()=>{applyPreset({...presets[0],showHumidity:true,showWeatherIcon:true,showDate:true,showSeconds:true,showForecast:true,clockTitle:''});flash('Оформление сброшено в предпросмотре')});
  task('discard-display',async()=>{render();flash('Несохранённые изменения отменены')});
  $$('[data-profile-save]').forEach(b=>b.onclick=()=>busy(async()=>{const slot=+b.dataset.profileSave,old=P?.profiles?.find(x=>+x.slot===slot);const name=await uiAskText('Сохранить текущий профиль','Название профиля',old?.name||'Профиль '+slot,profileNameCheck);if(name!==null)await profileAction('save',slot,name)},b));
  $$('[data-profile-apply]').forEach(b=>b.onclick=()=>busy(async()=>{if(await confirmAction('Применить сохранённое оформление?'))await profileAction('apply',+b.dataset.profileApply)},b));
  $$('[data-profile-delete]').forEach(b=>b.onclick=()=>busy(async()=>{if(await confirmAction('Удалить сохранённый профиль?'))await profileAction('delete',+b.dataset.profileDelete)},b));
  task('appearance-export',async()=>{if(S)downloadBlob(new Blob([JSON.stringify({format:'xcodeon-appearance',version:1,settings:appearanceData(S)},null,2)],{type:'application/json'}),'xcodeon-appearance.json')});
  on('appearance-import','change',e=>{const input=e.currentTarget,file=input.files[0];if(!file)return;busy(async()=>{try{if(file.size>16384)throw Error('Файл оформления слишком большой.');let data;try{data=JSON.parse(await file.text())}catch{throw Error('Неверный JSON-файл оформления.')}if(data?.format!=='xcodeon-appearance'||data.version!==1)throw Error('Файл не является оформлением xCodeOn.');const settings=validateAppearance(data.settings);if(await confirmAction('Импортировать только внешний вид на устройство?')){await saveSettings(settings,false);await loadPage();flash('Оформление импортировано')}}finally{input.value=''}},input)});

  on('customize','click',()=>{if(page==='display'||page==='screens'){focusCustomizer()}else{customizePending=true;location.hash='#display'}});
  function syncAuthForm(){const toggleInput=$('#require-token');if(!toggleInput)return;const active=toggleInput.checked;$('#auth-token-fields').hidden=!active;$('#auth-save-label').textContent=active?(authEnabled?'Сменить токен':'Включить защиту'):(authEnabled?'Выключить защиту':'Защита уже выключена');const submitButton=$('#auth-settings-form button[type=submit]');submitButton.disabled=!active&&!authEnabled}
  on('require-token','change',syncAuthForm);syncAuthForm();
  on('show-login-token','change',e=>$('#loginToken').type=e.currentTarget.checked?'text':'password');
  on('show-new-token','change',e=>{const type=e.currentTarget.checked?'text':'password';$('#newToken').type=type;$('#confirmToken').type=type});
  form('auth-login-form',async()=>{
    const candidate=value('loginToken');if(!tokenCheck(candidate))throw Error('Токен: от 12 до 64 печатных ASCII-символов, без пробелов.');
    const status=await api('/auth/verify',{method:'POST',explicitToken:candidate});
    if(!status.enabled){setSessionToken('');authEnabled=false;authVerified=true;await loadPage();return}
    if(!status.authenticated)throw new ApiError('Неверный токен',401);
    authEnabled=true;authVerified=true;setSessionToken(candidate);flash('Доступ подтверждён');await loadPage();
  });
  form('auth-settings-form',async()=>{
    const nextEnabled=checked('require-token');
    if(!nextEnabled&&!authEnabled)return;
    const payload={enabled:nextEnabled};
    if(nextEnabled){const token=value('newToken');if(!tokenCheck(token))throw Error('Токен: от 12 до 64 печатных ASCII-символов, без пробелов.');if(token!==value('confirmToken'))throw Error('Токены не совпадают.');payload.token=token}
    if(!nextEnabled&&!(await confirmAction('Выключить защиту? Управление будет доступно устройствам в вашей локальной сети.')))return;
    if(nextEnabled&&authEnabled&&!(await confirmAction('Сменить токен? Старый токен больше не будет действовать.')))return;
    const status=await post('/auth/settings',payload);
    if(status.enabled!==nextEnabled||!status.authenticated)throw Error('Не удалось подтвердить состояние защиты.');
    authEnabled=nextEnabled;authVerified=true;setSessionToken(nextEnabled?payload.token:'');flash(nextEnabled?'Токен сохранён. Защита включена.':'Защита выключена');await loadPage();
  });
  task('auth-logout',async()=>{if(authEnabled){lockSession();flash('Сессия завершена')}});

  $$('[data-shift]').forEach(b=>b.onclick=()=>{const row=b.closest('.theme-order-row'),step=+b.dataset.shift,other=step<0?row.previousElementSibling:row.nextElementSibling;if(other){if(step<0)row.parentElement.insertBefore(row,other);else row.parentElement.insertBefore(other,row)}b.focus()});
  $$('[data-theme]').forEach(b=>b.onclick=()=>{if(page==='display'){pageDirty=true;displayThemeDraft=b.dataset.theme;updateThemeSelection();refreshPreview();flash('Тема в предпросмотре. Нажмите «Сохранить экран».')}else busy(()=>saveSettings({theme:b.dataset.theme}),b)});
  rangeBind('quick-brightness',v=>saveSettings({brightness:v}));
  on('quick-night','change',e=>busy(()=>saveSettings({nightEnabled:e.currentTarget.checked}),e.currentTarget));
  on('quick-rotate','change',e=>busy(()=>saveSettings({themeAutoSwitch:e.currentTarget.checked}),e.currentTarget));
  on('quick-hour','change',e=>busy(()=>saveSettings({hour24:e.currentTarget.checked}),e.currentTarget));
  on('quick-sleep','change',e=>busy(()=>saveSettings({screenSleep:e.currentTarget.checked}),e.currentTarget));
  rangeBind('brightness');rangeBind('nightBrightness');rangeBind('clockScale');
  task('restart',async()=>{if(await confirmAction('Перезагрузить HelloCubic Lite сейчас?')){await post('/reboot');conn('Перезапуск');flash('Устройство перезагружается. Подождите перед обновлением данных.')}});
  form('display-form',async()=>{
    const seq=$$('input[name=themeSequence]:checked').map(i=>i.value);
    if(!seq.length)throw Error('Выберите хотя бы одну тему для автопереключения.');
    if($('#worldLabel')&&new TextEncoder().encode(value('worldLabel')).length>24)throw Error('Название второго часового пояса: до 24 байт.');
    if(new TextEncoder().encode(value('clockTitle')).length>24)throw Error('Заголовок часов: не более 24 байт.');
    const payload={...appearancePayload(),theme:displayThemeDraft||S.theme,brightness:number('brightness'),screenSleep:checked('screenSleep'),animationEnabled:checked('animationEnabled'),animationSpeed:number('animationSpeed'),nightEnabled:checked('nightEnabled'),nightStart:toMinutes(value('nightStart')),nightEnd:toMinutes(value('nightEnd')),nightBrightness:number('nightBrightness'),themeAutoSwitch:checked('themeAutoSwitch'),themeInterval:number('themeInterval'),themeSequence:seq,worldLabel:value('worldLabel'),worldOffset:number('worldOffset'),photoTransition:value('photoTransition'),...widgetPayload()};
    await saveSettings(payload,false,{silent:true});if(number('rotation')!==R?.rotation){const expected=number('rotation');try{await post('/display/rotation',{rotation:expected});R=await api('/display/rotation');if(R.rotation!==expected)throw Error('Ориентация не подтверждена.')}catch(e){flash('Оформление сохранено, ориентация не подтверждена.',true);return}}flash('Настройки сохранены');render();
  });
  form('clock-form',()=>{if(new TextEncoder().encode(value('clockTitle')).length>24)throw Error('Заголовок часов: не более 24 байт.');if(new TextEncoder().encode(value('countdownLabel')).length>28)throw Error('Название отсчёта: не более 28 байт.');return saveSettings({timezone:number('timezone'),timezoneAuto:checked('timezoneAuto'),hour24:value('hour24')==='true',dateFormat:value('dateFormat'),clockFont:value('clockFont'),blinkColon:checked('blinkColon'),showSeconds:checked('showSeconds'),showDate:checked('showDate'),clockTitle:value('clockTitle'),hourColor:value('hourColor'),minuteColor:value('minuteColor'),secondColor:value('secondColor'),countdownDate:value('countdownDate'),countdownLabel:value('countdownLabel')})});
  form('ntp-form',async()=>{await post('/ntp/config',{ntp_server:value('ntpServer')});N={config:await api('/ntp/config'),status:await api('/ntp/status')};flash('Параметры сервера времени сохранены');render()});
  task('sync-time',async()=>{await post('/ntp/sync');flash('Запущена синхронизация времени');const config=await api('/ntp/config'),previous=N?.status?.lastSyncTime||0;let status;for(let i=0;i<5;i++){await wait(1000);status=await api('/ntp/status');if(status.lastOk&&status.lastSyncTime>previous)break}N={config,status};D=await api('/device');deviceReadAt=Date.now();flash(status?.lastOk&&status.lastSyncTime>previous?'Время синхронизировано':'Запрос отправлен; результат пока не подтверждён');render()});
  function syncWeatherProvider(){
    const provider=$('#weatherProvider');if(!provider)return;
    const owm=provider.value==='owm',key=$('#weatherKey'),id=$('#cityId'),city=$('#city');
    $('#weather-owm-fields').hidden=!owm;$('#weather-meteo-note').hidden=owm;
    key.disabled=!owm;id.disabled=!owm;key.required=owm&&!S?.weatherKeySet;city.required=!owm;
  }
  on('weatherProvider','change',syncWeatherProvider);syncWeatherProvider();
  form('weather-form',async()=>{
    const provider=value('weatherProvider'),owm=provider==='owm',key=value('weatherKey').trim();
    const payload={city:value('city').trim(),country:value('country').toUpperCase().trim(),cityId:owm?number('cityId'):0,celsius:value('celsius')==='true',weatherMedia:value('weatherMedia'),showForecast:checked('showForecast'),weatherInterval:number('weatherInterval')};
    if(new TextEncoder().encode(payload.city).length>80)throw Error('Название города слишком длинное.');
    if(payload.country&&!/^[A-Z]{2}$/.test(payload.country))throw Error('Код страны должен содержать две латинские буквы.');
    if(!payload.city&&(!owm||!payload.cityId))throw Error('Введите название города.');
    if(!owm)payload.weatherKey='';
    else if(key){if(!/^[A-Za-z0-9_-]{1,96}$/.test(key))throw Error('Недопустимый формат ключа OpenWeather.');payload.weatherKey=key}
    else if(!S?.weatherKeySet)throw Error('Введите свой API-ключ OpenWeather.');
    await saveSettings(payload,true,{weather:true,providerKeySet:owm});
  });
  task('weather-refresh',async()=>{const r=await post('/weather/refresh');if(!['queued','ok','success'].includes(String(r?.status||'').toLowerCase()))throw Error('Куб не подтвердил запрос обновления.');markWeatherUpdate(false);flash('Обновление погоды запрошено')});
  $$('[data-timer-preset]').forEach(b=>b.onclick=()=>{const min=+b.dataset.timerPreset;uiSetValue('timerHours',Math.floor(min/60));uiSetValue('timerMinutes',min%60);uiSetValue('timerSeconds',0)});
  form('timer-form',async()=>{const duration=number('timerHours')*3600+number('timerMinutes')*60+number('timerSeconds');if(duration<1||duration>10800)throw Error('Укажите длительность от 1 секунды до 3 часов.');await timerAction('start',duration)});
  task('timer-default',()=>{const v=number('timerMin');if(!Number.isInteger(v)||v<1||v>180)throw Error('Введите от 1 до 180 минут.');return saveSettings({timerMin:v})});
  task('timer-pause',()=>timerAction('pause'));task('timer-resume',()=>timerAction('resume'));task('timer-reset',()=>timerAction('reset'));
  function syncToolsMode(){const el=$('#toolsMode');if(!el)return;$('#tools-minutes-group').hidden=el.value!=='timer';$('#toolsDuration').disabled=el.value!=='timer';$('#tools-pomo-group').hidden=el.value!=='pomodoro';$('#pomoWork').disabled=$('#pomoBreak').disabled=el.value!=='pomodoro'}
  on('toolsMode','change',syncToolsMode);syncToolsMode();
  form('tools-form',()=>{const mode=value('toolsMode'),payload={action:'start',mode};if(mode==='timer')payload.durationSeconds=number('toolsDuration');if(mode==='pomodoro'){payload.workSeconds=number('pomoWork')*60;payload.breakSeconds=number('pomoBreak')*60}return toolsAction(payload)});
  for(const a of ['pause','resume','reset','dismiss'])task('tools-'+a,()=>toolsAction({action:a}));
  if(page==='timer'){updateTimerVisual();updateToolsVisual()}
  form('album-form',()=>saveSettings({autoSwitch:checked('autoSwitch'),photoSeconds:number('photoSeconds')}));
  const drop=$('#media-drop');if(drop){for(const ev of ['dragenter','dragover'])drop.addEventListener(ev,e=>{e.preventDefault();drop.classList.add('dragging')});for(const ev of ['dragleave','drop'])drop.addEventListener(ev,e=>{e.preventDefault();drop.classList.remove('dragging');if(ev==='drop'&&e.dataTransfer.files.length){$('#media-file').files=e.dataTransfer.files;$('#media-file').dispatchEvent(new Event('change',{bubbles:true}))}})}
  let prepared=null;
  function invalidateMedia(){prepared=null;if(mediaPreparedURL){URL.revokeObjectURL(mediaPreparedURL);mediaPreparedURL=''}if($('#converted-preview'))$('#converted-preview').hidden=true;if($('#media-prep-status'))$('#media-prep-status').textContent='Подготовьте изображение перед загрузкой.'}
  for(const id of ['media-file','mediaSize','mediaMode','mediaQuality','mediaOriginal'])on(id,'change',invalidateMedia);
  rangeBind('mediaQuality');
  async function prepareMedia(){
    const prepGeneration=generation,file=$('#media-file').files[0];if(!file)throw Error('Выберите изображение.');
    if(prepared)return prepared;
    if(checked('mediaOriginal')){
      if(!validMediaFilename(file.name))throw Error('Без преобразования: имя JPG или GIF до 25 байт.');
      if(M&&file.size>M.freeBytes)throw Error('Недостаточно места.');
      prepared={blob:file,name:file.name,bytes:file.size,normalized:false,kind:/\.gif$/i.test(file.name)?'gif':'jpg'};
    }else{
      if(!window.MediaTools?.prepare)throw Error('Модуль подготовки изображений недоступен.');
      const maxBytes=Math.min(1800000,Math.max(0,(M?.freeBytes||0)-16384));if(maxBytes<1024)throw Error('Недостаточно свободного места для изображения.');
      $('#media-prep-status').textContent='Обработка на компьютере…';
      prepared=await window.MediaTools.prepare(file,{mode:value('mediaMode'),size:number('mediaSize'),quality:number('mediaQuality')/100,maxBytes});
    }
    if(prepGeneration!==generation||!$('#converted-preview'))throw Error('Подготовка отменена при смене страницы.');const p=prepared;mediaPreparedURL=URL.createObjectURL(p.blob);$('#converted-preview img').src=mediaPreparedURL;$('#converted-name').textContent=p.name;$('#converted-info').textContent=[p.width&&p.height?p.width+' × '+p.height:'Оригинал',fmtSize(p.bytes??p.blob.size),p.frames?p.frames+' кадров':'',p.colors?p.colors+' цветов':'',p.quality?Math.round(p.quality*100)+'% качества':''].filter(Boolean).join(' · ');
    $('#converted-preview').hidden=false;$('#media-prep-status').textContent=p.sourceFrames&&(p.frameStep>1||p.frames<p.sourceFrames||p.colors<256)?'Анимация оптимизирована для памяти: '+p.frames+' из '+p.sourceFrames+' кадров, '+(p.colors||256)+' цветов.':'Файл подготовлен. Нажмите «Загрузить файл».';
    return p;
  }
  task('media-prepare',prepareMedia);
  form('media-upload-form',async()=>{
    const p=await prepareMedia();if(M?.files?.some(f=>f.name===p.name)){
      const extension=p.name.match(/\.[^.]+$/)?.[0]||'.jpg';
      const renamed=await uiAskText('Файл с таким именем уже есть','Новое имя файла',p.name,v=>validMediaFilename(v)&&v.toLowerCase().endsWith(extension.toLowerCase())&&!M.files.some(f=>f.name===v)?true:'Выберите свободное имя, сохранив расширение.');if(!renamed)return;p.name=renamed;
    }
    if(M&&p.blob.size>M.freeBytes)throw Error('Недостаточно свободной памяти.');
    const fd=new FormData();fd.append('upload',p.blob,p.name);const result=await api('/gif',{method:'POST',body:fd});if(result.status!=='success')throw Error(result.message||'Загрузка не подтверждена');await readMedia();if(mediaPreparedURL)URL.revokeObjectURL(mediaPreparedURL);flash('Загружен: '+p.name);render();
  });
  $$('[data-preview]').forEach(b=>b.onclick=()=>busy(()=>openMediaPreview(M.files[+b.dataset.preview]),b));
  $$('[data-play]').forEach(b=>b.onclick=()=>busy(async()=>{const f=M?.files[+b.dataset.play];if(!f)return;if(f.valid===false)throw Error('Формат файла не поддерживается');await post('/gif/play',{name:f.name});await readMedia();flash('Показ: '+f.name);render()},b));
  $$('[data-download]').forEach(b=>b.onclick=()=>busy(async()=>{const f=M?.files[+b.dataset.download];if(f)downloadBlob(await api('/media/file?name='+encodeURIComponent(f.name),{raw:true}),f.name)},b));
  $$('[data-rename]').forEach(b=>b.onclick=()=>busy(async()=>{const f=M?.files[+b.dataset.rename];if(!f)return;const ext=f.name.match(/\.[^.]+$/)?.[0]?.toLowerCase();const name=await uiAskText('Переименовать файл','Новое имя файла',f.name,v=>validMediaFilename(v)&&v.match(/\.[^.]+$/)?.[0]?.toLowerCase()===ext?true:'Имя до 25 байт. Сохраните расширение файла.');if(name===null||name===f.name)return;await post('/media/rename',{name:f.name,newName:name});await readMedia();render();flash('Файл переименован')},b));
  $$('[data-delete]').forEach(b=>b.onclick=()=>busy(async()=>{const f=M?.files[+b.dataset.delete];if(f&&await confirmAction('Удалить навсегда: '+f.name+'?')){await api('/gif',{method:'DELETE',body:{name:f.name}});await readMedia();flash('Удалён: '+f.name);render()}},b));
  task('media-stop',async()=>{await post('/gif/stop');await readMedia();flash('Показ остановлен');render()});
  task('media-refresh',async()=>{await readMedia();render();flash('Медиатека обновлена')});
  task('media-clear',async()=>{if(await confirmAction('Удалить все медиафайлы с устройства без возможности восстановления?')){await post('/media/clear',{confirm:true});await readMedia();flash('Медиатека очищена');render()}});
  task('wifi-scan',async()=>{const scope=generation;let n=await api('/wifi/scan',{scope});const deadline=Date.now()+15000;while(!Array.isArray(n)&&n?.status==='scanning'&&Date.now()<deadline){flash('Поиск сетей…');await wait(Math.max(700,Math.min(1000,Number(n.retryMs)||800)));if(scope!==generation)return;n=await api('/wifi/scan',{scope})}if(!Array.isArray(n))throw Error('Поиск сетей не завершён. Повторите позже.');scanResults=n.sort((a,b)=>Number(b.rssi)-Number(a.rssi));render()});
  $$('[data-network]').forEach(b=>b.onclick=()=>{const n=scanResults[+b.dataset.network];if(n){$('#ssid').value=n.ssid;$('#password').value='';$('#password').focus()}});
  on('show-wifi-password','change',e=>$('#password').type=e.currentTarget.checked?'text':'password');
  task('wifi-clear',async()=>{$('#ssid').value='';$('#password').value=''});
  form('wifi-form',async()=>{const ssid=value('ssid'),pw=value('password');if(new TextEncoder().encode(ssid).length>32||new TextEncoder().encode(pw).length>64)throw Error('SSID до 32 байт; пароль до 64 байт.');let response=await post('/wifi/connect',{ssid,password:pw});$('#password').value='';
    if(response.status==='connecting'){conn('Подключение к Wi-Fi');flash('Проверка соединения…');let lastError;for(let i=0;i<24;i++){await wait(1000);try{const next=await api('/wifi/status');if(next.status==='error')throw new ApiError(next.message||'Подключение не удалось',400);response=next;if(next.status==='connected'&&next.connected&&next.ssid===ssid)break}catch(e){if(e.status===400||e.status===401)throw e;lastError=e;if(i>=4)break}}if(lastError&&!(response.status==='connected'&&response.connected&&response.ssid===ssid)){flash('Связь с панелью прервана. Проверьте IP на экране куба.');return}}
    if(!(response.status==='connected'&&response.connected&&response.ssid===ssid))throw Error(response.message||'Подключение не подтверждено. Проверьте IP на экране куба.');W={ssid:response.ssid||ssid,ip:response.ip,connected:true};conn('Устройство в сети',true);flash('Адрес подключения: '+response.ip);render()});
  form('ota-form',async()=>{
    const f=$('#ota-file').files[0],type=value('otaType');if(!f||!f.name.toLowerCase().endsWith('.bin'))throw Error('Выберите файл .bin');
    if(type==='filesystem'&&f.size!==2072576)throw Error('Неверный размер файловой системы: требуется 2 072 576 байт.');
    if(type==='firmware'&&(f.size<=0x1018||f.size>0xfeff0))throw Error('Неверный размер бинарного файла прошивки.');
    if(type==='firmware'&&new Uint8Array(await f.slice(0,1).arrayBuffer())[0]!==0xe9)throw Error('Это не необработанный BIN ESP8266 (неверный заголовок).');
    if(!(await confirmAction('Установить '+f.name+' как '+(type==='firmware'?'прошивку':'файловую систему')+'? Не отключайте питание.')))return;
    if(otaXHR)throw Error('Обновление уже выполняется');
    const fd=new FormData();fd.append('file',f,f.name);$('#ota-status').textContent='Проверка CRC32…';const crc32=await fileCRC32(f);
    await enqueueWire(()=>new Promise((resolve,reject)=>{
      const xhr=new XMLHttpRequest();otaXHR=xhr;xhr.open('POST','/api/v1/ota/'+(type==='firmware'?'fw':'fs')+'?size='+f.size+'&crc32='+crc32);xhr.setRequestHeader(LOCAL_HEADER,'local');if(authEnabled&&authVerified&&sessionToken)xhr.setRequestHeader('Authorization','Bearer '+sessionToken);
      const status=$('#ota-status'),bar=$('#ota-progress span');status.textContent='Загрузка…';
      xhr.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);bar.style.width=p+'%';status.textContent='Загрузка · '+p+'%'}};
      xhr.onload=()=>{otaXHR=null;let d={};try{d=JSON.parse(xhr.responseText)}catch{}if(xhr.status>=200&&xhr.status<300&&String(d.status||'').toLowerCase()!=='error'){bar.style.width='100%';status.textContent=localMessage(d.message,'Обновление принято; перезагрузка');flash('Обновление принято');resolve()}else{status.textContent='Ошибка обновления';reject(new ApiError(d.message||'Ошибка загрузки ('+xhr.status+')',xhr.status))}};
      xhr.onerror=()=>{otaXHR=null;status.textContent='Соединение прервано';markConnectionLost();reject(Error('Соединение прервано. Проверьте состояние устройства перед повтором.'))};
      xhr.onabort=()=>{otaXHR=null;status.textContent='Загрузка отменена';resolve()};xhr.timeout=180000; xhr.ontimeout=()=>{otaXHR=null;status.textContent='Истекло время загрузки';markConnectionLost();reject(Error('Обновление не подтверждено; проверьте куб.'))};xhr.send(fd)
    }))
  });
  task('ota-cancel',async()=>{if(otaXHR)otaXHR.abort();await post('/ota/cancel');flash('Запрошена отмена')});
  task('ota-query',async()=>{const d=await api('/ota/status');const p=d.totalBytes?Math.min(100,d.bytesWritten/d.totalBytes*100):0;$('#ota-progress span').style.width=p+'%';$('#ota-status').textContent=localMessage(d.message,d.inProgress?'Обновление выполняется':'Обновление не выполняется')});

}
async function loadPage({recovery=false,navigation=false,preserveDraft=false}={}){
  const previous=page,g=++generation,preserve=(recovery||preserveDraft)&&pageDirty&&!!S;
  pageLoading=true;previewFailed=false;page=location.hash.substring(1);if(!renderers[page]){page='overview';if(location.hash)history.replaceState(null,'','#overview')}
  if(previous!==page)screenDraft=null;if(!preserve||previous!==page){previewRemote=null;render()}
  $('#page').inert=true;conn(recovery?'Восстановление':'Подключение');
  const get=url=>api(url,{scope:g});
  try{
    // Public protection status always precedes device calls, so disabled mode sends no Bearer.
    const reuse=navigation&&page!=='security'&&!!S&&!!D&&!!W&&authKnown&&!connectionLost&&Date.now()-baseReadAt<8000;
    if(!reuse)await readAuth(g);if(g!==generation)return;if(authEnabled&&!authVerified){clearDeviceData();conn('Требуется токен');render();return}
    // ESP8266 handles requests serially. Avoid competing HTTP connections.
    if(!reuse){const st=await get('/settings');if(g!==generation)return;S=st;const weatherConfirmed=finishPendingWeather(S);
      const ds=await get('/device');if(g!==generation)return;D=ds;deviceReadAt=Date.now();if(weatherUpdatePending&&D?.weather?.available&&Number(D.weather.updated)>weatherAwaitingRevision)weatherUpdatePending=false;else if(weatherConfirmed&&D?.weather&&weatherUpdatePending)D.weather={...D.weather,stale:true};
      const wi=await get('/wifi/status');if(g!==generation)return;W=wi;baseReadAt=Date.now()}

    // Diagnostics is a measurement, not a cached preview. Refresh just
    // /device on fast navigation; do not generate three extra requests.
    if(reuse&&page==='diagnostics'){const ds=await get('/device');if(g!==generation)return;D=ds;deviceReadAt=Date.now()}
    if(page==='automation'){const data=await get('/automation');if(g!==generation)return;A=data}
    if(page==='integrations'){const data=await get('/integrations');if(g!==generation)return;I=data}
    if(page==='screens'){const data=await get('/screens');if(g!==generation)return;screenLibrary=data}
    if(page==='display'){const data=await get('/display/rotation');if(g!==generation)return;R=data;const profiles=await get('/profiles');if(g!==generation)return;P=profiles}
    if(page==='timer'){const data=await get('/timer');if(g!==generation)return;setTimerState(data);const tools=await get('/tools');if(g!==generation)return;setToolsState(tools)}
    if(page==='clock'){const config=await get('/ntp/config');if(g!==generation)return;const status=await get('/ntp/status');if(g!==generation)return;N={config,status}}
    if(page==='media'||page==='weather'){const data=await get('/gif');if(g!==generation)return;M=data}
    conn(W?.connected?'Устройство в сети':'Локальный режим',true);restoreConnection();if(!preserve||previous!==page||weatherConfirmedDraft){weatherConfirmedDraft=false;render()}if(customizePending&&page==='display'){customizePending=false;requestAnimationFrame(focusCustomizer)}return true
  }catch(e){if(g!==generation||e.name==='StaleRequest')return;
    if(e.status===401){lockSession();return}
    const hadData=!!S;
    if(transportLost(e)||e.status===503||e.status===429){markConnectionLost();if(!hadData){clearDeviceData();render()}}else{clearDeviceData();connectionLost=false;cancelReconnect();const retry=$('#connection-retry');if(retry)retry.hidden=true;conn('Недоступно');render()}
    if(!recovery)flash(e.name==='AbortError'?'Устройство не ответило вовремя':(e.status===403?((e.message||'Локальный запрос отклонён.')+' Откройте панель по IP куба в своей сети.'):e.message||'Нет связи с устройством'),true)
  }finally{if(g===generation){pageLoading=false;$('#page').inert=false;if(!connectionLost){ensurePreviewRenderer();if(previewReady)setTimeout(loadPreviewState,300)}}}
}
document.addEventListener('DOMContentLoaded',()=>{
  // Remove obsolete credentials migrated from older panel versions without requiring storage access.
  try{if(!sessionStorage.getItem('xcodeon.auth.migrated')){localStorage.removeItem('Authorization');localStorage.removeItem('apiToken');sessionStorage.setItem('xcodeon.auth.migrated','1')}}catch{}
  fillIcons();const mq=matchMedia('(max-width: 900px)');const syncMenu=()=>{$('.sidebar').inert=mq.matches&&!$('.sidebar').classList.contains('open')};mq.addEventListener('change',syncMenu);syncMenu();$('.skip').addEventListener('click',e=>{e.preventDefault();$('#content').focus()});on('refresh','click',()=>busy(()=>loadPage({preserveDraft:true})));on('mobile-nav','click',()=>{const open=$('.sidebar').classList.toggle('open');$('#mobile-nav').setAttribute('aria-expanded',String(open));syncMenu()});
  $('#nav').addEventListener('click',e=>{if(e.target.closest('a')){$('.sidebar').classList.remove('open');$('#mobile-nav').setAttribute('aria-expanded','false');syncMenu()}});
  window.addEventListener('hashchange',()=>{$('.sidebar').classList.remove('open');$('#mobile-nav').setAttribute('aria-expanded','false');syncMenu();loadPage({navigation:true});scheduleBackground(3000);window.scrollTo(0,0)});
  const scheduleBackground=delay=>{if(backgroundTimer!==null)clearTimeout(backgroundTimer);backgroundTimer=setTimeout(backgroundTick,delay)};
  async function backgroundTick(){
    backgroundTimer=null;if(document.hidden)return;
    if(connectionLost){scheduleReconnect();scheduleBackground(5000);return}
    const delay=page==='timer'?3000:$('#cube-preview')?20000:45000;
    if(backgroundBusy||pending||pageLoading||wireActive||wireQueue.length||otaXHR){scheduleBackground(1500);return}
    backgroundBusy=true;const scope=generation;
    try{
      if(page==='timer'&&T){const data=await api('/timer',{background:true,scope});if(scope===generation){setTimerState(data);updateTimerVisual();const state=await api('/tools',{background:true,scope});if(scope===generation){setToolsState(state);updateToolsVisual()}}}
      else if($('#cube-preview')){if(!previewReady&&page==='weather'&&Date.now()>=previewBackoffUntil){const ds=await api('/device',{background:true,scope});if(scope===generation){D=ds;deviceReadAt=Date.now();if(weatherUpdatePending&&D?.weather?.available&&Number(D.weather.updated)>weatherAwaitingRevision)weatherUpdatePending=false;updateWeatherConditions()}}else await loadPreviewState()}
      else if(Date.now()-lastSuccessfulRequest>30000){const status=await api('/auth/status',{background:true,scope,noAuth:true});if(status.enabled!==authEnabled)await loadPage({recovery:true})}
    }catch(e){if(e.status===401)lockSession()}finally{backgroundBusy=false;scheduleBackground(scope===generation?delay:1500)}
  }
  loadPage();scheduleBackground(20000);
  let visualTimer=null;function visualTick(){visualTimer=null;if(document.hidden)return;renderCubeCanvases(false);if(page==='timer'){updateTimerVisual();updateToolsVisual()}visualTimer=setTimeout(visualTick,$('#cube-preview')||page==='timer'?125:1000)}
  visualTick();
  document.addEventListener('visibilitychange',()=>{if(document.hidden){if(backgroundTimer!==null)clearTimeout(backgroundTimer);backgroundTimer=null;if(visualTimer!==null)clearTimeout(visualTimer);visualTimer=null;cancelReconnect()}else{if(visualTimer===null)visualTick();if(connectionLost)scheduleReconnect(true);else{ensurePreviewRenderer();if(weatherWritePending)scheduleWeatherVerification();scheduleBackground(1500)}}});
  window.addEventListener('online',()=>{if(connectionLost){cancelReconnect();scheduleReconnect(true)}else scheduleBackground(1000)});window.addEventListener('offline',markConnectionLost);

});
