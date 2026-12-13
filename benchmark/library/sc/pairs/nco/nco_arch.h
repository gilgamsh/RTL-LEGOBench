#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "nco_params.h"
namespace cbb_sc::nco {
using U=uint64_t;
struct Arch {
U phase=0;
U step(U x,U z,bool reset=false) { if(reset)phase=0;else if(z&1)phase=(phase+(x&511))%256;return phase/4|(((phase+(x&511))/256)<<6); }
};
}
