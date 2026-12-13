#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "gray2bin_params.h"
namespace cbb_sc::gray2bin {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { U b=0;for(;x;x>>=1)b^=x;return b&255; }
};
}
