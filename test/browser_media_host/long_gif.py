"""Real Chromium tests of native GIF preservation and bounded long conversion.
Optional original GIF arguments are tested without packaging their bytes."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageSequence
from playwright.sync_api import sync_playwright
import tempfile,sys,base64,io,hashlib
root=Path(__file__).resolve().parents[2]; tests=0
def check(v,m):
 global tests
 assert v,m
 tests+=1
with tempfile.TemporaryDirectory() as tmp,sync_playwright() as pw:
 d=Path(tmp)
 def generate(path,size,count):
  frames=[]
  for i in range(count):
   im=Image.new('P',size,0)
   im.putpalette([j for n in range(256) for j in (n,n,n)])
   ImageDraw.Draw(im).rectangle((i%max(1,size[0]-10),0,i%max(1,size[0]-10)+8,8),fill=i%254+1)
   frames.append(im)
  frames[0].save(path,save_all=True,append_images=frames[1:],duration=40,loop=0,disposal=1,optimize=False)
 generate(d/'native.gif',(240,240),230)
 generate(d/'long.gif',(64,64),500)
 browser=pw.chromium.launch(executable_path=str(root.parent/'web-qa/browser-local/chromium'),headless=True,args=['--no-sandbox','--disable-dev-shm-usage'])
 page=browser.new_page();page.set_content('<html></html>');page.add_script_tag(path=str(root/'data/web/js/media-tools.js'))
 def convert(p,opts):
  b=p.read_bytes()
  r=page.evaluate('''async ({data,opts})=>{const f=new File([Uint8Array.from(atob(data),c=>c.charCodeAt(0))],"test.gif");const p=await MediaTools.prepare(f,opts);const b=new Uint8Array(await p.blob.arrayBuffer());let s="";for(let i=0;i<b.length;i+=16384)s+=String.fromCharCode(...b.subarray(i,i+16384));const {blob,...info}=p;return {info,data:btoa(s)}}''',dict(data=base64.b64encode(b).decode(),opts=opts))
  return base64.b64decode(r['data']),r['info']
 def duration(im):return sum(f.info.get('duration',0) for f in ImageSequence.Iterator(im))
 for p in [d/'native.gif',*map(Path,sys.argv[1:])]:
  data=p.read_bytes(); im=Image.open(p)
  result,info=convert(p,dict(size=240,quality=.9,maxBytes=1800000))
  check(data==result,'byte perfect native GIF')
  check(info['frames']==im.n_frames==info['sourceFrames'],'all frames')
  check(duration(Image.open(io.BytesIO(result)))==duration(im),'duration')
  print(p.name,info['frames'],'frames; bytes exact;',len(data),'bytes')
 # Smaller budget forces the encoder to adapt. The native original remains unchanged.
 p=d/'long.gif'; result,info=convert(p,dict(size=80,quality=.9,maxBytes=140000))
 converted=Image.open(io.BytesIO(result)); orig=Image.open(p)
 check(info['sourceFrames']==500,'long input accepted')
 check(1<info['frames']<=360,'bounded animated output')
 check(len(result)<=140000,'storage budget')
 check(duration(orig)==duration(converted),'duration preserved under sampling')
 check(converted.size==(80,80),'size')
 print('500-frame input =>',info['frames'],'frames;',len(result),'bytes; duration preserved')
 # At 240 x 240 with a file too large to fit, adapt rather than reject.
 if len(sys.argv)>1:
  p=Path(sys.argv[1]); result,info=convert(p,dict(size=240,quality=.85,maxBytes=200000))
  check(1<info['frames']<=info['sourceFrames'],'remains animated when compressed')
  check(len(result)<=200000,'low storage budget')
  check(duration(Image.open(p))==duration(Image.open(io.BytesIO(result))),'adapted original duration')
  print('Actual GIF with 200k storage budget:',info['frames'],'frames;',len(result),'bytes')
 browser.close()
print(f'{tests} PASS / 0 FAIL (real Chromium, independent Pillow reference)')
