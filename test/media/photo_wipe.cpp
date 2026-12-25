// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/PhotoWipe.h"
#include <iostream>
static int p=0,f=0;
void check(bool b,const char* name){if(b)++p;else{++f;std::cerr<<"FAIL "<<name<<"\n";}}
int main(){
 PhotoWipe w;
 w.begin(false,20,30,200,180);
 check(!w.active&&!w.enterRow(30),"cut bypass");
 w.begin(true,20,30,200,180);
 check(w.active&&w.enterRow(30)&&!w.enterRow(30),"first MCU row once");
 check(w.left==20&&w.top==30&&w.width==200&&w.height==180,"centered geometry");
 check(!w.enterRow(29)&&!w.enterRow(210),"out-of-image rows rejected");
 unsigned rows=1;
 for(unsigned row=31;row<210;++row){
    check(w.enterRow(row)&&!w.enterRow(row)&&!w.enterRow(row-1),"monotonic row margins once");
    ++rows;
 }
 check(rows==180,"all image rows reached");
 w.end();check(!w.active&&!w.enterRow(80),"completion");
 w.begin(true,0,0,0,240);check(!w.active,"invalid geometry disables");
 std::cout<<p<<" PASS / "<<f<<" FAIL\n";return f?1:0;
}
