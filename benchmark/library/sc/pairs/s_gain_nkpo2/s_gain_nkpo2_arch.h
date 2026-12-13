#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "s_gain_nkpo2_params.h"
namespace cbb_sc::s_gain_nkpo2 {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { int v=(x&128)?int(x&255)-256:int(x&255),k=std::clamp<int>(z&7,1,5),den=1<<k;return (v>=0?v/den:-((-v+den-1)/den))&127; }
};
}
