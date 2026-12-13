#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "bin2gray_params.h"
namespace cbb_sc::bin2gray {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { return (x^(x>>1))&255; }
};
}
