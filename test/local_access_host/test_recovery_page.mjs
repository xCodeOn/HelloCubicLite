// SPDX-License-Identifier: GPL-3.0-or-later
// Offline test of the actual flash-resident recovery page's JS, with mocked DOM/HTTP.
import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const html=fs.readFileSync(path.join(root,'include/app/RecoveryPage.h'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
let count=0;
function pass(name,task){task();console.log('PASS '+name);count++}
async function harness(rescue,confirmResult=true,enabled=false){
  const nodes={'#mode':{value:''},'#reboot':{hidden:true},'#reset-auth':{hidden:true},'#authField':{hidden:true},'#authToken':{value:''},'#send':{disabled:false},'#file':{files:[]},'#status':{textContent:''},'#reason':{textContent:''}};
  const calls=[];
  const ctx=vm.createContext({document:{querySelector:s=>nodes[s]}, location:{pathname:rescue?'/rescue':'/legacyupdate'},confirm:()=>confirmResult,FormData,Blob,File,Uint8Array,fetch:async(url,options)=>{if(url==='/api/v1/recovery/reason')return {ok:true,text:async()=>('Файловая система не монтируется')};if(url==='/api/v1/auth/status')return {ok:true,json:async()=>({enabled})};calls.push({url,options});return {ok:true,json:async()=>({status:'ok'})};}});
  vm.runInContext(script,ctx);await new Promise(r=>setImmediate(r));return {nodes,calls};
}
function crc32(buf){let c=0xffffffff;for(let x of buf){c^=x;for(let j=0;j<8;j++)c=(c>>>1)^((c&1)?0xedb88320:0);}return ((c^0xffffffff)>>>0).toString(16).padStart(8,'0')}
const fw=fs.readFileSync(process.argv[2]||path.join(root,'.pio/build/esp12e/firmware.bin'));
const lf=fs.readFileSync(process.argv[3]||path.join(root,'.pio/build/esp12e/littlefs.bin'));
pass('recovery page optional token field hidden and guarded by CSS',()=>{assert.match(html,/id="authField" hidden/);assert.match(html,/\[hidden\]\{display:none!important\}/);assert(!html.match(/Basic /));});
let h=await harness(false);pass('ordinary recovery defaults to FS, optional auth hidden',()=>{assert.equal(h.nodes['#mode'].value,'fs');assert.equal(h.nodes['#authField'].hidden,true)});
pass('normal recovery shows diagnosed cause',()=>assert.equal(h.nodes['#reason'].textContent,'Файловая система не монтируется'));
h.nodes['#file'].files=[new File([lf],'littlefs.bin')];await h.nodes['#send'].onclick();
pass('normal FS upload exact bytes, fixed header, no secret',()=>{assert.equal(h.calls.length,1);let {url,options}=h.calls[0];assert.equal(url,`/api/v1/ota/fs?size=${lf.length}&crc32=${crc32(lf)}`);assert.equal(options.headers['X-XCodeOn'],'local');assert.equal(Object.keys(options.headers).length,1);assert.equal(options.method,'POST');assert.equal(options.body.get('file').size,lf.length);});
h=await harness(false);h.nodes['#mode'].value='fw';h.nodes['#mode'].onchange();h.nodes['#file'].files=[new File([fw],'firmware.bin')];await h.nodes['#send'].onclick();pass('normal unprotected firmware exact CRC and length, no token',()=>{assert.equal(h.calls[0].url,`/api/v1/ota/fw?size=${fw.length}&crc32=${crc32(fw)}`);assert.equal(h.nodes['#authField'].hidden,true);assert.equal(Object.keys(h.calls[0].options.headers).length,1)});
h=await harness(false,true,true);h.nodes['#mode'].value='fw';h.nodes['#mode'].onchange();h.nodes['#file'].files=[new File([fw],'firmware.bin')];await h.nodes['#send'].onclick();pass('protected normal firmware prompts token and no upload without it',()=>{assert.equal(h.nodes['#authField'].hidden,false);assert.equal(h.calls.length,0);assert(h.nodes['#status'].textContent.includes('Введите токен'))});h.nodes['#authToken'].value='example-local-token';await h.nodes['#send'].onclick();pass('protected normal firmware attaches bearer + local header',()=>{assert.equal(h.calls[0].options.headers.Authorization,'Bearer example-local-token');assert.equal(h.calls[0].options.headers['X-XCodeOn'],'local')});
h=await harness(false,true,true);h.nodes['#file'].files=[new File([lf],'littlefs.bin')];await h.nodes['#send'].onclick();pass('protected factory FS restore still no bearer, optional auth hidden',()=>{assert.equal(h.nodes['#authField'].hidden,true);assert.equal(Object.keys(h.calls[0].options.headers).length,1)});
h=await harness(true);pass('rescue defaults firmware, reset/reboot visible, no token',()=>{assert.equal(h.nodes['#mode'].value,'fw');assert.equal(h.nodes['#reboot'].hidden,false);assert.equal(h.nodes['#reset-auth'].hidden,false);assert.equal(h.nodes['#authField'].hidden,true)});h.nodes['#file'].files=[new File([fw],'firmware.bin')];await h.nodes['#send'].onclick();pass('rescue firmware uses local guard and exact CRC',()=>{assert.equal(h.calls[0].url,`/api/v1/rescue/ota?mode=fw&size=${fw.length}&crc32=${crc32(fw)}`);assert.equal(h.calls[0].options.headers['X-XCodeOn'],'local');assert.equal(Object.keys(h.calls[0].options.headers).length,1)});await h.nodes['#reset-auth'].onclick();pass('rescue explicit reset protection uses local guard without secret',()=>{assert.equal(h.calls[1].url,'/api/v1/rescue/security/reset');assert.equal(Object.keys(h.calls[1].options.headers).length,1);assert.equal(h.calls[1].options.headers['X-XCodeOn'],'local')});await h.nodes['#reboot'].onclick();pass('rescue restart uses local guard without secret',()=>{assert.equal(h.calls[2].url,'/api/v1/rescue/reboot');assert.equal(Object.keys(h.calls[2].options.headers).length,1);assert.equal(h.calls[2].options.headers['X-XCodeOn'],'local')});
h=await harness(false);h.nodes['#file'].files=[new File([new Uint8Array(100)],'wrong.bin')];await h.nodes['#send'].onclick();pass('wrong FS size rejected before HTTP',()=>{assert.equal(h.calls.length,0);assert(h.nodes['#status'].textContent.includes('Неверный размер'))});
h=await harness(false,false);h.nodes['#file'].files=[new File([lf],'littlefs.bin')];await h.nodes['#send'].onclick();pass('user cancels backup warning -> no transfer',()=>assert.equal(h.calls.length,0));
console.log(`${count} PASS / 0 FAIL`);
