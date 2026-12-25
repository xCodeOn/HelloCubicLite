// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace OptionalAuthPolicy {
// User-defined local API secret: printable non-space ASCII, no CR/LF or hidden UTF-8 bytes.
inline bool validSecret(const char* secret,size_t n){
    if(!secret||n<12||n>64)return false;
    for(size_t i=0;i<n;++i){uint8_t c=secret[i];if(c<33||c>126)return false;}
    return true;
}
inline bool matches(const char* stored,size_t n,const char* authorization,size_t bytes){
    static constexpr char prefix[]="Bearer ";
    if(!validSecret(stored,n)||!authorization||bytes!=sizeof(prefix)-1+n)return false;
    uint8_t diff=0;
    for(size_t i=0;i<sizeof(prefix)-1;++i)diff|=uint8_t(authorization[i]^prefix[i]);
    for(size_t i=0;i<n;++i)diff|=uint8_t(authorization[i+sizeof(prefix)-1]^stored[i]);
    return diff==0;
}
}
