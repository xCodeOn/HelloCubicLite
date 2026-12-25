// SPDX-License-Identifier: GPL-3.0-or-later
const fs=require('node:fs'),path=require('node:path');
const assert=require('node:assert/strict');
const {chromium}=require('playwright');
const codec=require(path.resolve('data/web/js/media-tools.js'));
const dir=process.argv[2];if(!dir)throw Error('fixture dir required');
let pass=0;const check=(v,m)=>{assert.ok(v,m);pass++};
(async()=>{
 // Validate dictionary widths/resets using real full-frame indexed data.
 let seed=1234567;const rand=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed};
 for(const size of [8,31,80,240]){
   for(const count of [64,256]){
     const p=Uint8Array.from({length:size*size},()=>rand()%217);
     const enc=codec.encodeGif([{pixels:p,delay:5}],size,size,0,1800000,count,1);
     check(enc&&enc.frames===1,'encode frame');
     const parsed=codec.parseGif(enc.data);
     const out=codec.decodeLzw(parsed.frames[0]);
     check(out.length===p.length,'decoder exact length');
     if(count===256)check(Buffer.compare(Buffer.from(p),Buffer.from(out))===0,'roundtrip dictionary reset widths');
     else check(out.every(x=>x<64),'64 palette bounded');
   }
 }
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM_BIN || (fs.existsSync(path.resolve('../web-qa/browser-local/chromium')) ? path.resolve('../web-qa/browser-local/chromium') : undefined),headless:true,args:['--no-sandbox','--disable-dev-shm-usage']});
 const page=await browser.newPage();
 await page.setContent('<html lang="ru"><body></body></html>');
 await page.addScriptTag({path:path.resolve('data/web/js/media-tools.js')});
 const convert=async(file,opts,name=file)=>{
   const bytes=fs.readFileSync(path.join(dir,file)).toString('base64');
   const r=await page.evaluate(async({bytes,name,opts})=>{
     const src=Uint8Array.from(atob(bytes),c=>c.charCodeAt(0));
     const f=new File([src],name,{type:'image/'+(name.endsWith('.gif')?'gif':name.endsWith('.png')?'png':'jpeg')});
     try{
       const p=await MediaTools.prepare(f,opts);
       const b=new Uint8Array(await p.blob.arrayBuffer());
       const {blob,...info}=p;
       let binary='';for(let i=0;i<b.length;i+=16384)binary+=String.fromCharCode(...b.subarray(i,i+16384));
       return {info,bytes:btoa(binary),mime:blob.type};
     }catch(e){return {error:e.message}}
   },{bytes,name,opts});
   return r;
 };
 const outputs=[];
 async function normal(file,opts,name,target){
   const r=await convert(file,opts,name);
   check(!r.error,JSON.stringify(r));
   check(r.info.height===(opts.size||240)&&r.info.width===(opts.size||240),'exact normalized square');
   check(r.info.bytes<=opts.maxBytes,'fits available storage');
   check(Buffer.byteLength(r.info.name,'utf8')<=25,'valid filename byte limit');
   const data=Buffer.from(r.bytes,'base64');
   check(data.length===r.info.bytes,'blob bytes metadata matches');
   fs.writeFileSync(path.join(dir,target),data);
   outputs.push({file:target,info:r.info});
   if(r.mime==='image/gif'){
      const p=codec.parseGif(new Uint8Array(data));
      check(p.frames.length===r.info.frames,'actual GIF frame count');
      for(const f of p.frames){check(((f.disposal===2&&f.transparent===0)||(f.disposal===1&&f.transparent<0))&&f.w<=240&&f.h<=240,'firmware-compatible GIF frame');check(codec.decodeLzw(f).length===f.w*f.h,'all encoded GIF frames decoded')}
   }else check(codec.baseline(new Uint8Array(data),opts.size||240),'baseline JPEG output');
   return r.info;
 }
 const source='input.png';
 await normal(source,{mode:'fit',quality:.85,size:240,maxBytes:100000},'Кот + 1.png','fit.jpg');
 await normal(source,{mode:'fill',quality:.85,size:240,maxBytes:100000},'Длинное фото № 123456789.png','fill.jpg');
 await normal('source.gif',{mode:'fit',quality:.85,size:240,maxBytes:1800000},'Ёжик + 1.gif','normalized.gif');
 await normal('source.gif',{mode:'fill',quality:.85,size:80,maxBytes:100000},'Погода.gif','weather.gif');
 const small=await normal('rich.gif',{mode:'fit',quality:.95,size:240,maxBytes:35000},'Анимация.gif','small.gif');
 check(small.frames<small.sourceFrames||small.colors===64,'storage adaptation really used');
 const denied=await convert('source.gif',{mode:'fit',size:240,maxBytes:100});
 check(Boolean(denied.error),'insufficient storage rejected');
 const malformed=await convert('broken.gif',{mode:'fit',size:240,maxBytes:1800000});
 check(Boolean(malformed.error),'malformed GIF rejected');
 for(const bad of ['animated.png','fake.jpg']){
   const rejected=await convert(bad,{mode:'fit',size:240,maxBytes:1800000});
   check(Boolean(rejected.error),'animation/wrong magic rejected '+bad);
 }
 fs.writeFileSync(path.join(dir,'summary.json'),JSON.stringify(outputs,null,2));
 await browser.close();
 console.log(pass+' PASS / 0 FAIL (Node codec + real Chromium Canvas/GIF conversion)');
})().catch(e=>{console.error(e);process.exit(1)});
