// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Settings.h"
namespace SettingsBackup {
bool snapshot(const Settings&,JsonObject out);
bool restore(JsonObjectConst backup,Settings& candidate,String& error);
}
