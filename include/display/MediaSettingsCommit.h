// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <utility>
namespace MediaSettingsCommit {
// A media filesystem operation may already have committed independently of
// settings. Never claim the second commit succeeded or leave RAM diverged
// from the persisted assignment on an explicit settings write error.
// Move the existing String instead of allocating a copy of Settings.
template<class Settings> bool clearWeather(Settings& settings) {
    auto previous=std::move(settings.weatherMedia);
    settings.weatherMedia="";
    if(settings.save())return true;
    settings.weatherMedia=std::move(previous);
    return false;
}
}
