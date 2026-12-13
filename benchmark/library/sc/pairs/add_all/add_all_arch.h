#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "add_all_params.h"
namespace cbb_sc::add_all {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { U total=0;for(int j=0;j<5;j++)total+=(x>>(8*j))&255;return total|(((z>>1)&1)<<11); }
};
}
