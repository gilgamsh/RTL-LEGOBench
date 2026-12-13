#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cmath>
#include "cos_wave_params.h"
namespace cbb_sc::cos_wave {
using U=uint64_t;
struct Arch {
U queue[2]={100,100},last=100,phase=0;
U step(U x,U z,bool reset=false) { auto f=[](U ph)->U{double c=std::cos((double(ph)+.5)*6.2831853072/64);int v=int(std::floor(std::abs(c)*100+.75));return (c<0?-v:v)&255;};if(reset){queue[0]=last=100;queue[1]=100;phase=0;}else if(z&1){last=queue[0];queue[0]=queue[1];queue[1]=f(((phase+2)/4)&63);phase=(phase+(x&255))%256;}return last; }
};
}
