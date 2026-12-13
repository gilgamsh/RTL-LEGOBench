#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "s_msum_params.h"
namespace cbb_sc::s_msum {
using U=uint64_t;
struct Arch {
std::vector<int> h{};
int count=0;
U last=0;
U step(U x,U z,bool reset=false) { if(reset){h.clear();count=0;return last=0;}if(z&1){int v=x&255;if(v&128)v-=256;h.push_back(v);++count;int sum=0;for(int j=std::max(0,count-4);j<count;j++)sum+=h[j];last=sum&2047;}return last; }
};
}
