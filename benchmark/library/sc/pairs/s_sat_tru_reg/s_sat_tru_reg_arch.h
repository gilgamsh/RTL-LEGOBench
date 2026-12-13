#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "s_sat_tru_reg_params.h"
namespace cbb_sc::s_sat_tru_reg {
using U=uint64_t;
struct Arch {
U data=0;
U step(U x,U z,bool reset=false) { int v=(x&256)?int(x&511)-512:int(x&511);int q=(v>=0?v/2:-((-v+1)/2));bool ov=q < -64 || q > 63;U val=(std::clamp(q,-64,63)&127)|(U(ov)<<7);if(reset)return data=0;if(z&1){data=val&127;return val;}return data; }
};
}
