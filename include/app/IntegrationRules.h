// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/Integrations.h"
#include <stddef.h>
namespace IntegrationRules {
struct State {
  IntegrationView view{};
  uint32_t notificationUntil=0,metricUntil=0;
};
struct Broker {
  char host[16]{},topic[49]{"xcodeon/cube"},username[33]{};
  uint16_t port=1883;
  bool enabled=false;
};
bool localIPv4(const char* host,uint32_t& result);
bool broker(JsonObjectConst req,const Broker& old,Broker& next,String& password,bool& passwordUpdate);
bool command(JsonObjectConst req,State& state,uint32_t now);
void expire(State& state,uint32_t now);
uint32_t remaining(uint32_t expiry,uint32_t now);
void stateJson(const State& state,JsonObject out,uint32_t now);
}
