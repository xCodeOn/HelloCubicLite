#pragma once
#include <cstddef>
#include <cstdint>
#include "Arduino.h"
#define BR_X509_TA_CA 1
#define BR_KEYTYPE_RSA 1
#define BR_KEYTYPE_EC 2
struct br_x509_trust_anchor {struct{uint8_t* data;size_t len;}dn;unsigned flags;struct{uint8_t key_type;union{struct{uint8_t *n;size_t nlen;uint8_t *e;size_t elen;}rsa;struct{int curve;uint8_t *q;size_t qlen;}ec;}key;}pkey;};
struct br_x509_minimal_context {void* ptr=nullptr;const br_x509_trust_anchor* (*find)(void*,void*,size_t)=nullptr;void(*release)(void*,const br_x509_trust_anchor*)=nullptr;};
inline void br_x509_minimal_set_dynamic(br_x509_minimal_context* c,void* p,decltype(c->find) f,decltype(c->release) r){c->ptr=p;c->find=f;c->release=r;}
namespace BearSSL{class CertStoreBase{public:virtual ~CertStoreBase()=default;virtual void installCertStore(br_x509_minimal_context*)=0;};}
