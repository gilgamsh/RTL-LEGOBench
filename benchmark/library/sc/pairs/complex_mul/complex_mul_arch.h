#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "complex_mul_params.h"
namespace cbb_sc::complex_mul {
using U=uint64_t;
struct Arch {
U last=0;
U step(U x,U z,bool reset=false) {  if(reset)return last=0;if(!(z&1))return last;int v[4];for(int j=0;j<4;j++){v[j]=(x>>(j*4))&15;if(v[j]&8)v[j]-=16;}return last=((v[0]*v[2]-v[1]*v[3])&511)|(U((v[0]*v[3]+v[1]*v[2])&511)<<9); }
};
}
