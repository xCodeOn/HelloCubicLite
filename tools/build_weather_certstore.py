#!/usr/bin/env python3
"""Build a deterministic BearSSL ar certificate store from the pinned public PEMs."""
import re, ssl, hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
pem=(root/"include/app/WeatherRoots.h").read_text()
certs=re.findall(r"-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----",pem,re.S)
assert len(certs)==12
data=bytearray(b"!<arch>\n")
for i,cert in enumerate(certs):
    der=ssl.PEM_cert_to_DER_cert(cert)
    fields=f"ca{i:02}.der/".ljust(16)+str(0).ljust(12)+str(0).ljust(6)+str(0).ljust(6)+"100644".ljust(8)+str(len(der)).ljust(10)+"`\n"
    assert len(fields)==60
    data.extend(fields.encode("ascii"));data.extend(der)
    if len(der)%2:data.append(10)
(root/"data/certs.ar").write_bytes(data)
digest=hashlib.sha256(data).digest()
(root/"include/app/WeatherCertDigest.h").write_text(
    "// Automatically generated; public CA archive identity.\n#pragma once\n#include <Arduino.h>\n"
    +f"constexpr size_t WEATHER_CERT_BYTES={len(data)};\n"
    +"static const uint8_t WEATHER_CERT_SHA256[] PROGMEM={"+",".join(f"0x{x:02x}" for x in digest)+"};\n")
print(len(certs),len(data),digest.hex())
