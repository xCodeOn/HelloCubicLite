// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Settings.h"
namespace AppearanceProfiles {
constexpr uint8_t count=4;
constexpr size_t maxBytes=2048;
bool validSlot(uint8_t slot);
bool validName(JsonVariantConst name);
enum class Action { invalid, save, apply, remove };
Action parseRequest(JsonObjectConst request,uint8_t& slot);
bool snapshot(const Settings& settings,JsonObject out);
bool decode(JsonObjectConst profile,Settings& candidate,String& name,String& error);
enum class Result { ok, missing, invalid, storage };
Result read(uint8_t slot,Settings& candidate,String& name,String& error);
Result save(uint8_t slot,const String& name,const Settings& settings);
Result remove(uint8_t slot);
}
