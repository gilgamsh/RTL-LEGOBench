#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "tiny_mem_params.h"
namespace cbb_sc::tiny_mem {
using U=uint64_t;
struct Arch {
U mem[8]={},q=0;
U step(U x,U z,bool reset=false) { bool rd=x&(1ULL<<17);U previous=mem[(x>>11)&7];if(x&(1ULL<<16))mem[(x>>8)&7]=x&255;if(reset)q=0;else if(rd)q=previous;return q|(U(!reset&&rd)<<8); }
};
}
