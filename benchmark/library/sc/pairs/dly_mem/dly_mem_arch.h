#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "dly_mem_params.h"
namespace cbb_sc::dly_mem {
using U=uint64_t;
struct Arch {
std::vector<U> h{};
U n=0,last=0;
U step(U x,U z,bool reset=false) { if(reset){h.clear();n=0;return last=0;}if(z&1){h.push_back(x&255);++n;if(n>=3)last=h[n-3];}return last; }
};
}
