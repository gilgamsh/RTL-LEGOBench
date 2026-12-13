#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "cic_intg_n_params.h"
namespace cbb_sc::cic_intg_n {
using U=uint64_t;
// ponytail: retains oracle history between resets; use bounded streaming history for very long simulations.
struct Arch {
std::vector<int> samples{};
int count=0;
U last=0;
U step(U x,U z,bool reset=false) { if(reset){samples.clear();count=0;return last=0;}if(z&1){samples.push_back((x&128)?int(x&255)-256:int(x&255));++count;long sum=0;for(int j=0;j<count;j++)sum+=samples[j]*(count-1-j);last=sum&4095;}return last; }
};
}
