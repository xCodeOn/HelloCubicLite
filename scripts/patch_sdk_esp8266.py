"""Generate bounded ESP8266 Arduino 3.1.2 Wi-Fi scan callback.
Use PlatformIO build middleware to replace only this translation unit with
an SHA-pinned, project-build-local copy. Never edit installed SDK files.
"""
from pathlib import Path
import hashlib
EXPECTED='cdf4264eae07d560edc43f2734a1a13c3f3417e3416034bb9c9e04240fa8f4f3'
OLD='''        int i = 0;
        bss_info* head = reinterpret_cast<bss_info*>(result);

        for(bss_info* it = head; it; it = STAILQ_NEXT(it, next), ++i)
            ;
        ESP8266WiFiScanClass::_scanCount = i;
        if(i == 0) {
            ESP8266WiFiScanClass::_scanResult = 0;
        } else {
            bss_info* copied_info = new bss_info[i];
            i = 0;
            for(bss_info* it = head; it; it = STAILQ_NEXT(it, next), ++i) {
                memcpy(copied_info + i, it, sizeof(bss_info));
            }

            ESP8266WiFiScanClass::_scanResult = copied_info;
        }'''
NEW='''        // xCodeOn: retain at most 32 strongest APs, bounded allocation in
        // the SDK callback. int8_t scanComplete result cannot overflow.
        constexpr size_t limit = 32;
        bss_info* head = reinterpret_cast<bss_info*>(result);
        size_t count = 0;
        for(bss_info* it = head; it && count < limit; it = STAILQ_NEXT(it, next))
            ++count;
        ESP8266WiFiScanClass::_scanCount = 0;
        ESP8266WiFiScanClass::_scanResult = 0;
        if(count) {
            bss_info* copied_info = new(std::nothrow) bss_info[count];
            if(copied_info) {
                size_t used = 0;
                for(bss_info* it = head; it; it = STAILQ_NEXT(it, next)) {
                    // Stable descending RSSI order, with earliest entries
                    // retained on ties. Insertion moves at most 31 records.
                    size_t pos = used;
                    while(pos && it->rssi > copied_info[pos-1].rssi)
                        --pos;
                    if(pos >= count)
                        continue;
                    size_t end = used < count ? used : count-1;
                    if(end > pos)
                        memmove(copied_info+pos+1, copied_info+pos, (end-pos)*sizeof(bss_info));
                    memcpy(copied_info+pos, it, sizeof(bss_info));
                    if(used < count)
                        ++used;
                }
                ESP8266WiFiScanClass::_scanCount = used;
                ESP8266WiFiScanClass::_scanResult = copied_info;
            }
            // On insufficient heap preserve normal completion lifecycle and
            // report zero retained networks, never dereference nullptr.
        }'''
def patch_scan(raw):
    assert hashlib.sha256(raw).hexdigest()==EXPECTED,'Unexpected ESP8266WiFiScan.cpp: exact Arduino ESP8266 3.1.2 required'
    # Original official package file is CRLF; preserve newline format.
    source=raw.decode('utf-8').replace('\r\n','\n')
    assert source.count(OLD)==1
    source=source.replace(OLD,NEW)
    needle='#include <coredecls.h>'
    assert source.count(needle)==1
    source=source.replace(needle,needle+'\n#include <new>')
    needle='(size_t) i > ESP8266WiFiScanClass::_scanCount'
    assert source.count(needle)==1
    source=source.replace(needle,'(size_t) i >= ESP8266WiFiScanClass::_scanCount')
    return source.replace('\n','\r\n').encode('utf-8')
TLS_EXPECTED='c993ccd21b962c67e3e07ff4747ab4d812ecbf619223aaf54443e971cfd5c487'
def patch_tls(raw):
    assert hashlib.sha256(raw).hexdigest()==TLS_EXPECTED,'Unexpected WiFiClientSecureBearSSL.cpp: exact Arduino ESP8266 3.1.2 required'
    source=raw.decode('utf-8')
    prefix=['bool WiFiClientSecureCtx::_connectSSL(const char* hostName) {','  DEBUG_BSSL("_connectSSL: start connection'+chr(92)+'n");']
    anchor=chr(10).join(prefix+['  _freeSSL();','  _oom_err = false;'])
    replacement=chr(10).join(prefix+['  // xCodeOn: preserve caller-configured handshake timeout across cleanup.',
      '  const auto requestedTimeout = _timeout;','  _freeSSL();','  _timeout = requestedTimeout;','  _oom_err = false;'])
    assert source.count(anchor)==1
    source=source.replace(anchor,replacement)
    old="""  auto sptr = std::shared_ptr<unsigned char>(new (std::nothrow) unsigned char[sz], std::default_delete<unsigned char[]>());
  if (!sptr) {
    HeapSelectDram alternate;
    sptr = std::shared_ptr<unsigned char>(new (std::nothrow) unsigned char[sz], std::default_delete<unsigned char[]>());
  }
  return sptr;"""
    new="""  // xCodeOn: a failed nothrow buffer allocation must not construct a
  // shared_ptr control block for nullptr (ordinary new may abort on OOM).
  auto* bytes = new (std::nothrow) unsigned char[sz];
  if (bytes)
    return std::shared_ptr<unsigned char>(bytes, std::default_delete<unsigned char[]>());
#if !defined(XCODEON_TLS_IRAM_ONLY)
  {
    HeapSelectDram alternate;
    bytes = new (std::nothrow) unsigned char[sz];
    if (bytes)
      return std::shared_ptr<unsigned char>(bytes, std::default_delete<unsigned char[]>());
  }
#elif !defined(UMM_HEAP_IRAM)
#error "TLS IRAM-only build requires a real secondary heap"
#endif
  // Do not fall back to DRAM under split-budget mode. It is not budgeted.
  return {};"""
    assert source.count(old)==1
    source=source.replace(old,new)
    # Avoid linking the stock multi-KiB English diagnostic string table in
    # the tiny flash slot. Numeric BearSSL/alert codes retain actual cause.
    start='int WiFiClientSecureCtx::getLastSSLError(char *dest, size_t len) {\n'
    end='  return err;\n}\n\nbool WiFiClientSecure::probeMaxFragmentLength('
    assert source.count(start)==1 and source.count(end)==1
    source=source.replace(start,start+"""#if defined(XCODEON_TLS_NUMERIC_ERRORS)
  const int err = _oom_err ? -1000 : ((_sc || _sc_svr) ? br_ssl_engine_last_error(_eng) : 0);
  if (dest && len) snprintf(dest, len, "TLS %d", err);
  return err;
#else
""")
    source=source.replace(end,'  return err;\n#endif\n}\n\nbool WiFiClientSecure::probeMaxFragmentLength(')
    return source.encode('utf-8')
TCP_EXPECTED='b766b52f307c8cdff24b8192fbd526520978c297eee934058af457704f45afc6'
def patch_tcp(raw):
    assert hashlib.sha256(raw).hexdigest()==TCP_EXPECTED,'Unexpected WiFiClient.cpp: exact Arduino ESP8266 3.1.2 required'
    source=raw.decode('utf-8')
    needle='#include <StreamDev.h>'
    assert source.count(needle)==1
    source=source.replace(needle,needle+'\n#include <new>')
    old='    _client = new ClientContext(pcb, nullptr, nullptr);\n    _client->ref();'
    new='''    // xCodeOn: tcp_new has not installed application callbacks yet.
    _client = new (std::nothrow) ClientContext(pcb, nullptr, nullptr);
    if (!_client) {
        tcp_abort(pcb);
        return 0;
    }
    _client->ref();'''
    assert source.count(old)==1
    return source.replace(old,new).encode('utf-8')
PATCHES={'ESP8266WiFiScan.cpp':patch_scan,'WiFiClientSecureBearSSL.cpp':patch_tls,'WiFiClient.cpp':patch_tcp}
def setup():
    from SCons.Script import DefaultEnvironment
    env=DefaultEnvironment()
    sdk=Path(env.PioPlatform().get_package_dir('framework-arduinoespressif8266'))
    root=sdk/'libraries/ESP8266WiFi/src'
    build=Path(env.subst('$BUILD_DIR'))/'xcodeon-sdk-patch'
    build.mkdir(parents=True,exist_ok=True)
    expected_nodes={}
    for name,transform in PATCHES.items():
        source=root/name;target=build/name
        data=transform(source.read_bytes())
        if not target.exists() or target.read_bytes()!=data:target.write_bytes(data)
        expected_nodes[source.resolve()]=target.resolve()
    seen=set()
    def replace(scan_env,node):
        actual=Path(node.srcnode().get_abspath()).resolve()
        name=actual.name
        if name not in PATCHES:return node
        if actual not in expected_nodes:
            raise RuntimeError('Unexpected alternate SDK implementation: '+str(actual))
        seen.add(name)
        print('[xCodeOn] Replacing pinned SDK translation unit: '+name)
        return scan_env.File(str(expected_nodes[actual]))
    env.AddBuildMiddleware(replace, '*ESP8266WiFiScan.cpp')
    env.AddBuildMiddleware(replace, '*WiFiClientSecureBearSSL.cpp')
    env.AddBuildMiddleware(replace, '*WiFiClient.cpp')
    def assert_replaced(target,source,env):
        if seen!=set(PATCHES):raise RuntimeError('Pinned SDK replacement did not run: '+str(seen))
    env.AddPreAction('$BUILD_DIR/${PROGNAME}.elf',assert_replaced)
    print('[xCodeOn] Verified all SDK source SHA; generated isolated patched sources')
# Standalone transform remains usable even on a developer machine with SCons installed.
import sys
if '--standalone' in sys.argv:
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument('--standalone',action='store_true',required=True)
    parser.add_argument('source',type=Path);parser.add_argument('target',type=Path);a=parser.parse_args()
    a.target.write_bytes(PATCHES[a.source.name](a.source.read_bytes()))
else:
    setup()
