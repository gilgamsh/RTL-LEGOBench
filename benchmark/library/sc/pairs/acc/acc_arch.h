#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "acc_params.h"
namespace cbb_sc::acc {
using U=uint64_t;
struct Arch {
int q=0;
U step(U x,U z,bool reset=false) { int v=int(x&255),ini=int((z>>8)&255);if(v&128)v-=256;if(ini&128)ini-=256;if(reset)q=0;else if(z&1){if(z&4)q=ini;else if((z&2)&&!(z&8))q=std::clamp(q+v,-128,127);}return (q&255)*257; }
};
}
