#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "pipe_wrap_params.h"
namespace cbb_sc::pipe_wrap {
using U=uint64_t;
struct Arch {
U q=0;
U step(U x,U z,bool reset=false) { if(reset)q=0;else if(z&1)q=x&255;return q; }
};
}
