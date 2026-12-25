#pragma once
#include <array>
#include <cstdint>
struct FakeEEPROM {
 std::array<uint8_t,2048> durable,working;
 bool failCommit=false;unsigned commits=0,begins=0;
 FakeEEPROM(){durable.fill(0xff);working=durable;}
 void begin(size_t){++begins;working=durable;}
 uint8_t read(int i){return working.at(i);}
 void write(int i,uint8_t v){working.at(i)=v;}
 bool commit(){++commits;if(failCommit)return false;durable=working;return true;}
};
extern FakeEEPROM EEPROM;
