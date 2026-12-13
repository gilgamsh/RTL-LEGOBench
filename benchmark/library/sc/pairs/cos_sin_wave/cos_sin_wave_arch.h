#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cmath>
#include "cos_sin_wave_params.h"
namespace cbb_sc::cos_sin_wave {
using U=uint64_t;
struct Arch {
U queue[2]={100,1380},last=100,phase=0;
U step(U x,U z,bool reset=false) { 
 auto f=[](U ph)->U{double angle=(double(ph)+0.5)*6.2831853072/64;double c=std::cos(angle),s=std::sin(angle);int cv=int(std::floor(std::abs(c)*100+0.75)),sv=int(std::floor(std::abs(s)*100+0.75));if(c<0)cv=-cv;if(s<0)sv=-sv;return (cv&255)|(U(sv&255)<<8);};
 if(reset){queue[0]=last=100;queue[1]=1380;phase=0;}else if(z&1){last=queue[0];queue[0]=queue[1];queue[1]=f(((phase+2)/4)&63);phase=(phase+(x&255))%256;}return last; }
};
}
