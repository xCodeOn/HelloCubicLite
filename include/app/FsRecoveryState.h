// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace SafeOta { namespace FsRecoveryState {
// Stored in EEPROM outside the raw LittleFS region. Set before the first write,
// clear only after a fully validated image is written and successfully mounted.
// A failed persistence operation must never permit a fresh raw filesystem write.
bool markPending();
bool clearPending();
}}
