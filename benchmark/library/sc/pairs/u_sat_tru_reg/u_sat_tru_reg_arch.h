#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "u_sat_tru_reg_params.h"
namespace cbb_sc::u_sat_tru_reg {
using U=uint64_t;
struct Arch {
U data=0;
U step(U x,U z,bool reset=false) { U q=(x&511)/2;U val=std::min<U>(q,127)|(U(q>127)<<7);if(reset)return data=0;if(z&1){data=val&127;return val;}return data; }
};
}
