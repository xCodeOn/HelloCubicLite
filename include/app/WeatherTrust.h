// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/WeatherTrustData.h"
#include <CertStoreBearSSL.h>
#include <cstring>
// Same trust anchors as pinned CA archive, predecoded on the build host.
// BearSSL requests SHA256(DER DN). Copy only its chosen anchor to aligned
// writable RAM for its RSA/EC verifier. No filesystem, DER decoder or
// dynamic allocation in the validation callback.
class WeatherTrust final : public BearSSL::CertStoreBase {
  br_x509_trust_anchor anchor{};
  uint8_t hash[32]{};
  uint8_t key[WeatherTrustData::maxKeyBytes]{};
  static const br_x509_trust_anchor* find(void* p,void* hashed,size_t n){
    if(!p||!hashed||n!=32)return nullptr;
    auto& self=*static_cast<WeatherTrust*>(p);
    for(unsigned i=0;i<WeatherTrustData::count;++i){
      WeatherTrustData::Entry row{};
      memcpy_P(&row,WeatherTrustData::entries+i,sizeof row);
      if(memcmp(row.hash,hashed,32))continue;
      unsigned total=unsigned(row.keyLen)+row.secondLen;
      if(!row.keyLen||total>sizeof self.key||unsigned(row.offset)+total>sizeof WeatherTrustData::keys)return nullptr;
      memcpy(self.hash,row.hash,32);
      memcpy_P(self.key,WeatherTrustData::keys+row.offset,total);
      self.anchor=br_x509_trust_anchor{};
      self.anchor.dn.data=self.hash;self.anchor.dn.len=32;self.anchor.flags=BR_X509_TA_CA;
      if(row.curve){
        if(row.secondLen)return nullptr;
        self.anchor.pkey.key_type=BR_KEYTYPE_EC;
        self.anchor.pkey.key.ec.curve=row.curve;self.anchor.pkey.key.ec.q=self.key;self.anchor.pkey.key.ec.qlen=row.keyLen;
      }else{
        if(!row.secondLen)return nullptr;
        self.anchor.pkey.key_type=BR_KEYTYPE_RSA;
        self.anchor.pkey.key.rsa.n=self.key;self.anchor.pkey.key.rsa.nlen=row.keyLen;
        self.anchor.pkey.key.rsa.e=self.key+row.keyLen;self.anchor.pkey.key.rsa.elen=row.secondLen;
      }
      return &self.anchor;
    }
    return nullptr;
  }
  static void release(void*,const br_x509_trust_anchor*){/* owned scratch; no allocation */}
public:
  void installCertStore(br_x509_minimal_context* ctx) override {br_x509_minimal_set_dynamic(ctx,this,find,release);}
};
