// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
namespace BootRecovery {
// ESP8266 SDK reset reasons: 0 power, 1 HW WDT, 2 exception, 3 SW WDT,
// 4 deliberate software restart, 5 deep sleep wake, 6 external reset pin.
// Unknown reasons are conservative; normal power/reset cannot cause rescue.
inline bool isCrash(uint32_t reason){return reason!=0&&reason!=4&&reason!=5&&reason!=6;}
inline uint32_t next(uint32_t previous,bool crash){return crash?(previous<UINT32_MAX?previous+1:previous):0;}
}
