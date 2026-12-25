// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <string.h>

namespace EmbeddedWeb {
namespace detail {
inline bool space(char c){return c==' '||c=='\t';}
inline char lower(char c){return c>='A'&&c<='Z'?char(c-'A'+'a'):c;}
inline bool eq(const char* b,const char* e,const char* lit){
    const size_t n=size_t(e-b);if(n!=strlen(lit))return false;
    for(size_t i=0;i<n;++i)if(lower(b[i])!=lower(lit[i]))return false;
    return true;
}
inline void trim(const char*& b,const char*& e){while(b<e&&space(*b))++b;while(b<e&&space(e[-1]))--e;}
// RFC qvalue: 0 or 1, optional decimal and at most 3 decimal digits.
inline bool quality(const char* b,const char* e,int& result){
    trim(b,e);if(b==e||(*b!='0'&&*b!='1'))return false;
    const bool one=*b=='1';result=one?1000:0;++b;if(b==e)return true;
    if(*b++!='.'||e-b>3)return false;
    int place=100;while(b<e){if(*b<'0'||*b>'9'||(one&&*b!='0'))return false; if(!one)result+=(*b-'0')*place;place/=10;++b;}
    return true;
}
inline int weight(const char* semi,const char* end){
    if(semi==end)return 1000;
    const char* b=semi+1;while(b<end&&space(*b))++b;
    if(b==end||lower(*b++)!='q')return 0;
    while(b<end&&space(*b))++b;
    if(b==end||*b++!='=')return 0;
    int q=0;return quality(b,end,q)?q:0;
}
}
// Embedded responses have gzip coding only. Require an explicit acceptable
// gzip (or wildcard) entry; absent/empty, identity-only or malformed input gets
// an understandable 406, never silently falls back to stale LittleFS assets.
// This also handles explicit gzip;q=0 overriding wildcard and case-insensitivity.
inline bool acceptsGzip(const char* header){
    if(!header||!*header)return false;
    int gzipQuality=-1,wildcardQuality=-1;
    const char* b=header;
    while(*b){
        const char* end=b;while(*end&&*end!=',')++end;
        const char* semi=b;while(semi<end&&*semi!=';')++semi;
        const char* name=b;const char* nameEnd=semi;detail::trim(name,nameEnd);
        const int q=detail::weight(semi,end);
        // If a coding appears repeatedly with inconsistent qualities, prefer
        // the conservative lower weight (do not contradict a q=0 exclusion).
        if(detail::eq(name,nameEnd,"gzip")||detail::eq(name,nameEnd,"x-gzip")){
            if(gzipQuality<0||q<gzipQuality)gzipQuality=q;
        }else if(detail::eq(name,nameEnd,"*")){
            if(wildcardQuality<0||q<wildcardQuality)wildcardQuality=q;
        }
        b=end;if(*b==',')++b;
    }
    return (gzipQuality>=0?gzipQuality:wildcardQuality)>0;
}
}
