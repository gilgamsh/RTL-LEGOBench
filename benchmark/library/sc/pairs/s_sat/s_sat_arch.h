#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "s_sat_params.h"
namespace cbb_sc::s_sat {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { int v=(x&32)?int(x&63)-64:int(x&63);return std::clamp(v,-8,7)&15; }
};
}
