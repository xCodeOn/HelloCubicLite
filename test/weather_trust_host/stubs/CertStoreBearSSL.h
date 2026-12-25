#pragma once
#include <bearssl.h>
namespace BearSSL{class CertStoreBase{public:virtual ~CertStoreBase()=default;virtual void installCertStore(br_x509_minimal_context*)=0;};}
