// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/SettingsWrite.h"
#include <new>
#include <utility>
namespace SettingsWrite {
Result prepare(const String& body,const Settings& current,Candidate& candidate,String& error){
    candidate.reset();
    if(body.length()>4096)return Result::invalid;
    JsonDocument request;auto parse=deserializeJson(request,body);
    if(parse==DeserializationError::NoMemory||request.overflowed())return Result::lowMemory;
    if(parse||!request.is<JsonObject>())return Result::invalid;
    candidate.reset(new(std::nothrow) Settings(current));
    if(!candidate||!candidate->textMatches(current)){candidate.reset();return Result::lowMemory;}
    if(!candidate->apply(request.as<JsonObjectConst>(),error)){candidate.reset();return Result::invalid;}
    return Result::ok;
}
Result commit(Candidate& candidate,Settings& current,bool memoryReady,bool (*validMedia)(const String&),String& error){
    if(!candidate)return Result::invalid;
    if(!memoryReady){candidate.reset();return Result::lowMemory;}
    if(candidate->weatherMedia!=current.weatherMedia&&(!validMedia||!validMedia(candidate->weatherMedia))){
        candidate.reset();error="GIF погоды должен быть не больше 80×80";return Result::invalid;
    }
    if(!candidate->save()){candidate.reset();return Result::storage;}
    current=std::move(*candidate);candidate.reset();return Result::ok;
}
}
