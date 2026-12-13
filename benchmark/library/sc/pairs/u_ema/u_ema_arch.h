#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "u_ema_params.h"
namespace cbb_sc::u_ema {
using U=uint64_t;
struct Arch {
int q=0;
U step(U x,U z,bool reset=false) { int v=x&255,ini=(z>>8)&255;if(reset)q=0;else if(z&1){if(z&4)q=ini*4;else if(z&2){int avg=(q>>2)&255;q+=v-avg;}}q&=2047;int avg=(q>>2)&255;return avg&255; }
};
}
