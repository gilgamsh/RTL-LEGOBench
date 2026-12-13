#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "mul_add_cscd_wrap_params.h"
namespace cbb_sc::mul_add_cscd_wrap {
using U=uint64_t;
struct Arch {
int prior_sum=0,prior_product=0;
U result=0;
bool v1=false,v2=false;
U step(U x,U z,bool reset=false) { auto s=[](U v,int w){int r=v&((1<<w)-1);return r&(1<<(w-1))?r-(1<<w):r;};if(reset){prior_sum=prior_product=0;result=0;v1=v2=false;}else{if(v2)result=(prior_product+s(x>>12,12))&4095;prior_product=s(x,4)*prior_sum;prior_sum=s(x>>4,4)+s(x>>8,4);v2=v1;v1=z&1;}return result; }
};
}
