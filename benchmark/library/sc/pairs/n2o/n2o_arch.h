#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "n2o_params.h"
namespace cbb_sc::n2o {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { U r=0;for(unsigned j=0;j<8;++j)if(x&(1ULL<<j))r|=(z>>(j*8))&255;return r; }
};
}
