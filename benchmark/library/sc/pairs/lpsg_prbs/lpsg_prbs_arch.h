#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "lpsg_prbs_params.h"
namespace cbb_sc::lpsg_prbs {
using U=uint64_t;
// ponytail: retains oracle history between resets; use bounded streaming history for very long simulations.
struct Arch {
int prbs=0,div=0,ema=0,ac=0;
std::vector<long> h{};
int n=0;
U last=0;
U step(U x,U z,bool reset=false) { const long weights[76]={1,5,15,35,70,126,210,330,495,715,1001,1365,1820,2380,3060,3876,4840,5960,7240,8680,10276,12020,13900,15900,18000,20176,22400,24640,26860,29020,31076,32980,34690,36170,37390,38326,38960,39280,39280,38960,38326,37390,36170,34690,32980,31076,29020,26860,24640,22400,20176,18000,15900,13900,12020,10276,8680,7240,5960,4840,3876,3060,2380,1820,1365,1001,715,495,330,210,126,70,35,15,5,1};
if(reset){h.clear();prbs=div=ema=ac=n=0;last=0;}else if(z&1){h.push_back(ac);++n;long total=0;for(int k=0;k<76;k++){int idx=n-11-k;if(idx>=0)total+=h[idx]*weights[k];}int sample=total>=0?total/(1<<20):-((-total+(1<<20)-1)/(1<<20));last=std::clamp(sample*2,-128,127)&255;int symbol=(prbs&3)*64+32;if(symbol&128)symbol-=256;int dc=ema>=0?ema/4:-((-ema+3)/4);ac=std::clamp(symbol-dc,-128,127);if(div==0){ema+=symbol-dc;ema&=2047;if(ema&1024)ema-=2048;for(int k=0;k<2;k++)prbs=((prbs<<1)|((1^(prbs>>6)^(prbs>>5))&1))&127;}div=(div+1)%16;}return last; }
};
}
