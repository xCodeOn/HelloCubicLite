#!/usr/bin/env python3
"""Compare native C++ RGB565-decoded pixels against Chromium canvas via WASM."""
from pathlib import Path
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from threading import Thread
from functools import partial
import argparse,subprocess,json,base64,hashlib,copy
from PIL import Image,ImageChops
from playwright.sync_api import sync_playwright
parser=argparse.ArgumentParser();parser.add_argument('native');parser.add_argument('output');parser.add_argument('--chromium',default='/usr/bin/chromium');args=parser.parse_args();out=Path(args.output).resolve();out.mkdir(parents=True,exist_ok=True);web=Path(__file__).resolve().parents[2]/'data/web'
class Handler(SimpleHTTPRequestHandler):
 def log_message(self,*x):pass
 def do_GET(self):
  if self.path=='/preview-test.html':
   content=b'<!doctype html><meta charset=utf-8><script src="/js/clockface-preview.js"></script><canvas id="c" width=240 height=240></canvas>'
   self.send_response(200);self.send_header('Content-Type','text/html');self.send_header('Content-Length',str(len(content)));self.end_headers();self.wfile.write(content);return
  super().do_GET()
http=ThreadingHTTPServer(('127.0.0.1',0),partial(Handler,directory=str(web)));Thread(target=http.serve_forever,daemon=True).start()
base={'settings':{'theme':'weather','accent':'#73A6FF','hourColor':'#FFFFFF','minuteColor':'#FFFFFF','secondColor':'#73A6FF','palette':'graphite','cardStyle':'rounded','weatherLook':'outline','clockFont':'modern','clockTitle':'','dateFormat':'DMY','countdownDate':'2027-01-01','countdownLabel':'Новый год','city':'Симферополь','country':'RU','weatherMedia':'','hour24':True,'celsius':True,'showSeconds':True,'showDate':True,'showForecast':True,'showHumidity':True,'showWeatherIcon':True,'animationEnabled':True,'animationSpeed':2,'blinkColon':True,'clockScale':100,'screenSleep':False,'timerMin':25,'timezone':180,'timezoneAuto':False,'brightness':80},'time':{'year':2026,'month':12,'day':25,'hour':15,'minute':42,'second':18,'weekday':5,'yday':358,'synced':True},'weather':{'available':True,'temp':-3.2,'humidity':72,'code':1,'city':'Симферополь','description':'Переменная облачность','status':'Обновлено','forecast':[{'day':'Пт','temp':4,'minTemp':-3,'code':2},{'day':'Сб','temp':6,'minTemp':-1,'code':0},{'day':'Вс','temp':5,'minTemp':1,'code':61}]},'timer':{'state':'idle','remainingSeconds':1500,'durationSeconds':1500},'ip':'192.168.1.100','now':3140,'fractionMs':140}
textkeys=['theme','accent','hourColor','minuteColor','secondColor','dateFormat','clockFont','clockTitle','palette','cardStyle','weatherLook','countdownDate','countdownLabel','city','country','weatherMedia'];numkeys=['hour24','celsius','showSeconds','showDate','showForecast','showHumidity','showWeatherIcon','animationEnabled','animationSpeed','blinkColon','clockScale','screenSleep','timerMin','timezone','timezoneAuto','worldOffset','brightness']
slots=['clock','date','weather','timer','countdown','label','forecast','world','humidity','empty','wind','pressure','uv','sun','rain','metric','event','notification']
def encode(d,animate):
 lines=[]
 def T(i,v):
  if v is not None:lines.append(f'T {i} {v}')
 def N(i,v):
  if v is not None:lines.append(f'N {i} {int(v) if isinstance(v,bool) else v}')
 s=d['settings'];w=d['weather'];t=d['time'];tool=d.get('tools',d.get('timer',{}));integ=d.get('integrations',{});ex=w.get('extra',{})
 for i,k in enumerate(textkeys):T(i,s.get(k))
 for i,k in enumerate(numkeys):N(i,s.get(k))
 for i,k in enumerate(['city','description','status']):T(16+i,w.get(k))
 T(22,d.get('ip'));T(23,s.get('worldLabel'));T(24,s.get('layoutTitle'));T(25,tool.get('alertLabel'))
 for i,k in enumerate(['notification','metricLabel','metricValue','eventTitle']):T(26+i,integ.get(k))
 for i,k in enumerate(['available','temp','humidity','code']):N(17+i,w.get(k))
 forecast=w.get('forecast',[]);N(21,len(forecast))
 for i,f in enumerate(forecast[:3]):
  T(19+i,f['day']);N(22+i*3,f['temp']);N(23+i*3,f['minTemp']);N(24+i*3,f['code'])
 for i,k in enumerate(['year','month','day','hour','minute','second','weekday','yday','synced']):N(31+i,t.get(k))
 N(40,['timer','pomodoro','stopwatch'].index(tool.get('mode','timer')));N(41,['idle','running','paused','finished'].index(tool.get('state','idle')));N(42,['work','break'].index(tool.get('phase','work')));N(43,tool.get('seconds',tool.get('remainingSeconds',1500)));N(44,tool.get('durationSeconds',1500));N(45,tool.get('alertActive',False))
 for i,k in enumerate(s.get('layoutSlots',[])):N(46+i,slots.index(k))
 for i,rect in enumerate(s.get('layoutRects',[])):
  x,y,rw,rh=rect;N(79+i,x|(y<<2)|((rw-1)<<4)|((rh-1)<<6))
 N(50,integ.get('eventAt'));N(51,integ.get('generation'))
 for i,k in enumerate(['windTenths','pressureTenths','uvTenths','sunrise','sunset']):N(52+i,ex.get(k))
 N(61,w.get('timezoneAvailable',w.get('timezoneMinutes') is not None));N(62,w.get('timezoneMinutes'));N(63,w.get('stale',False));N(64,w.get('generation'));N(65,ex.get('precipStartHour'));precip=ex.get('precip',[]);N(66,len(precip));[N(67+i,v) for i,v in enumerate(precip[:12])]
 lines.append(f'R {d["now"]} {int(animate)} {d.get("fractionMs",0)}');return '\n'.join(lines)+'\n'
settings_path=Path(__file__).resolve().parents[2]/'include/app/Settings.h';theme_count=15 if 'themeCount=15' in settings_path.read_text() else 11
themes=['weather','album','clock1','clock2','clock3','countdown','simple','orbit','minimal','dynamic','timer','flip','world','widgets','calendar'][:theme_count]
cases=[]
for theme in themes:
 d=copy.deepcopy(base);d['settings']['theme']=theme;cases.append((theme+'-default',d,False))
 d=copy.deepcopy(d);d['settings'].update(palette='navy',cardStyle='outline',weatherLook='filled',clockFont='bold',clockScale=110,hour24=False,showSeconds=False,showDate=False,showForecast=False);d['time'].update(hour=23,minute=59,second=59);cases.append((theme+'-custom',d,False))
for theme in ['weather','orbit','minimal','dynamic','flip']:
 d=copy.deepcopy(base);d['settings']['theme']=theme;
 if theme=='flip':d['time'].update(second=0,minute=43)
 cases.append((theme+'-animated',d,True))
# New modes/extras: actual tools, 18 widget kinds, world midnight and leap month.
for mode,state,seconds,duration,phase,alert in [('timer','running',63,120,'work',False),('timer','finished',0,120,'work',True),('pomodoro','running',300,300,'break',True),('stopwatch','paused',3723,86400,'work',False)]:
 d=copy.deepcopy(base);d['settings']['theme']='timer';d['tools']={'mode':mode,'state':state,'seconds':seconds,'durationSeconds':duration,'phase':phase,'alertActive':alert,'alertLabel':'Перерыв' if mode=='pomodoro' else 'Время'};cases.append((f'{mode}-{state}-{phase}',d,False))
for i in range(0,18,4):
 d=copy.deepcopy(base);d['settings'].update(theme='widgets',layoutSlots=(slots[i:i+4]+['clock']*4)[:4],layoutTitle='Мой экран',worldLabel='Токио',worldOffset=540,clockScale=105);d['weather'].update(stale=True,extra={'windTenths':145,'pressureTenths':10123,'uvTenths':37,'sunrise':482,'sunset':1001,'precipStartHour':8,'precip':[0,10,20,45,75,90,60,35,20,10,0,0]});d['integrations']={'notification':'Проверьте встречу','metricLabel':'Температура','metricValue':'22.4 °C','eventTitle':'Совещание','eventAt':1798200000,'generation':7};cases.append((f'widgets-{i}',d,False))
d=copy.deepcopy(base);d['settings'].update(theme='world',worldLabel='Токио',worldOffset=540,timezoneAuto=True);d['weather'].update(timezoneAvailable=True,timezoneMinutes=-300);d['time'].update(hour=23,minute=58,second=30);cases.append(('world-next-day',d,False))
d=copy.deepcopy(base);d['settings'].update(theme='calendar',countdownDate='2028-02-29');d['time'].update(year=2028,month=2,day=29,weekday=2,yday=59);cases.append(('calendar-leap',d,False))
d=copy.deepcopy(base);d['weather']['stale']=True;cases.append(('weather-stale',d,False))
d=copy.deepcopy(base);d['settings']['weatherMedia']='overlay.gif';cases.append(('weather-overlay-fallback',d,True))
d=copy.deepcopy(base);d['settings']['screenSleep']=True;cases.append(('screen-off',d,True))
# User-created geometry: full width, full height, asymmetric 3x2, and invalid overlap.
for name,widgetSlots,rects in [
 ('hero',['clock','weather','forecast','empty'],[[0,0,4,2],[0,2,2,2],[2,2,2,2],[0,0,2,2]]),
 ('vertical',['weather','timer','empty','empty'],[[0,0,2,4],[2,0,2,4],[0,0,2,2],[0,0,2,2]]),
 ('full',['clock','empty','empty','empty'],[[0,0,4,4],[0,0,2,2],[0,0,2,2],[0,0,2,2]]),
 ('offset',['label','timer','empty','empty'],[[1,0,3,2],[0,2,4,2],[0,0,2,2],[0,0,2,2]]),
 ('invalid',['clock','weather','empty','empty'],[[0,0,3,3],[1,1,2,2],[0,0,2,2],[0,0,2,2]])]:
 d=copy.deepcopy(base);d['settings'].update(theme='widgets',layoutSlots=widgetSlots,layoutRects=rects,layoutTitle='Свой экран',clockScale=110,clockFont='bold');cases.append(('layout-'+name,d,False))
# Temperature layout: long city, both units, extreme valid values and no data.
for icon,humidity in [(True,True),(True,False),(False,True),(False,False)]:
 for celsius,value in [(True,-999),(True,99),(False,-40),(False,130),(True,None)]:
  d=copy.deepcopy(base);d['settings'].update(showWeatherIcon=icon,showHumidity=humidity,celsius=celsius)
  d['weather'].update(city='Санкт-Петербург',temp=value if value is not None else 0,available=value is not None,status='Ожидание погоды')
  cases.append((f'weather-fit-{icon}-{humidity}-{celsius}-{value}',d,False))
with sync_playwright() as pw:
 browser=pw.chromium.launch(executable_path=args.chromium,args=['--no-sandbox','--disable-dev-shm-usage']);page=browser.new_page(viewport={'width':320,'height':320});page.goto(f'http://127.0.0.1:{http.server_port}/preview-test.html');status=page.evaluate('XCodeOnPreview.start()');assert status,page.evaluate('String(XCodeOnPreview.error)')
 reports=[]
 for name,data,animate in cases:
  native=out/(name+'-native.ppm');subprocess.run([args.native,str(native)],input=encode(data,animate),text=True,check=True)
  encoded=page.evaluate('([input,anim])=>{if(!XCodeOnPreview.render(document.getElementById("c"),input,{animate:anim}))throw Error("renderer unavailable");return document.getElementById("c").toDataURL("image/png").split(",")[1]}',[data,animate]);canvas=out/(name+'-canvas.png');canvas.write_bytes(base64.b64decode(encoded));a=Image.open(native).convert('RGB');b=Image.open(canvas).convert('RGB');bbox=ImageChops.difference(a,b).getbbox();changed=sum(i!=j for i,j in zip(a.getdata(),b.getdata()));reports.append({'case':name,'changed_pixels':changed,'bbox':bbox,'native_rgb_sha256':hashlib.sha256(a.tobytes()).hexdigest(),'canvas_rgb_sha256':hashlib.sha256(b.tobytes()).hexdigest()});print(name,'PASS' if not bbox else f'FAIL {changed} {bbox}',flush=True)
 browser.close()
(out/'comparison.json').write_text(json.dumps(reports,indent=2));assert all(not x['changed_pixels'] for x in reports),reports
print(f'PASS: {len(reports)} native C++ vs browser Canvas RGB565 frames, zero differing pixels')
