#!/usr/bin/env python3
"""Exercise exact patched scan callback and TLS timeout setup extracted from pinned SDK.
Host model only; target build proves actual translation units are linked.
"""
from pathlib import Path
import tempfile,subprocess,re,sys
scan=Path(sys.argv[1]).read_text()
tls=Path(sys.argv[2]).read_text()
def extract(source,start):
 p=source.index(start);i=source.index('{',p);depth=1;j=i+1
 while depth:
  if source[j]=='{':depth+=1
  if source[j]=='}':depth-=1
  j+=1
 return source[p:j]
fns='\n'.join(extract(scan,x) for x in ('void ESP8266WiFiScanClass::_scanDone(', 'void * ESP8266WiFiScanClass::_getScanInfoByIndex(', 'void ESP8266WiFiScanClass::scanDelete(', 'int8_t ESP8266WiFiScanClass::scanComplete('))
src=r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <new>
#include <vector>
struct bss_info {bss_info* next; int8_t rssi; int id; char payload[32];};
#define STAILQ_NEXT(it,field) ((it)->field)
#define OK 0
#define WIFI_SCAN_RUNNING -1
#define WIFI_SCAN_FAILED -2
static bool failAlloc=false;
static size_t allocBytes=0,live=0,maxAlloc=0;
void* operator new[](size_t n,const std::nothrow_t&) noexcept {allocBytes=n;maxAlloc=std::max(n,maxAlloc);if(failAlloc)return nullptr;++live;return std::malloc(n);}
void operator delete[](void* p) noexcept{if(p){assert(live>0);--live;std::free(p);}}
static int scheduled=0;
void esp_schedule(){scheduled++;}
struct ESP8266WiFiScanClass{
 static inline bool _scanAsync=false,_scanStarted=false,_scanComplete=false;
 static inline size_t _scanCount=0;static inline void* _scanResult=nullptr;
 static inline std::function<void(int)> _onComplete;
 static void _scanDone(void*,int);
 static void* _getScanInfoByIndex(int);
 static void scanDelete();
 static int8_t scanComplete();
};
''' + fns + r'''
using C=ESP8266WiFiScanClass;
static unsigned checks=0;
static void check(const char* label,bool b){assert(b);std::cout<<"PASS "<<label<<"\n";checks++;}
static void begin(bool async=true){C::scanDelete();C::_scanStarted=true;C::_scanAsync=async;}
int main(){
 std::vector<bss_info> v(350);
 for(size_t i=0;i<v.size();i++){v[i].next=i+1<v.size()?&v[i+1]:nullptr;v[i].rssi=int8_t(-100+((i*37)%95));v[i].id=int(i);memset(v[i].payload,int(i)&255,sizeof v[i].payload);}
 auto expected=v;std::stable_sort(expected.begin(),expected.end(),[](auto&a,auto&b){return a.rssi>b.rssi;});
 int called=-1;begin();C::_onComplete=[&](int n){called=n;};
 check("async running state",C::scanComplete()==WIFI_SCAN_RUNNING);
 C::_scanDone(v.data(),OK);
 check("dense 350 APs cap32 without int8 overflow",C::scanComplete()==32&&C::_scanCount==32&&called==32&&allocBytes==32*sizeof(bss_info));
 bool equal=true;for(int i=0;i<32;i++){auto* got=(bss_info*)C::_getScanInfoByIndex(i);equal&=got&&got->id==expected[i].id&&got->rssi==expected[i].rssi&&memcmp(got->payload,expected[i].payload,sizeof got->payload)==0;}
 check("strongest descending RSSI and stable ties exact payload",equal);
 check("negative and count boundary rejected",!C::_getScanInfoByIndex(-1)&&!C::_getScanInfoByIndex(32)&&!C::_getScanInfoByIndex(127)&&C::_getScanInfoByIndex(31));
 check("async completion clears callback",!C::_onComplete&&!C::_scanStarted&&C::_scanComplete);
 C::scanDelete();check("delete releases result and state",live==0&&!C::_scanResult&&C::scanComplete()==WIFI_SCAN_FAILED);
 begin(false);v[2].next=nullptr;C::_scanDone(v.data(),OK);
 check("under cap exact allocation and sync wake",C::scanComplete()==3&&allocBytes==3*sizeof(bss_info)&&scheduled==1);
 C::scanDelete();begin();failAlloc=true;called=-1;C::_onComplete=[&](int n){called=n;};C::_scanDone(v.data(),OK);
 check("allocation failure completes with zero, no dereference",called==0&&C::scanComplete()==0&&C::_scanResult==nullptr&&live==0);
 failAlloc=false;begin();C::_scanDone(nullptr,OK);
 check("empty successful scan completes zero",C::scanComplete()==0&&!C::_scanResult);
 begin();C::_scanDone(v.data(),1);
 check("SDK error completes zero and no allocation",C::scanComplete()==0&&!C::_scanResult&&live==0);
 begin();C::scanDelete(); // SDK scanDelete is not a cancellation; callback still finishes.
 check("pending scanDelete retains stock running lifecycle",C::scanComplete()==WIFI_SCAN_RUNNING);
 C::_scanDone(v.data(),OK);check("late callback completes normally, can be deleted",C::scanComplete()==3);
 C::scanDelete();check("all allocations reclaimed and bounded",live==0&&maxAlloc<=32*sizeof(bss_info));
 std::cout<<checks<<" PASS / 0 FAIL\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'scan.cpp';p.write_text(src);exe=Path(d)/'scan'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-O2',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
# Verify actual TLS source prefix preserves requested timeout and certificate path unchanged
fn=extract(tls,'bool WiFiClientSecureCtx::_connectSSL(')
prefix=fn[:fn.index('#ifdef DEBUG_ESP_SSL')]
assert 'const auto requestedTimeout = _timeout;' in prefix
assert '_freeSSL();\n  _timeout = requestedTimeout;' in prefix
assert fn.count('_installClientX509Validator()')==1 and 'br_ssl_client_reset(_sc.get(), hostName,' in fn and '_wait_for_handshake()' in fn
# Compile exact prefix statements in a stub. Success default post-handshake rule is
# unchanged; on explicit failure cleanup still resets, caller may set again.
body=prefix[prefix.index('  const auto requestedTimeout'):].strip()
src2='''#include <cassert>
#include <iostream>
struct C {unsigned _timeout=15000;bool _oom_err=true;void _freeSSL(){_timeout=15000;} void actualPrefix(){'''+body+''' }
bool handshake(bool ok){actualPrefix();if(!ok){_freeSSL();return false;} _timeout=5000;return true;}
};
int main(){C c;c.actualPrefix();assert(c._timeout==15000&&!c._oom_err);std::cout<<"PASS default handshake timeout retained\\n";
c._timeout=1200;c.actualPrefix();assert(c._timeout==1200);std::cout<<"PASS explicit timeout retained after initial cleanup\\n";
c._timeout=900;assert(!c.handshake(false)&&c._timeout==15000);c._timeout=900;c.actualPrefix();assert(c._timeout==900);std::cout<<"PASS failed/retry explicit timeout reconfiguration\\n";
assert(c.handshake(true)&&c._timeout==5000);std::cout<<"PASS stock post-success 5s timeout preserved\\n";}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'tls.cpp';p.write_text(src2);exe=Path(d)/'tls'
 subprocess.run(['g++','-std=c++17','-O2',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS unchanged certificate validator, SNI reset and BearSSL handshake call path statically verified')
# Actual changed TLS iobuf function: prove both heap-selector branches with
# fault injection; a failed buffer allocation must not allocate a control block.
alloc=extract(tls,'std::shared_ptr<unsigned char> WiFiClientSecureCtx::_alloc_iobuf(')
allocsrc=r'''
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
static int selected=0,tries=0,normal=0;static bool primaryFail=false,alternateFail=false,track=false;
struct HeapSelectIram{int prev=selected;HeapSelectIram(){selected=1;}~HeapSelectIram(){selected=prev;}};
struct HeapSelectDram{int prev=selected;HeapSelectDram(){selected=2;}~HeapSelectDram(){selected=prev;}};
void* operator new[](size_t n,const std::nothrow_t&) noexcept{++tries;if((selected==1&&primaryFail)||(selected==2&&alternateFail))return nullptr;return std::malloc(n);}
void operator delete[](void* p) noexcept{std::free(p);}
void* operator new(size_t n){if(track)++normal;if(void*p=std::malloc(n))return p;throw std::bad_alloc();}
void operator delete(void*p) noexcept{std::free(p);}
void operator delete(void*p,size_t) noexcept{std::free(p);}
struct WiFiClientSecureCtx{std::shared_ptr<unsigned char> _alloc_iobuf(size_t);};
'''+alloc+r'''
int main(){WiFiClientSecureCtx c;auto trial=[&](){tries=normal=0;track=true;auto p=c._alloc_iobuf(512);track=false;assert(selected==0);return p;};
{auto p=trial();assert(p&&tries==1&&normal==1);std::cout<<"PASS primary TLS buffer success\n";}
primaryFail=true;{auto p=trial();assert(p&&tries==2&&normal==1);std::cout<<"PASS fallback buffer only constructs live control block\n";}
alternateFail=true;{auto p=trial();assert(!p&&tries==2&&normal==0);std::cout<<"PASS both TLS buffer allocations fail with no ordinary new\n";}}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'alloc.cpp';p.write_text(allocsrc);exe=Path(d)/'alloc'
 subprocess.run(['g++','-std=c++17','-O0',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
# Exact same allocation function in target's IRAM-only build: allocation
# failure is returned to BearSSL, never consumes unbudgeted DRAM.
strict=allocsrc[:allocsrc.index('int main(){WiFiClientSecureCtx')]+r'''
int main(){WiFiClientSecureCtx c;auto trial=[&](){tries=normal=0;track=true;auto p=c._alloc_iobuf(512);track=false;assert(selected==0);return p;};
{auto p=trial();assert(p&&tries==1&&normal==1);std::cout<<"PASS strict IRAM alloc success\n";}
primaryFail=true;{auto p=trial();assert(!p&&tries==1&&normal==0);std::cout<<"PASS strict IRAM OOM refuses DRAM fallback and control block\n";}}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'strict.cpp';p.write_text(strict);exe=Path(d)/'strict'
 subprocess.run(['g++','-std=c++17','-O0','-DXCODEON_TLS_IRAM_ONLY','-DUMM_HEAP_IRAM=1',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
# Extract target-only numeric diagnostic, preserve full original code including
# alert masks and allocator code, bounded optional message output.
errfn=extract(tls,'int WiFiClientSecureCtx::getLastSSLError(')
errsrc=r'''#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
static int raw=0;int br_ssl_engine_last_error(void*){return raw;}
struct WiFiClientSecureCtx {bool _oom_err=false,_sc=false,_sc_svr=false;void *_eng=nullptr;int getLastSSLError(char*,size_t);};
'''+errfn+r'''
int main(){WiFiClientSecureCtx c;char buf[20];assert(c.getLastSSLError(nullptr,0)==0);c._sc=true;raw=62;assert(c.getLastSSLError(buf,sizeof buf)==62&&!strcmp(buf,"TLS 62"));raw=552;assert(c.getLastSSLError(nullptr,0)==552);c._oom_err=true;assert(c.getLastSSLError(nullptr,0)==-1000);c.getLastSSLError(buf,1);assert(buf[0]==0);std::cout<<"PASS numeric TLS diagnostics exact raw alerts, OOM, empty and bounded destination\n";}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'err.cpp';p.write_text(errsrc);exe=Path(d)/'err'
 subprocess.run(['g++','-std=c++17','-O0','-DXCODEON_TLS_NUMERIC_ERRORS',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
tcp=Path(sys.argv[3]).read_text()
connect=extract(tcp,'int WiFiClient::connect(IPAddress ip, uint16_t port)')
tcpsrc=r'''
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <iostream>
struct tcp_pcb{uint16_t local_port=0;};static bool failPcb=false,failClient=false,failConnect=false;static int pcbs=0,aborts=0,refs=0;
tcp_pcb* tcp_new(){if(failPcb)return nullptr;++pcbs;return new tcp_pcb;}
void tcp_abort(tcp_pcb* p){assert(p);++aborts;--pcbs;delete p;}
struct IPAddress{};
struct ClientContext{tcp_pcb* pcb;int count=0;ClientContext(tcp_pcb*p,void*,void*):pcb(p){}void ref(){++refs;++count;}void unref(){--refs;if(!--count){--pcbs;delete pcb;delete this;}}void setTimeout(unsigned){}int connect(IPAddress,uint16_t){return !failConnect;}static void* operator new(size_t n,const std::nothrow_t&) noexcept{return failClient?nullptr:std::malloc(n);}static void operator delete(void*p){std::free(p);}};
static bool defaultSync=false,defaultNoDelay=false;
struct WiFiClient{ClientContext* _client=nullptr;unsigned _timeout=100;static inline uint16_t _localPort=0;void stop(){}void setSync(bool){}void setNoDelay(bool){}int connect(IPAddress,uint16_t);};
'''+connect+r'''
int main(){WiFiClient c;failPcb=true;assert(!c.connect({},443)&&pcbs==0&&aborts==0);std::cout<<"PASS no PCB gracefully returns\n";failPcb=false;failClient=true;assert(!c.connect({},443)&&pcbs==0&&aborts==1&&!c._client&&refs==0);std::cout<<"PASS client context OOM aborts unused TCP PCB exactly once\n";
failClient=false;failConnect=true;assert(!c.connect({},443)&&pcbs==0&&aborts==1&&!c._client&&refs==0);std::cout<<"PASS unchanged established-context connect failure cleanup\n";failConnect=false;assert(c.connect({},443)&&pcbs==1&&refs==1&&c._client);assert(c.connect({},443)&&pcbs==1&&refs==1&&c._client);c._client->unref();assert(pcbs==0&&refs==0);std::cout<<"PASS success and reconnect retain one live context\n";}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'tcp.cpp';p.write_text(tcpsrc);exe=Path(d)/'tcp'
 subprocess.run(['g++','-std=c++17','-O0',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
