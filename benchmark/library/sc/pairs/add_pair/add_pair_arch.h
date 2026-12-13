#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "add_pair_params.h"
namespace cbb_sc::add_pair {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { return ((x&255)+((x>>8)&255))|(((x>>16)&255)<<9)|(((z>>1)&1)<<18); }
};
}
