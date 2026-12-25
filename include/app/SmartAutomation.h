// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Settings.h"
namespace SmartAutomation {
constexpr uint8_t maxRules=4,maxAlarms=3;
struct Rule { uint8_t days=127,theme=0,brightness=80;uint16_t minute=0;bool enabled=true;};
struct Alarm { uint8_t days=127;uint16_t minute=0;bool enabled=true;char label[33]={}; };
struct Config { Rule rules[maxRules];Alarm alarms[maxAlarms];uint8_t ruleCount=0,alarmCount=0; };
struct Applied { bool changed=false; uint8_t theme=0,brightness=0; const char* alertLabel=nullptr; };
bool parse(JsonObjectConst request,Config& out,String& error);
void json(const Config& config,JsonObject out);
bool load();
bool save(const Config& config);
const Config& config();
void assign(const Config&);
Applied tick(const struct tm& local,bool synced);
}
