#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "crc_calc_params.h"
namespace cbb_sc::crc_calc {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { U crc=(z&65535)^(x&255);for(int i=0;i<8;i++)crc=(crc>>1)^((crc&1)?0x8408:0);return crc; }
};
}
