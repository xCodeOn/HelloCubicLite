// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace LocalAccess {
// This is LAN/CSRF isolation, not identity authentication: every client on the
// trusted subnet may control the device. Never expose the local HTTP port publicly.
inline bool privateAddress(uint32_t ip){
    // RFC1918 private LAN, IPv4 link-local, or RFC6598 shared address space.
    return (ip&0xff000000u)==0x0a000000u||(ip&0xfff00000u)==0xac100000u||
           (ip&0xffff0000u)==0xc0a80000u||(ip&0xffff0000u)==0xa9fe0000u||
           (ip&0xffc00000u)==0x64400000u;
}
inline bool localPeer(uint32_t ip,uint32_t remote,uint32_t mask){
    const uint32_t inverse=~mask;
    // Reject invalid /0, /31, /32 and non-contiguous subnet masks.
    if(!ip||!remote||!mask||inverse<3||(inverse&(inverse+1))!=0||ip==remote)return false;
    // Reject multicast/loopback/unspecified network, broadcast and network addresses.
    if(!privateAddress(ip)||!privateAddress(remote))return false;
    if((ip&mask)!=(remote&mask))return false;
    const uint32_t ih=ip&inverse,rh=remote&inverse;
    return ih&&ih!=inverse&&rh&&rh!=inverse;
}
inline bool sameHost(uint32_t ip,const char* host,const char* origin){
    if(!host||!*host)return false;
    char numeric[16],withPort[20],url[24],urlPort[28];
    snprintf(numeric,sizeof numeric,"%u.%u.%u.%u",unsigned(ip>>24),unsigned((ip>>16)&255),unsigned((ip>>8)&255),unsigned(ip&255));
    snprintf(withPort,sizeof withPort,"%s:80",numeric);
    if(strcmp(host,numeric)&&strcmp(host,withPort))return false;
    if(origin){
        snprintf(url,sizeof url,"http://%s",numeric);snprintf(urlPort,sizeof urlPort,"http://%s",withPort);
        if(strcmp(origin,url)&&strcmp(origin,urlPort))return false;
    }
    return true;
}
enum class Decision : uint8_t { allowed, method, subnet, host, origin, site, marker };
inline Decision requestDecision(uint32_t ip,uint32_t remote,uint32_t mask,const char* host,const char* origin,const char* fetchSite,bool read,bool mutation,const char* localHeader){
    // No CORS grant or OPTIONS. Numeric Host, socket/subnet and browser
    // metadata are checked independently of optional identity authentication.
    if((!read&&!mutation)||(read&&mutation))return Decision::method;
    if(!localPeer(ip,remote,mask))return Decision::subnet;
    if(!sameHost(ip,host,nullptr))return Decision::host;
    if(fetchSite&&strcmp(fetchSite,"same-origin")&&strcmp(fetchSite,"none"))return Decision::site;
    const bool marker=localHeader&&!strcmp(localHeader,"local");
    if(mutation&&!marker)return Decision::marker;
    if(origin&&!strcmp(origin,"null")){
        // Some user agents (including privacy-sensitive browsers) serialize Origin
        // as null for same-origin non-CORS POST under no-referrer. Treat only
        // literal null with the non-safelisted write marker as compatible, not
        // any explicit foreign origin. Cross-site Fetch-Site is denied above;
        // 'none' is not a same-origin scripted request. Older Safari may omit
        // Fetch-Site entirely. A hostile origin cannot supply the custom header
        // using a simple form/no-cors request; preflight remains denied.
        if(!mutation||!marker||(fetchSite&&strcmp(fetchSite,"same-origin")))return Decision::origin;
    }else if(!sameHost(ip,host,origin))return Decision::origin;
    return Decision::allowed;
}
inline bool requestAllowed(uint32_t ip,uint32_t remote,uint32_t mask,const char* host,const char* origin,const char* fetchSite,bool read,bool mutation,const char* localHeader){
    return requestDecision(ip,remote,mask,host,origin,fetchSite,read,mutation,localHeader)==Decision::allowed;
}
}
