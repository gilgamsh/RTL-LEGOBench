#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "s_ema_params.h"
namespace cbb_sc::s_ema {
using U=uint64_t;
struct Arch {
int q=0;
U step(U x,U z,bool reset=false) { int v=(x&128)?int(x&255)-256:int(x&255);int ini=((z>>8)&128)?int((z>>8)&255)-256:int((z>>8)&255);if(reset)q=0;else if(z&1){if(z&4)q=ini*4;else if(z&2){int avg=q>=0?q/4:-((-q+3)/4);q+=v-avg;}}q&=2047;if(q&1024)q-=2048;int avg=q>=0?q/4:-((-q+3)/4);return avg&255; }
};
}
