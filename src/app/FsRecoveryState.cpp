// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/FsRecoveryState.h"
#include "config/ConfigManager.h"
extern ConfigManager configManager;
namespace SafeOta { namespace FsRecoveryState {
namespace {constexpr const char* Key="fs_update_pending";}
bool markPending(){
    // Repeated recovery after interruption retains the same flag, avoiding wear.
    if(configManager.secure.get(Key,"")=="1")return true;
    return configManager.secure.put(Key,"1");
}
bool clearPending(){
    return configManager.secure.remove(Key);
}
}}
