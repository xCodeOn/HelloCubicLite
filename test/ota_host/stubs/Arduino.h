#pragma once
#include <string>
#include <cstdint>
#include <cstddef>
using String=std::string;
struct FakeESP {uint32_t getFlashChipRealSize()const{return size;}uint32_t getFlashChipSize()const{return size;}uint32_t size=0x400000;};inline FakeESP ESP;
