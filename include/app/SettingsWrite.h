// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Settings.h"
#include <memory>
namespace SettingsWrite {
enum class Result:uint8_t {ok,invalid,lowMemory,storage};
using Candidate=std::unique_ptr<Settings>;
Result prepare(const String& body,const Settings& current,Candidate& candidate,String& error);
Result commit(Candidate& candidate,Settings& current,bool memoryReady,bool (*validMedia)(const String&),String& error);
}
