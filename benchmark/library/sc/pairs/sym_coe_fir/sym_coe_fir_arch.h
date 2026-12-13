#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "sym_coe_fir_params.h"
namespace cbb_sc::sym_coe_fir {
using U=uint64_t;
// ponytail: retains oracle history between resets; use bounded streaming history for very long simulations.
struct Arch {
std::vector<int> h{};
int n=0;
U step(U x,U z,bool reset=false) { if(reset){h.clear();n=0;return 0;}int v=x&15;if(v&8)v-=16;h.push_back(v);++n;auto get=[&](int j){return j<0?0:h[j];};int total=get(n-3)+2*get(n-4)+get(n-5);return (std::clamp(total,-128,127)&255)|(U(n>=3)<<8); }
};
}
