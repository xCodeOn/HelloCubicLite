// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <ESP8266WebServer.h>
#include "app/LocalAccess.h"

namespace SafeOta {
// Stored in flash, works even if LittleFS is damaged/unavailable. No CDN, scripts or fonts fetched.
static const char RecoveryHtml[] PROGMEM=R"XCODEON(<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>xCodeOn · Восстановление</title><style>[hidden]{display:none!important}body{background:#12151a;color:#e8eef7;font:16px system-ui;margin:0;padding:24px}main{max-width:560px;margin:6vh auto;background:#1b2028;border:1px solid #394150;border-radius:20px;padding:24px}h1{margin-top:0;font-size:26px}p,label{color:#bac5d6}label{display:block;margin:12px 0}input,button,select{box-sizing:border-box;width:100%;padding:11px;margin-top:6px;border-radius:9px;border:1px solid #465269;background:#141922;color:#fff}button{background:#3562d5;font-weight:bold}pre{white-space:pre-wrap;overflow-wrap:anywhere}small{color:#f3be75}</style><main><h1>xCodeOn · Восстановление</h1><p id="reason">Проверка причины…</p><p>Используйте эту локальную страницу только в доверенном месте и для проверенного образа. Заводская точка Wi-Fi MagicCube, пароль 88888888; пароль общий, а не индивидуальный. Перед прошивкой необходима полная приватная копия Flash 4 МБ и доступ к восстановлению через UART.</p><label>Образ<select id="mode"><option value="fs">Файловая система (littlefs.bin)</option><option value="fw">Прошивка (firmware.bin)</option></select></label><label id="authField" hidden>Токен защиты (только для прошивки при включённой защите)<input id="authToken" type="password" autocomplete="off"></label><label>Проверенный BIN<input id="file" type="file" accept=".bin"></label><small>Замена LittleFS не атомарна. Не отключайте питание или Wi-Fi при загрузке. Пользовательские медиа могут быть перезаписаны.</small><button id="send">Проверить и загрузить</button><button id="reset-auth" hidden>Сбросить защиту панели</button><button id="reboot" hidden>Выйти из восстановления и перезагрузить</button><pre id="status" role="status"></pre></main><script>
const q=s=>document.querySelector(s),rescue=location.pathname==='/rescue';
let authEnabled=null;
function localFetch(url,options={}){return fetch(url,{...options,mode:'same-origin',referrerPolicy:'same-origin',redirect:'error',credentials:'omit',cache:'no-store'});}
function headers(){return {'X-XCodeOn':'local'};}
if(rescue){q('#reason').textContent='Повторяющиеся аварийные перезапуски. Сначала попробуйте выйти из восстановления.';}else{localFetch('/api/v1/recovery/reason',{headers:headers()}).then(async r=>{if(!r.ok)throw Error();q('#reason').textContent=await r.text();}).catch(()=>{q('#reason').textContent='Причина не получена. Не заменяйте LittleFS без полной резервной копии.';});}
function updateTokenField(){q('#authField').hidden=rescue||q('#mode').value!=='fw'||authEnabled===false;}
if(rescue){q('#mode').value='fw';q('#reboot').hidden=false;q('#reset-auth').hidden=false;authEnabled=false;}
else{q('#mode').value='fs';localFetch('/api/v1/auth/status',{headers:headers()}).then(async r=>{if(!r.ok)throw Error();let j=await r.json();if(typeof j.enabled==='boolean')authEnabled=j.enabled;updateTokenField();}).catch(()=>updateTokenField());}
q('#mode').onchange=updateTokenField;updateTokenField();
function uploadHeaders(mode){let h=headers();if(!rescue&&mode==='fw'&&authEnabled!==false){let t=q('#authToken').value.trim();if(authEnabled===true&&!t)throw Error('Введите токен защиты или восстановите доступ через физический режим восстановления.');if(t)h.Authorization='Bearer '+t;}return h;}
async function crc32(f){let c=0xffffffff;for(let p=0;p<f.size;p+=65536){let a=new Uint8Array(await f.slice(p,p+65536).arrayBuffer());for(const x of a){c^=x;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}}return ((c^0xffffffff)>>>0).toString(16).padStart(8,'0');}
q('#send').onclick=async()=>{let b=q('#send'),s=q('#status');try{let f=q('#file').files[0],mode=q('#mode').value;if(!f||!f.name.toLowerCase().endsWith('.bin'))throw Error('Выберите файл .bin.');if(mode==='fs'?f.size!==2072576:(f.size<4121||f.size>1044464))throw Error('Неверный размер файла.');let requestHeaders=uploadHeaders(mode);if(!confirm('Полная резервная копия сохранена и питание стабильное?'))return;b.disabled=true;s.textContent='Проверка CRC32…';let hash=await crc32(f),data=new FormData();data.append('file',f,f.name);s.textContent='Загрузка… CRC32 '+hash;let url=(rescue?'/api/v1/rescue/ota?mode='+mode+'&':'/api/v1/ota/'+mode+'?')+'size='+f.size+'&crc32='+hash;let r=await localFetch(url,{method:'POST',headers:requestHeaders,body:data}),v=await r.json();if(!r.ok||v.status==='error'||v.status==='Error')throw Error(v.message||'Обновление не удалось');s.textContent='Образ принят. Дождитесь перезагрузки и подключитесь к сети устройства.';}catch(e){s.textContent=e.message;}finally{b.disabled=false;}};
q('#reset-auth').onclick=async()=>{if(!rescue||!confirm('Отключить защиту веб-панели и удалить токен? Другие настройки и медиа сохранятся.'))return;try{let r=await localFetch('/api/v1/rescue/security/reset',{method:'POST',headers:headers()});if(!r.ok)throw Error('Не удалось сбросить защиту.');q('#status').textContent='Защита отключена. После перезагрузки панель откроется без токена.';}catch(e){q('#status').textContent=e.message;}};
q('#reboot').onclick=async()=>{if(!confirm('Выйти из восстановления и перезагрузить устройство?'))return;try{let r=await localFetch('/api/v1/rescue/reboot',{method:'POST',headers:headers()});if(!r.ok)throw Error('Запрос заблокирован или перезагрузка не удалась.');q('#status').textContent='Перезагрузка…';}catch(e){q('#status').textContent=e.message;}};
</script></html>)XCODEON";
inline void serveRecovery(ESP8266WebServer& s){
    s.keepAlive(false);
    if(!LocalAccess::allowed(s)){s.send(403,"text/plain; charset=utf-8",F("Доступ только из локальной сети"));return;}
    s.sendHeader(F("Cache-Control"),F("no-store"));
    s.sendHeader(F("X-Frame-Options"),F("DENY"));
    s.sendHeader(F("X-Content-Type-Options"),F("nosniff"));
    s.sendHeader(F("Referrer-Policy"),F("same-origin"));
    s.sendHeader(F("Content-Security-Policy"),F("default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; form-action 'none'; base-uri 'none'"));
    s.send_P(200,PSTR("text/html; charset=utf-8"),RecoveryHtml);
}
}
