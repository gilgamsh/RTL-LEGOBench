#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "ssr_fdf_params.h"
namespace cbb_sc::ssr_fdf {
using U=uint64_t;
// ponytail: retains oracle history between resets; use bounded streaming history for very long simulations.
struct Arch {
int t=0,buffer=0;
std::vector<int> samples{};
U step(U x,U z,bool reset=false) { if(reset){samples.clear();t=buffer=0;samples.clear();return 0;}++t;samples.resize(t+1,0);if(t>=3){int v;if(t%2){v=x&15;buffer=(x>>4)&15;if(buffer&8)buffer-=16;}else v=buffer;if(v&8&&v>=0)v-=16;samples[t]=v;}int value=(t>=2?samples[t-2]:0)+2*(t>=3?samples[t-3]:0);return 64|(U(t%2)<<7)|(U(t>=4)<<8)|(U(std::clamp(value,-128,127)&255)<<9); }
};
}
