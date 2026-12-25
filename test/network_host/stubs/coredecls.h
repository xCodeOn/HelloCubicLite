#pragma once
#include <functional>
extern std::function<void()> timeCallback;
inline void settimeofday_cb(std::function<void()> cb){timeCallback=cb;}
