#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cmath>
#include "mixer_params.h"
namespace cbb_sc::mixer {
using U=uint64_t;
struct Arch {
U queue[2]={127,1663},wave=127,phase=0,last=0;
U step(U x,U z,bool reset=false) { auto f=[](U ph)->U{double angle=(double(ph)+.5)*6.2831853072/64,c=std::cos(angle),s=-std::sin(angle);int cv=int(std::floor(std::abs(c)*127+.75)),sv=int(std::floor(std::abs(s)*127+.75));if(c<0)cv=-cv;if(s<0)sv=-sv;return (cv&255)|(U(sv&255)<<8);};
if(reset){queue[0]=wave=127;queue[1]=1663;phase=last=0;}else if(z&1){int re=x&15,im=(x>>4)&15,c=wave&255,s=(wave>>8)&255;if(re&8)re-=16;if(im&8)im-=16;if(c&128)c-=256;if(s&128)s-=256;auto narrow=[](int v){int q=v>=0?v/128:-((-v+127)/128);return std::clamp(q,-8,7)&15;};last=narrow(re*c-im*s)|(U(narrow(re*s+im*c))<<4);wave=queue[0];queue[0]=queue[1];queue[1]=f(((phase+2)/4)&63);phase=(phase+((x>>8)&255))%256;}return last; }
};
}
