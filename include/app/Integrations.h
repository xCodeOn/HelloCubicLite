// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <Arduino.h>
#include <ArduinoJson.h>

struct IntegrationView {
  char notification[97]{};
  char metricLabel[25]{},metricValue[25]{},eventTitle[49]{};
  uint32_t eventAt=0;
  uint32_t generation=0;
};
class Integrations {
public:
  static void begin();
  static void update(uint32_t now,bool networkReady);
  static bool apply(JsonObjectConst req,uint32_t now,String& err);
  static void json(JsonObject out,uint32_t now);
  static const IntegrationView& view(uint32_t now);
  static uint32_t generation();
};
