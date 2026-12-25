#pragma once
#include "Arduino.h"
struct FakeWiFi{uint8_t* macAddress(uint8_t* out){uint8_t mac[6]={0xAA,0xBB,0xCC,0x01,0x02,0x03};memcpy(out,mac,6);return out;}};
extern FakeWiFi WiFi;
