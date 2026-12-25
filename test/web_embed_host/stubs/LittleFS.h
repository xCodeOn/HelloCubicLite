#pragma once
// Deliberately exposes no open()/exists()/serveStatic API. Normal panel routes
// compiled against this stub cannot read a stale filesystem asset.
struct FakeFS{bool begin(){return true;}};inline FakeFS LittleFS;
