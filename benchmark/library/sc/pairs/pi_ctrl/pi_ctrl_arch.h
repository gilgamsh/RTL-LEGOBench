#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "pi_ctrl_params.h"
namespace cbb_sc::pi_ctrl {
using U=uint64_t;
struct Arch {
int total=0,pending=0,prop=0;
bool valid=false;
U step(U x,U z,bool reset=false) { int v=int(x&255),ini=int((z>>8)&255);if(v&128)v-=256;if(ini&128)ini-=256;if(reset){total=pending=prop=0;valid=false;}else if(z&1){if(z&4)total=ini;else if(valid&&!(z&8))total=std::clamp(total+pending,-128,127);valid=z&2;if(valid)pending=v;prop=v;}return ((prop+total)&511)|(U(valid)<<9)|(U(total&255)<<10); }
};
}
