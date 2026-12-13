#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "sum_of_prdct_params.h"
namespace cbb_sc::sum_of_prdct {
using U=uint64_t;
struct Arch {
int pending=0,total=0;
bool valid=false;
U step(U x,U z,bool reset=false) { bool outvalid=valid;if(reset){pending=total=0;valid=outvalid=false;}else{if(valid)total=pending;pending=0;for(int j=0;j<3;j++){int c=(z>>(j*4))&15,d=(x>>(j*4))&15;if(c&8)c-=16;if(d&8)d-=16;pending+=c*d;}valid=(z>>16)&1;}return (std::clamp(total,-128,127)&255)|(U(outvalid)<<8)|(U(total< -128||total>127)<<9); }
};
}
