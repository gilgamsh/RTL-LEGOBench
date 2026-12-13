#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "ds_sat_tru_params.h"
namespace cbb_sc::ds_sat_tru {
using U=uint64_t;
struct Arch {

U step(U x,U z,bool reset=false) { auto f=[](U v)->U{int s=v&511;if(s&256)s-=512;int q=s>=0?s/2:-((-s+1)/2);return (std::clamp(q,-64,63)&127)|(U(q< -64||q>63)<<7);};U re=f(x),im=f(z);return (re&127)|((im&127)<<7)|(((re|im)>>7)<<14); }
};
}
