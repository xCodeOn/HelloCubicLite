// SPDX-License-Identifier: GPL-3.0-or-later
// Uses exact pinned TJpgDec C decoder and embedded-size workspace on host.
#include "tjpgd.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

struct TestImage {
    std::vector<uint8_t> bytes;
    size_t pos=0;
    int x=0,y=0,w=0,h=0;
    bool bounds=true;
    std::array<uint16_t,240*240> output{};
    std::array<uint8_t,240*240> coverage{};
};
static size_t readJpeg(JDEC* jd,uint8_t* d,size_t n){
    auto& a=*static_cast<TestImage*>(jd->device);
    n=std::min(n,a.bytes.size()-a.pos);
    if(d&&n)std::copy_n(a.bytes.begin()+a.pos,n,d);
    a.pos+=n;
    return n;
}
static int drawBlock(JDEC* jd,void* data,JRECT* r){
    auto& a=*static_cast<TestImage*>(jd->device);
    const int w=int(r->right)-r->left+1,h=int(r->bottom)-r->top+1;
    const int x=a.x+r->left,y=a.y+r->top;
    // Same centered viewport bounds and RGB565 callback contract used on hardware.
    if(w<=0||h<=0||x<a.x||y<a.y||x+w>a.x+a.w||y+h>a.y+a.h||x+w>240||y+h>240){
        a.bounds=false;return 0;
    }
    const auto* pixels=static_cast<uint16_t*>(data);
    for(int j=0;j<h;++j)for(int i=0;i<w;++i){
        const unsigned p=(y+j)*240+x+i;
        a.output[p]=pixels[j*w+i];
        ++a.coverage[p];
    }
    return 1;
}
static int passed=0,failed=0;
static void check(bool b,const std::string& msg){
    if(b)++passed;else{++failed;std::cerr<<"FAIL "<<msg<<"\n";}
}
static TestImage readFile(const char* root,const char* name){
    std::ifstream f(std::string(root)+"/"+name,std::ios::binary);
    TestImage a; a.bytes.assign(std::istreambuf_iterator<char>(f),{});return a;
}
static JRESULT decode(TestImage& a, bool expectDimensions=true){
    JDEC jd{};
    alignas(8) uint8_t workspace[TJPGD_WORKSPACE_SIZE]={0};
    JRESULT rc=jd_prepare(&jd, readJpeg, workspace,sizeof(workspace),&a);
    if(rc!=JDR_OK)return rc;
    if(expectDimensions&&(jd.width!=a.w||jd.height!=a.h))return JDR_FMT1;
    jd.swap=0;
    return jd_decomp(&jd,drawBlock,0);
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    constexpr uint16_t sentinel=0x5A5A;
    auto verify=[&](const char* name,int w,int h,int primary){
        auto a=readFile(argv[1],name);a.w=w;a.h=h;a.x=(240-w)/2;a.y=(240-h)/2;
        a.output.fill(sentinel);
        auto rc=decode(a);
        check(rc==JDR_OK,std::string(name)+" decode rc="+std::to_string(rc));
        check(a.bounds,std::string(name)+" all clipped MCU bounds valid");
        bool coverage=true, outside=true;
        for(int y=0;y<240;++y)for(int x=0;x<240;++x){
            const bool inside=x>=a.x&&x<a.x+w&&y>=a.y&&y<a.y+h;
            const size_t p=y*240+x;
            coverage &= a.coverage[p]==unsigned(inside);
            if(!inside)outside &= a.output[p]==sentinel;
        }
        check(coverage,std::string(name)+" all image pixels once-only");
        check(outside,std::string(name)+" outside untouched");
        if(primary>=0){
            const uint16_t v=a.output[(a.y+h/2)*240+a.x+w/2];
            const unsigned r=v>>11,g=(v>>5)&63,b=v&31;
            bool matched=primary==0?(r>=30&&g<=2&&b<=1):
                         primary==1?(r<=1&&g>=62&&b<=1):
                         primary==2?(r<=1&&g<=2&&b>=30):
                         (r>=15&&r<=17&&g>=31&&g<=33&&b>=15&&b<=17);
            check(matched,std::string(name)+" native RGB565 color");
        }
    };
    verify("rgb.jpg",240,240,-1);
    verify("gray.jpg",17,19,3);
    verify("red444.jpg",17,19,0);
    verify("green422.jpg",239,237,1);
    verify("blue420.jpg",240,1,2);
    auto progressive=readFile(argv[1],"progressive.jpg");
    progressive.w=40;progressive.h=40;
    check(decode(progressive)!=JDR_OK,"unsupported progressive mode rejected");
    auto truncated=readFile(argv[1],"rgb.jpg");truncated.w=240;truncated.h=240;
    truncated.bytes.resize(truncated.bytes.size()/2);check(decode(truncated)!=JDR_OK,"truncated entropy rejected");
    std::cout<<passed<<" PASS / "<<failed<<" FAIL\n";
    return failed?1:0;
}
