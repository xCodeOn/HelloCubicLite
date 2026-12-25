#pragma once
struct FakeFS{bool mounted=true,failMount=false;int mounts=0,unmounts=0;void end(){mounted=false;unmounts++;}bool begin(){mounts++;mounted=!failMount;return mounted;}};inline FakeFS LittleFS;
