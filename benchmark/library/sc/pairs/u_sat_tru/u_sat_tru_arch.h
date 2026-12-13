#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "u_sat_tru_params.h"
namespace cbb_sc::u_sat_tru {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { U q=(x&511)/2;return std::min<U>(q,127)|(U(q>127)<<7); }
};
}
