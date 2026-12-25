// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaValidation.h"
#include <fstream>
#include <vector>
#include <iterator>
#include <string>
#include <iostream>
using namespace MediaValidation;
struct Reader{
    std::vector<uint8_t> v;size_t p=0;
    size_t size()const{return v.size();}
    size_t position()const{return p;}
    bool seek(size_t at){if(at>v.size())return false;p=at;return true;}
    bool skip(size_t n){return n<=v.size()-p&&seek(p+n);}
    int byte(){return p<v.size()?v[p++]:-1;}
};
int main(int argc,char** argv){
    if(argc!=2)return 2;
    int passed=0,failed=0;
    for(const char* name:{"fit.jpg","fill.jpg","normalized.gif","weather.gif","small.gif"}){
        std::ifstream f(std::string(argv[1])+"/"+name,std::ios::binary);
        Reader reader{std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{})};
        const auto kind=filenameKind(name);
        ImageInfo info;
        const unsigned expected=std::string(name)=="weather.gif"?80u:240u;
        if(parse(reader,kind,info))++passed;else{++failed;std::cerr<<"FAIL exact firmware parser "<<name<<"\n";}
        if(info.width==expected&&info.height==expected&&info.kind==kind)++passed;else{++failed;std::cerr<<"FAIL exact dimensions/type "<<name<<"\n";}
    }
    std::cout<<passed<<" PASS / "<<failed<<" FAIL (exact firmware validation of actual browser outputs)\n";
    return failed?1:0;
}
