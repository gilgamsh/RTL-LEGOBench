#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "cic_comb_n_params.h"
namespace cbb_sc::cic_comb_n {
using U=uint64_t;
// ponytail: retains oracle history between resets; use bounded streaming history for very long simulations.
struct Arch {
std::vector<U> h{};
U count=0,last=0;
U step(U x,U z,bool reset=false) { if(reset){h.clear();count=0;return last=0;}if(z&1){h.push_back(x&255);++count;auto at=[&](int j)->U{return j<0?0:h[j];};last=(at(count-2)-2*at(count-5)+at(count-8))&255;}return last; }
};
}
