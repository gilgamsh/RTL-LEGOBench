#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "cic_intg_params.h"
namespace cbb_sc::cic_intg {
using U=uint64_t;
struct Arch {
int q=0;
U step(U x,U z,bool reset=false) { if(reset)q=0;else if(z&1){int v=(x&128)?int(x&255)-256:int(x&255);q=(q+v)&4095;}return q; }
};
}
