#include "display/MediaSettingsCommit.h"
#include <iostream>
#include <string>
struct FakeSettings {
    std::string weatherMedia,persisted;
    bool fault=false;
    unsigned writes=0;
    bool save(){++writes;if(fault)return false;persisted=weatherMedia;return true;}
};
int main(){
    unsigned passed=0;
    for(unsigned i=0;i<1000;++i){
        FakeSettings s{"Ёжик + 1.gif","Ёжик + 1.gif",bool(i%2)};
        bool ok=MediaSettingsCommit::clearWeather(s);
        if(ok==s.fault||s.weatherMedia!=s.persisted||s.writes!=1||
           (ok?!s.persisted.empty():s.persisted!="Ёжик + 1.gif")) return 1;
        ++passed;
    }
    std::cout<<passed<<" PASS / 0 FAIL (production media settings rollback, injected persistence failure)\n";
}
