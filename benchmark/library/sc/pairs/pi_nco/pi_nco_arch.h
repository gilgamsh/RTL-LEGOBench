#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "pi_nco_params.h"
namespace cbb_sc::pi_nco {
using U=uint64_t;
struct Arch {
int total=0,pending=0,prop=0;
U frequency=0,phase=0;
bool valid=false;
U step(U x,U z,bool reset=false) { int v=int(x&255),ini=int((z>>8)&255);if(v&128)v-=256;if(ini&128)ini-=256;if(reset){total=pending=prop=0;valid=false;phase=frequency=0;}else if(z&1){phase=(phase+frequency)%256;int requested=int((x>>8)&511)+prop+total;frequency=std::clamp(requested,0,511);if(z&4)total=ini;else if(valid&&!(z&8))total=std::clamp(total+pending,-128,127);valid=z&2;if(valid)pending=v;prop=v;}return phase/4|(((phase+frequency)/256)<<6)|(U(total&255)<<8); }
};
}
