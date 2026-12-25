// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <ArduinoJson.h>
#include "app/WidgetLayout.h"
namespace WidgetLayoutJson {
enum class Result:uint8_t {ok,slots,title,rects};
Result apply(JsonObjectConst object,WidgetLayout& layout);
void write(const WidgetLayout& layout,JsonObject out);
}
