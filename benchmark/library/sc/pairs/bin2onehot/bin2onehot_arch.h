#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "bin2onehot_params.h"
namespace cbb_sc::bin2onehot {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { return 1ULL<<(x&7); }
};
}
