/* SPDX-License-Identifier: GPL-3.0-or-later
 * xCodeOn browser-only album normalization. No remote dependencies; the MCU
 * receives only baseline JPEG/GIF with bounded dimensions and byte size.
 */
(function(root){
  'use strict';
  const MAX_INPUT=12*1024*1024,MAX_OUTPUT=1800000,MAX_FRAMES=4096,MAX_GIF_PIXELS=4194304,MAX_GIF_WORK=512000000,MAX_RETAINED=360;
  const fail=m=>{throw new Error(m)};
  const postpone=()=>new Promise(resolve=>setTimeout(resolve,0));
  const signature=a=>a.length>=6&&a[0]===71&&a[1]===73&&a[2]===70&&a[3]===56&&(a[4]===55||a[4]===57)&&a[5]===97;
  function filename(raw,kind){
    let base=String(raw||'').replace(/\.[^.]*$/,'').replace(/[^A-Za-zА-Яа-яЁё0-9 +_.()\-]/g,'_').replace(/\.{2,}/g,'.').replace(/^[. ]+/,'').replace(/[. ]+$/,'');
    if(!base)base='изображение';
    const ext=kind==='gif'?'.gif':'.jpg',enc=new TextEncoder();let cut='';
    for(const c of base){if(enc.encode(cut+c+ext).length>25)break;cut+=c}
    cut=cut.replace(/[. ]+$/,'');return (cut||'photo')+ext;
  }
  function options(o={}){
    const size=o.size===80?80:240,mode=o.mode==='fill'?'fill':'fit';
    const maxBytes=Math.min(MAX_OUTPUT,Math.floor(Number.isFinite(o.maxBytes)?o.maxBytes:MAX_OUTPUT));
    if(maxBytes<512)fail('Недостаточно места для изображения.');
    const quality=Math.max(.35,Math.min(.95,Number.isFinite(o.quality)?o.quality:.82));
    return {size,mode,maxBytes,quality};
  }
  function geometry(w,h,size,mode){
    if(!(w>0&&h>0))fail('Некорректный размер изображения.');
    const factor=(mode==='fill'?Math.max:Math.min)(size/w,size/h);
    return {x:(size-w*factor)/2,y:(size-h*factor)/2,w:w*factor,h:h*factor};
  }
  function canvas(w,h){
    const c=document.createElement('canvas');c.width=w;c.height=h;
    const ctx=c.getContext('2d',{willReadFrequently:true});
    if(!ctx)fail('Браузер не поддерживает обработку изображений.');
    ctx.imageSmoothingEnabled=true;ctx.imageSmoothingQuality='high';
    return {c,ctx};
  }
  function paint(ctx,source,w,h,o,transparent){
    ctx.clearRect(0,0,o.size,o.size);
    if(!transparent){ctx.fillStyle='#000';ctx.fillRect(0,0,o.size,o.size)}
    const g=geometry(w,h,o.size,o.mode);ctx.drawImage(source,g.x,g.y,g.w,g.h);
  }
  function baseline(a,size){
    if(a.length<8||a[0]!==255||a[1]!==216||a[a.length-2]!==255||a[a.length-1]!==217)return false;
    let p=2;
    while(p<a.length-2){
      if(a[p++]!==255)return false;
      while(a[p]===255)p++;
      const m=a[p++];if(p+2>a.length)return false;
      const n=a[p]*256+a[p+1];if(n<2||p+n>a.length)return false;
      if(m===192)return n>=8&&a[p+2]===8&&a[p+3]*256+a[p+4]===size&&a[p+5]*256+a[p+6]===size;
      if(m===218||m===217||(m>=192&&m<=207&&m!==196&&m!==200&&m!==204))return false;
      p+=n;
    }
    return false;
  }
  async function staticImage(file,o){
    let source,url=null;
    try{
      if(typeof createImageBitmap==='function'){
        try{source=await createImageBitmap(file,{imageOrientation:'from-image'})}catch(_){}
      }
      if(!source){
        url=URL.createObjectURL(file);
        source=await new Promise((ok,no)=>{const img=new Image();img.onload=()=>ok(img);img.onerror=()=>no(new Error('Формат фото не поддерживается браузером.'));img.src=url});
      }
      const w=source.width,h=source.height;
      if(w*h>25000000||w>12000||h>12000)fail('Слишком большое исходное фото (максимум 25 Мп).');
      const {c,ctx}=canvas(o.size,o.size);paint(ctx,source,w,h,o,false);
      for(let quality=o.quality;quality>=.25;quality-=.1){
        const blob=await new Promise(ok=>c.toBlob(ok,'image/jpeg',quality));
        if(!blob)fail('Браузер не смог сохранить JPG.');
        if(blob.size<=o.maxBytes){
          if(!baseline(new Uint8Array(await blob.arrayBuffer()),o.size))fail('Браузер создал несовместимый JPG.');
          return {blob,name:filename(file.name,'jpg'),width:o.size,height:o.size,kind:'jpg',normalized:true,frames:1,sourceFrames:1,sourceWidth:w,sourceHeight:h,quality:Number(quality.toFixed(2)),bytes:blob.size};
        }
      }
      fail('Даже с меньшим качеством JPG не помещается в доступную память.');
    }finally{
      if(source&&typeof source.close==='function')source.close();
      if(url)URL.revokeObjectURL(url);
    }
  }

  // Bounded GIF parser: source may use disposal 3/interlace/local palettes.
  // Composite in browser memory; opaque full frames do not require disposal 2.
  function parseGif(a){
    if(!signature(a)||a.length>MAX_INPUT)fail('Некорректный или слишком большой GIF.');
    let p=6;
    const need=n=>{if(n<0||p+n>a.length)fail('GIF обрезан или повреждён.')};
    const byte=()=>{need(1);return a[p++]};
    const word=()=>byte()|byte()<<8;
    const take=n=>{need(n);const v=a.subarray(p,p+n);p+=n;return v};
    const blocks=()=>{
      let parts=[],total=0;
      for(;;){const n=byte();if(!n)break;parts.push(take(n));total+=n}
      const out=new Uint8Array(total);let at=0;for(const x of parts){out.set(x,at);at+=x.length}return out;
    };
    const width=word(),height=word();
    if(!(width&&height)||width*height>MAX_GIF_PIXELS||width>2048||height>2048)fail('Исходный GIF превышает 2048×2048.');
    const packed=byte(),bg=byte();byte();
    const global=packed&128?take(3*(2<<(packed&7))):null;
    let gce={delay:2,disposal:0,transparent:-1},frames=[],loop=null,totalWork=0;
    for(;;){
      const marker=byte();
      if(marker===59){if(!frames.length||p!==a.length)fail('Недопустимый конец GIF.');return {width,height,global,bg,frames,loop}}
      if(marker===33){
        const label=byte();
        if(label===249){
          if(byte()!==4)fail('Некорректное управление кадром.');
          const bits=byte(),delay=word(),trans=byte();
          if(byte()!==0||((bits>>2)&7)>3)fail('Неподдерживаемый режим GIF.');
          gce={delay:Math.max(2,delay),disposal:(bits>>2)&7,transparent:bits&1?trans:-1};
        }else if(label===1)fail('GIF с текстовыми блоками не поддерживается.');
        else{
          const data=blocks();
          if(label===255&&data.length>=14&&String.fromCharCode(...data.subarray(0,11))==='NETSCAPE2.0'&&data[11]===1)loop=data[12]|data[13]<<8;
        }
        continue;
      }
      if(marker!==44)fail('Неизвестный блок GIF.');
      const x=word(),y=word(),w=word(),h=word(),flags=byte();
      if(!w||!h||x+w>width||y+h>height)fail('Кадр GIF выходит за границы.');
      const palette=flags&128?take(3*(2<<(flags&7))):global;
      const bits=byte();if(!palette||bits<2||bits>8||gce.transparent>=palette.length/3)fail('Неверная палитра GIF.');
      let compressed=blocks();if(!compressed.length)fail('Пустой кадр GIF.');
      totalWork+=w*h;
      if(frames.length>=MAX_FRAMES||totalWork>MAX_GIF_WORK)fail('GIF превышает предел обработки (4096 кадров или 512 млн декодируемых пикселей).');
      frames.push({x,y,w,h,palette,bits,compressed,interlaced:!!(flags&64),...gce});
      gce={delay:2,disposal:0,transparent:-1};
    }
  }
  function decodeLzw(frame){
    const data=frame.compressed,n=frame.w*frame.h,output=new Uint8Array(n),prefix=new Uint16Array(4096),suffix=new Uint8Array(4096),stack=new Uint8Array(4096);
    const clear=1<<frame.bits,end=clear+1;let next=end+1,bits=frame.bits+1,old=-1,first=0,pos=0,at=0,acc=0,have=0;
    const code=()=>{while(have<bits){if(at>=data.length)return -1;acc|=data[at++]<<have;have+=8}const q=acc&((1<<bits)-1);acc>>>=bits;have-=bits;return q};
    while(true){
      let k=code();if(k<0)fail('Кадр GIF обрезан.');
      if(k===clear){next=end+1;bits=frame.bits+1;old=-1;continue}
      if(k===end){if(pos!==n)fail('Некорректная длина кадра GIF.');return output}
      if(k>next||k>=4096||old<0&&k>=clear)fail('Некорректное сжатие GIF.');
      const raw=k;let count=0;
      if(k===next){if(old<0)fail('Некорректный словарь GIF.');stack[count++]=first;k=old}
      while(k>=clear){
        if(k>=next||count>=4095)fail('Некорректный словарь GIF.');
        stack[count++]=suffix[k];k=prefix[k];
      }
      first=k;stack[count++]=first;
      if(pos+count>n)fail('Кадр GIF декодирован за границы.');
      while(count)output[pos++]=stack[--count];
      if(old>=0&&next<4096){prefix[next]=old;suffix[next]=first;next++;if(next===(1<<bits)&&bits<12)bits++}
      old=raw;
    }
  }
  function background(parsed,transparent){
    const i=parsed.bg*3,g=parsed.global;
    return !transparent&&g&&i+2<g.length?[g[i],g[i+1],g[i+2],255]:[0,0,0,0];
  }
  function rectFill(rgba,width,frame,color){
    for(let y=frame.y;y<frame.y+frame.h;y++){let at=4*(y*width+frame.x);for(let x=0;x<frame.w;x++,at+=4){rgba[at]=color[0];rgba[at+1]=color[1];rgba[at+2]=color[2];rgba[at+3]=color[3]}}
  }
  function composite(parsed,frame,rgba){
    const pixels=decodeLzw(frame),palette=frame.palette;let cursor=0;
    const row=y=>{
      let p=4*((frame.y+y)*parsed.width+frame.x);
      for(let x=0;x<frame.w;x++,p+=4){
        const index=pixels[cursor++];if(index===frame.transparent)continue;
        const i=index*3;if(i+2>=palette.length)fail('GIF использует индекс вне палитры.');
        rgba[p]=palette[i];rgba[p+1]=palette[i+1];rgba[p+2]=palette[i+2];rgba[p+3]=255;
      }
    };
    if(frame.interlaced){for(const [start,step] of [[0,8],[4,8],[2,4],[1,2]])for(let y=start;y<frame.h;y+=step)row(y)}
    else for(let y=0;y<frame.h;y++)row(y);
  }
  function palette(count){
    const lv=count===256?[6,6,6]:[4,4,3],map=new Uint8Array(count*3);
    const quant=(r,g,b,a)=>a<128?0:1+(Math.round(r*(lv[0]-1)/255)*lv[1]+Math.round(g*(lv[1]-1)/255))*lv[2]+Math.round(b*(lv[2]-1)/255);
    let at=3;
    for(let r=0;r<lv[0];r++)for(let g=0;g<lv[1];g++)for(let b=0;b<lv[2];b++){
      map[at++]=Math.round(r*255/(lv[0]-1));map[at++]=Math.round(g*255/(lv[1]-1));map[at++]=Math.round(b*255/(lv[2]-1));
    }
    return {map,quant};
  }
  const bigPalette=palette(256),smallPalette=palette(64),remap=Uint8Array.from({length:256},(_,i)=>i===0?0:smallPalette.quant(bigPalette.map[i*3],bigPalette.map[i*3+1],bigPalette.map[i*3+2],255));
  function indexed(rgba){
    const pixels=new Uint8Array(rgba.length/4);
    for(let i=0,p=0;i<rgba.length;i+=4,p++)pixels[p]=bigPalette.quant(rgba[i],rgba[i+1],rgba[i+2],rgba[i+3]);
    return pixels;
  }
  async function collectFrames(parsed,o){
    const source=canvas(parsed.width,parsed.height),dest=canvas(o.size,o.size),rgba=new Uint8ClampedArray(parsed.width*parsed.height*4),output=[];
    rectFill(rgba,parsed.width,{x:0,y:0,w:parsed.width,h:parsed.height},background(parsed,parsed.frames[0].transparent>=0));
    let previous=null,restore=null;
    const stride=Math.max(1,Math.ceil(parsed.frames.length/MAX_RETAINED));
    for(let i=0;i<parsed.frames.length;i++){
      const f=parsed.frames[i];
      if(previous&&previous.disposal===2)rectFill(rgba,parsed.width,previous,background(parsed,previous.transparent>=0));
      else if(previous&&previous.disposal===3&&restore)rgba.set(restore);
      restore=f.disposal===3?rgba.slice():null;
      composite(parsed,f,rgba);
      if(i%stride===0){
        source.ctx.putImageData(new ImageData(rgba,parsed.width,parsed.height),0,0);
        paint(dest.ctx,source.c,parsed.width,parsed.height,o,true);
        output.push({pixels:indexed(dest.ctx.getImageData(0,0,o.size,o.size).data),delay:f.delay});
      }else output[output.length-1].delay+=f.delay;
      previous=f;await postpone();
    }
    return output;
  }
  function encodeLzw(pixels,minBits,reduce){
    const clear=1<<minBits,end=clear+1,dict=new Map(),output=[];let next=end+1,bits=minBits+1,acc=0,have=0;
    const emit=code=>{acc|=code<<have;have+=bits;while(have>=8){output.push(acc&255);acc>>>=8;have-=8}};
    const reset=()=>{dict.clear();next=end+1;bits=minBits+1};
    emit(clear);let prefix=reduce?remap[pixels[0]]:pixels[0];
    for(let i=1;i<pixels.length;i++){
      const c=reduce?remap[pixels[i]]:pixels[i],key=prefix*256+c,value=dict.get(key);
      if(value!==undefined){prefix=value;continue}
      emit(prefix);
      // Encoder dictionary is one entry ahead of the decoder: change width
      // *after* transmitting the code that lets decoder cross the boundary.
      if(next===(1<<bits)&&bits<12)bits++;
      if(next<4096)dict.set(key,next++);else{emit(clear);reset()}
      prefix=c;
    }
    emit(prefix);if(next===(1<<bits)&&bits<12)bits++;emit(end);
    if(have)output.push(acc&255);
    return output;
  }
  function encodeGif(frames,width,height,loop,maxBytes,count=256,step=1){
    const out=[],word=n=>out.push(n&255,n>>8&255),put=a=>{for(const x of a)out.push(x)},bits=count===256?8:6;
    put([71,73,70,56,57,97]);word(width);word(height);put([128|112|(bits-1),0,0]);put((count===256?bigPalette:smallPalette).map);
    if(loop!==null&&loop!==undefined){put([33,255,11,...Array.from('NETSCAPE2.0',c=>c.charCodeAt(0)),3,1]);word(loop);out.push(0)}
    let written=0;
    function frame(pixels,delay){
      const transparent=pixels.includes(0);
      put([33,249,4,transparent?9:4]);word(Math.min(65535,delay));put([0,0,44]);word(0);word(0);word(width);word(height);put([0,bits]);
      const lzw=encodeLzw(pixels,bits,count!==256);
      for(let i=0;i<lzw.length;i+=255){const n=Math.min(255,lzw.length-i);out.push(n);for(let j=0;j<n;j++)out.push(lzw[i+j])}
      out.push(0);written++;
      if(out.length+1>maxBytes||written>MAX_FRAMES)return false;
      return true;
    }
    for(let i=0;i<frames.length;i+=step){
      let delay=0;for(let j=i;j<Math.min(i+step,frames.length);j++)delay+=frames[j].delay;
      do{if(!frame(frames[i].pixels,delay))return null;delay-=65535}while(delay>0);
    }
    out.push(59);
    return {data:Uint8Array.from(out),frames:written};
  }
  async function gifImage(file,o){
    const bytes=new Uint8Array(await file.arrayBuffer()),parsed=parseGif(bytes);
    // Exact-fit native GIFs need no lossy conversion, and can keep all their
    // frames. Validate the compressed stream before uploading to the cube.
    if(parsed.width===o.size&&parsed.height===o.size&&bytes.length<=o.maxBytes&&o.quality>=.65&&parsed.frames.every(f=>f.disposal<=2)){
      for(const f of parsed.frames){const pixels=decodeLzw(f);for(const index of pixels)if(index>=f.palette.length/3)fail('GIF использует индекс вне палитры.');await postpone()}
      return {blob:new Blob([bytes],{type:'image/gif'}),name:filename(file.name,'gif'),width:o.size,height:o.size,kind:'gif',normalized:true,frames:parsed.frames.length,sourceFrames:parsed.frames.length,sourceWidth:parsed.width,sourceHeight:parsed.height,frameStep:1,bytes:bytes.length};
    }
    const frames=await collectFrames(parsed,o),stride=Math.max(1,Math.ceil(parsed.frames.length/MAX_RETAINED));
    const counts=o.quality<.65?[64]:[256,64];
    const steps=Array.from(new Set([1,2,3,4,6,8,12,16,24,32,48,64,96,frames.length].filter(x=>x<=frames.length)));
    for(const step of steps)for(const colors of counts){
      const encoded=encodeGif(frames,o.size,o.size,parsed.loop,o.maxBytes,colors,step);
      if(encoded){
        const blob=new Blob([encoded.data],{type:'image/gif'});
        return {blob,name:filename(file.name,'gif'),width:o.size,height:o.size,kind:'gif',normalized:true,frames:encoded.frames,sourceFrames:parsed.frames.length,sourceWidth:parsed.width,sourceHeight:parsed.height,frameStep:step*stride,colors,bytes:blob.size};
      }
      await postpone();
    }
    fail('Анимация не помещается в доступную память даже после уменьшения числа кадров.');
  }
  async function staticFormat(file,head){
    const tag=(at,n)=>String.fromCharCode(...head.subarray(at,at+n));
    if(head.length>=3&&head[0]===255&&head[1]===216&&head[2]===255)return;
    if(head.length>=8&&head[0]===137&&tag(1,3)==='PNG'&&head[4]===13&&head[5]===10&&head[6]===26&&head[7]===10){
      // APNG is an animation rather than a static photo. Do not silently drop
      // its frames. Check PNG chunk lengths until the first image-data chunk.
      const bytes=new Uint8Array(await file.arrayBuffer());let p=8;
      while(p+12<=bytes.length){
        const n=(bytes[p]*16777216+bytes[p+1]*65536+bytes[p+2]*256+bytes[p+3]);
        if(n>bytes.length-p-12)fail('Повреждён PNG.');
        const type=String.fromCharCode(...bytes.subarray(p+4,p+8));
        if(type==='acTL')fail('Анимированный PNG не поддерживается: используйте GIF.');
        if(type==='IDAT')return;
        p+=n+12;
      }
      fail('Повреждён PNG.');
    }
    if(tag(0,4)==='RIFF'&&tag(8,4)==='WEBP'){
      if(tag(12,4)==='VP8X'&&(head[20]&2))fail('Анимированный WebP не поддерживается: используйте GIF.');
      return;
    }
    if(tag(0,2)==='BM')return;
    if(tag(4,4)==='ftyp'){
      const brands=[];for(let i=8;i+4<=head.length;i+=4){if(i!==12)brands.push(tag(i,4))}
      if(brands.includes('avis'))fail('Анимированный AVIF не поддерживается: используйте GIF.');
      if(brands.includes('avif'))return;
    }
    fail('Поддерживаются JPG, PNG, GIF, WebP, BMP и AVIF, если браузер умеет их открывать.');
  }
  async function prepare(file,opts={}){
    const o=options(opts);
    if(!file||!file.size||file.size>MAX_INPUT)fail('Выберите изображение размером до 12 МБ.');
    const head=new Uint8Array(await file.slice(0,64).arrayBuffer());
    if(signature(head))return gifImage(file,o);
    // Inspect magic rather than trusting extension/MIME (e.g. reject SVG
    // renamed to JPG). This converter never loads a remote URL.
    await staticFormat(file,head);
    return staticImage(file,o);
  }
  root.MediaTools={prepare,filename,geometry};
  // Pure test seam (Node only), not included in browser window API.
  if(typeof module==='object'&&module.exports)module.exports={parseGif,decodeLzw,composite,palette,indexed,encodeGif,filename,geometry,baseline};
})(typeof globalThis!=='undefined'?globalThis:this);
