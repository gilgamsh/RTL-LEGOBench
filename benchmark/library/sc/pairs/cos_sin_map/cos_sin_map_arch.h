#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "cos_sin_map_params.h"
namespace cbb_sc::cos_sin_map {
using U=uint64_t;
struct Arch {
U last=0;
U step(U x,U z,bool reset=false) { if(reset)return last=0;if(z&1){unsigned oct=x/8,idx=x%8;last=((oct%2?7-idx:idx)<<3)|((oct%4==1||oct%4==2)?4:0)|((oct>=2&&oct<=5)?2:0)|(oct>=4);}return last; }
};
}
