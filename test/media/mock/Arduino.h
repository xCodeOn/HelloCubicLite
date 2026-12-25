#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
using String=std::string;
extern uint32_t fakeMillis;
inline uint32_t millis(){return fakeMillis;}
inline void yield(){}
