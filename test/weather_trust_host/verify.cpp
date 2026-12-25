#include "app/WeatherTrustData.h"
#include "app/WeatherTrust.h"
#include <bearssl.h>
#include <openssl/sha.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>
#include <string>
void add(void* state,const void* bytes,size_t size){SHA256_Update(static_cast<SHA256_CTX*>(state),bytes,size);}
void check(bool pass,const char* what,unsigned i){if(!pass){printf("FAIL CA%02u %s\n",i,what);exit(1);}}
int main(){
 std::ifstream input("data/certs.ar",std::ios::binary);
 std::vector<uint8_t> archive{std::istreambuf_iterator<char>(input),{}};
 check(archive.size()>8&&!memcmp(archive.data(),"!<arch>\n",8),"ar format",0);
 size_t pos=8;unsigned i=0;WeatherTrust store;br_x509_minimal_context minimal{};store.installCertStore(&minimal);
 while(pos<archive.size()){
  check(i<WeatherTrustData::count&&pos+60<=archive.size(),"record bounds",i);
  std::string len(reinterpret_cast<const char*>(archive.data()+pos+48),10);
  size_t n=std::stoul(len);pos+=60;check(pos+n<=archive.size(),"DER bounds",i);
  br_x509_decoder_context ctx{};SHA256_CTX sha{};SHA256_Init(&sha);
  br_x509_decoder_init(&ctx,add,&sha,nullptr,nullptr);br_x509_decoder_push(&ctx,archive.data()+pos,n);
  uint8_t hash[32];SHA256_Final(hash,&sha);
  auto row=WeatherTrustData::entries[i];auto* key=br_x509_decoder_get_pkey(&ctx);
  check(key&&br_x509_decoder_isCA(&ctx),"CA public key",i);
  check(!memcmp(hash,row.hash,32),"exact BearSSL DN hash",i);
  const auto* raw=WeatherTrustData::keys+row.offset;
  if(row.curve){check(key->key_type==BR_KEYTYPE_EC&&key->key.ec.curve==row.curve&&key->key.ec.qlen==row.keyLen&&!memcmp(raw,key->key.ec.q,row.keyLen),"exact EC key",i);}
  else{check(key->key_type==BR_KEYTYPE_RSA&&key->key.rsa.nlen==row.keyLen&&key->key.rsa.elen==row.secondLen&&!memcmp(raw,key->key.rsa.n,row.keyLen)&&!memcmp(raw+row.keyLen,key->key.rsa.e,row.secondLen),"exact RSA key",i);}
  auto* ta=minimal.trust_anchor_dynamic(minimal.trust_anchor_dynamic_ctx,hash,32);
  check(ta&&ta->dn.len==32&&!memcmp(ta->dn.data,hash,32)&&ta->flags==BR_X509_TA_CA,"runtime chosen anchor hash and CA flag",i);
  if(row.curve){check(ta->pkey.key_type==BR_KEYTYPE_EC&&ta->pkey.key.ec.curve==row.curve&&ta->pkey.key.ec.qlen==row.keyLen&&!memcmp(ta->pkey.key.ec.q,raw,row.keyLen),"runtime EC key copy",i);}
  else{check(ta->pkey.key_type==BR_KEYTYPE_RSA&&ta->pkey.key.rsa.nlen==row.keyLen&&ta->pkey.key.rsa.elen==row.secondLen&&!memcmp(ta->pkey.key.rsa.n,raw,row.keyLen)&&!memcmp(ta->pkey.key.rsa.e,raw+row.keyLen,row.secondLen),"runtime RSA key copy",i);}
  minimal.trust_anchor_dynamic_free(minimal.trust_anchor_dynamic_ctx,ta);
  printf("PASS CA%02u original SDK decoder DN SHA256 + key + CA flag + actual trust callback\n",i++);
  pos+=n;pos+=(pos&1);
 }
 check(i==WeatherTrustData::count&&i==12,"exact anchor count",i);
 uint8_t alien[32]{};check(!minimal.trust_anchor_dynamic(minimal.trust_anchor_dynamic_ctx,alien,32),"unknown CA denied",i++);
 printf("PASS unknown CA denied\n");check(!minimal.trust_anchor_dynamic(minimal.trust_anchor_dynamic_ctx,alien,31),"malformed hash denied",i++);
 printf("PASS malformed hash denied\n");
 printf("%u PASS / 0 FAIL\n",i);
}
