#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "cic_comb_params.h"
namespace cbb_sc::cic_comb {
using U=uint64_t;
struct Arch {
U samples[3]={},pos=0,q=0;
U step(U x,U z,bool reset=false) { if(reset){for(auto &v:samples)v=0;pos=q=0;}else if(z&1){q=(((x&255)-samples[pos])&255)>>2;samples[pos]=x&255;pos=(pos+1)%3;}return q; }
};
}
