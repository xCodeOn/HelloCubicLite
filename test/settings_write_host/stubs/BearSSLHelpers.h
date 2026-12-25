#pragma once
#include <openssl/sha.h>
using br_sha256_context=SHA256_CTX;
inline void br_sha256_init(br_sha256_context* c){SHA256_Init(c);}
inline void br_sha256_update(br_sha256_context* c,const void* bytes,size_t n){SHA256_Update(c,bytes,n);}
inline void br_sha256_out(br_sha256_context* c,void* out){SHA256_CTX copy=*c;SHA256_Final(static_cast<unsigned char*>(out),&copy);}
