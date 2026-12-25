/* SPDX-License-Identifier: GPL-3.0-or-later
 * xCodeOn LCD preview: the same ClockFace.cpp compiled for browser WebAssembly.
 * It runs on the browser, never allocates a framebuffer on the ESP8266.
 */
(function(global){
  'use strict';
  const script=document.currentScript;
  const wasmUrl=new URL('clockface-preview.wasm',script&&script.src||location.href);
  let exports=null,loadError=null;
  const encoder=new TextEncoder();
  // Stable IDs match test/preview_shared/preview_fields.h.
  const textSettings=['theme','accent','hourColor','minuteColor','secondColor','dateFormat','clockFont','clockTitle','palette','cardStyle','weatherLook','countdownDate','countdownLabel','city','country','weatherMedia'];
  const numberSettings=['hour24','celsius','showSeconds','showDate','showForecast','showHumidity','showWeatherIcon','animationEnabled','animationSpeed','blinkColon','clockScale','screenSleep','timerMin','timezone','timezoneAuto','worldOffset','brightness'];
  const weatherSlots=['clock','date','weather','timer','countdown','label','forecast','world','humidity','empty','wind','pressure','uv','sun','rain','metric','event','notification'];
  const toolModes=['timer','pomodoro','stopwatch'],toolStates=['idle','running','paused','finished'],toolPhases=['work','break'];
  const mem=()=>exports.memory.buffer;
  function setText(id,val){if(val==null)return;const ptr=exports.preview_buffer(),dst=new Uint8Array(mem(),ptr,255);const result=encoder.encodeInto(String(val),dst);exports.preview_text(id,result.written);}
  function setNumber(id,val){if(val==null||val==='')return;const n=typeof val==='boolean'?(val?1:0):Number(val);if(Number.isFinite(n))exports.preview_number(id,n);}
  function fill(input){
    const cfg=input.settings||{},t=input.time||{},w=input.weather||{},tools=input.tools||input.timer||{},integ=input.integrations||{};
    exports.preview_reset();textSettings.forEach((key,id)=>setText(id,cfg[key]));numberSettings.forEach((key,id)=>setNumber(id,cfg[key]));
    setText(16,w.city);setText(17,w.description);setText(18,w.status);setText(22,input.ip);setText(23,cfg.worldLabel);setText(24,cfg.layoutTitle);setText(25,tools.alertLabel);
    setText(26,integ.notification);setText(27,integ.metricLabel);setText(28,integ.metricValue);setText(29,integ.eventTitle);
    setNumber(17,!!w.available);setNumber(18,w.temp);setNumber(19,w.humidity);setNumber(20,w.code);const forecast=Array.isArray(w.forecast)?w.forecast.slice(0,3):[];setNumber(21,forecast.length);
    forecast.forEach((f,i)=>{setText(19+i,f.day);setNumber(22+i*3,f.temp);setNumber(23+i*3,f.minTemp);setNumber(24+i*3,f.code);});
    ['year','month','day','hour','minute','second','weekday','yday'].forEach((key,i)=>setNumber(31+i,t[key]));setNumber(39,!!t.synced);
    setNumber(40,Math.max(0,toolModes.indexOf(String(tools.mode||'timer'))));setNumber(41,Math.max(0,toolStates.indexOf(String(tools.state||'idle'))));setNumber(42,Math.max(0,toolPhases.indexOf(String(tools.phase||'work'))));
    setNumber(43,tools.seconds??tools.remainingSeconds??(tools.remainingMs!=null?Math.ceil(tools.remainingMs/1000):(cfg.timerMin||25)*60));setNumber(44,tools.durationSeconds??(cfg.timerMin||25)*60);setNumber(45,!!tools.alertActive);
    if(Array.isArray(cfg.layoutSlots))cfg.layoutSlots.slice(0,4).forEach((slot,i)=>{const index=weatherSlots.indexOf(String(slot));if(index>=0)setNumber(46+i,index);});
    if(cfg.layoutRects!==undefined){if(!Array.isArray(cfg.layoutRects)||cfg.layoutRects.length!==4)setNumber(79,0);else cfg.layoutRects.forEach((rect,i)=>{if(!Array.isArray(rect)||rect.length!==4||!rect.every(Number.isInteger)){setNumber(79+i,0);return;}const [x,y,w,h]=rect;const valid=x>=0&&y>=0&&x<4&&y<4&&w>=2&&h>=2&&x+w<=4&&y+h<=4;setNumber(79+i,valid?(x|(y<<2)|((w-1)<<4)|((h-1)<<6)):0);});}
    setNumber(50,integ.eventAt);setNumber(51,integ.generation);const extra=w.extra||{};const minutes=v=>typeof v==='string'&&/^\d{2}:\d{2}$/.test(v)?Number(v.slice(0,2))*60+Number(v.slice(3)):v;
    setNumber(52,extra.windTenths??(w.windKph!=null?Math.round(Number(w.windKph)*10):null));setNumber(53,extra.pressureTenths??(w.pressureHpa!=null?Math.round(Number(w.pressureHpa)*10):null));setNumber(54,extra.uvTenths??(w.uv!=null?Math.round(Number(w.uv)*10):null));setNumber(55,minutes(extra.sunrise??w.sunrise));setNumber(56,minutes(extra.sunset??w.sunset));
    setNumber(61,w.timezoneAvailable??(w.timezoneMinutes!=null));setNumber(62,w.timezoneMinutes);setNumber(63,!!w.stale);setNumber(64,w.generation);setNumber(65,extra.precipStartHour??w.precipStartHour);const precip=extra.precip??w.precip??w.hourPrecip;if(Array.isArray(precip)){setNumber(66,Math.min(12,precip.length));precip.slice(0,12).forEach((value,i)=>setNumber(67+i,value));}
  }
  function pixels(input={},options={}){
    if(!exports)return null;fill(input);let now=Number(input.now);if(!Number.isFinite(now))now=0;let fraction=Number(input.fractionMs||0);if(!Number.isFinite(fraction))fraction=0;
    const flags=(options.animate===false?0:1)|(options.incremental?2:0);
    const ptr=exports.preview_render(now>>>0,flags,Math.max(0,Math.min(999,fraction))>>>0);return new Uint16Array(mem(),ptr,exports.preview_pixels()).slice();
  }
  function imageData(frame){const out=new Uint8ClampedArray(240*240*4);for(let i=0,j=0;i<frame.length;i++,j+=4){const c=frame[i];out[j]=Math.floor(((c>>11)&31)*255/31);out[j+1]=Math.floor(((c>>5)&63)*255/63);out[j+2]=Math.floor((c&31)*255/31);out[j+3]=255;}return new ImageData(out,240,240);}
  function render(canvas,input={},options={}){if(!exports||!canvas)return false;const frame=pixels(input,options);if(!frame)return false;if(canvas.width!==240)canvas.width=240;if(canvas.height!==240)canvas.height=240;const ctx=canvas.getContext('2d',{alpha:false});if(!ctx)return false;ctx.putImageData(imageData(frame),0,0);return true;}
  function mediaRect(settings={},media={}){if(settings.screenSleep)return null;if(settings.theme==='album'&&media.current)return {x:0,y:0,width:240,height:240,name:media.current};if(settings.theme==='weather'&&settings.showWeatherIcon!==false&&settings.weatherMedia)return{x:144,y:84,width:80,height:80,name:settings.weatherMedia};return null;}
  let attempts=0,pending=null,finishReady;const firstReady=new Promise(resolve=>{finishReady=resolve;});
  async function loadRenderer(){
    const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),20000);
    try{
      const res=await fetch(wasmUrl,{cache:'no-cache',signal:controller.signal});if(!res.ok)throw new Error('LCD renderer HTTP '+res.status);
      // libc's optional stdio hooks have no access to the browser or device filesystem.
      const wasi={fd_close:()=>0,fd_seek:()=>70,random_get:(ptr,len)=>{if(!exports)return 1;const buf=new Uint8Array(mem(),ptr,len);for(let n=0;n<len;n+=65536)crypto.getRandomValues(buf.subarray(n,Math.min(len,n+65536)));return 0;},fd_write:(fd,iov,count,written)=>{if(exports&&written){let total=0;const view=new DataView(mem());for(let i=0;i<count;i++)total+=view.getUint32(iov+i*8+4,true);view.setUint32(written,total,true);}return 0;}};
      const result=await WebAssembly.instantiate(await res.arrayBuffer(),{wasi_snapshot_preview1:wasi});exports=result.instance.exports;exports._initialize();return true;
    }catch(error){exports=null;loadError=error;return false;}finally{clearTimeout(timeout);}
  }
  function start(){if(exports)return Promise.resolve(true);if(pending)return pending;if(attempts>=2)return Promise.resolve(false);attempts++;loadError=null;pending=loadRenderer().then(ok=>{pending=null;if(attempts===1)finishReady(ok);return ok;},error=>{pending=null;exports=null;loadError=error;if(attempts===1)finishReady(false);return false;});return pending;}
  global.XCodeOnPreview=Object.freeze({get ready(){return pending||firstReady;},start,render,pixels,mediaRect,get error(){return loadError;}});
})(window);
