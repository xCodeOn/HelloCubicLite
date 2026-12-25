// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/OptionalAuth.h"
#include <utility>
#include "app/OptionalAuthPolicy.h"
#include "config/ConfigManager.h"
extern ConfigManager configManager;
namespace {
bool protectionEnabled=false;
String secret;
}
void OptionalAuth::begin(){
    if(!configManager.secure.ready()){protectionEnabled=true;secret="";return;}
    protectionEnabled=configManager.secure.get("auth_enabled","")=="1";
    secret=protectionEnabled?configManager.secure.get("auth_secret",""):String();
    // If the persisted switch is on but secret is corrupt, fail closed until
    // explicit physical recovery reset. Never enable automatically from RC1.
}
bool OptionalAuth::enabled(){return protectionEnabled;}
bool OptionalAuth::permits(ESP8266WebServer& srv){
    if(!protectionEnabled)return true;
    const String& header=srv.header("Authorization");
    return OptionalAuthPolicy::matches(secret.c_str(),secret.length(),header.c_str(),header.length());
}
bool OptionalAuth::configure(bool enable,const String& token){
    String next;
    if(enable){
        next=token.isEmpty()&&protectionEnabled?secret:token;
        if(!OptionalAuthPolicy::validSecret(next.c_str(),next.length()))return false;
    }
    if(!configManager.secure.putOptionalAuth(enable,next.c_str()))return false;
    protectionEnabled=enable;secret=std::move(next);
    return true;
}
