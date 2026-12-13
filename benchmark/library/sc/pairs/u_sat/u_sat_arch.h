#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "u_sat_params.h"
namespace cbb_sc::u_sat {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { return std::min<U>(x&63,15); }
};
}
