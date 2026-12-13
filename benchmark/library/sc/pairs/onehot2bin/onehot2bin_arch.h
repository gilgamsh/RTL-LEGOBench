#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "onehot2bin_params.h"
namespace cbb_sc::onehot2bin {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { U r=0;for(unsigned j=0;j<8;++j)if(x&(1ULL<<j))r|=j;return r; }
};
}
