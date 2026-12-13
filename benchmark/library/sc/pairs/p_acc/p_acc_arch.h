#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "p_acc_params.h"
namespace cbb_sc::p_acc {
using U=uint64_t;
struct Arch {
int total=0,pending=0;
bool valid=false;
U step(U x,U z,bool reset=false) { int v=int(x&255),ini=int((z>>8)&255);if(v&128)v-=256;if(ini&128)ini-=256;if(reset){total=pending=0;valid=false;}else if(z&1){if(z&4)total=ini*2;else if(valid&&!(z&8))total=std::clamp(total+pending,-256,255);valid=z&2;if(valid)pending=v;}int q=total>=0?total/2:-((-total+1)/2);return (q&255)*257; }
};
}
