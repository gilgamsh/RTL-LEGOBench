#pragma once
#include <systemc>
#include <cstdint>
#include "lpsg_prbs_params.h"
namespace cbb_sc::lpsg_prbs {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; unsigned prbs=0,div=0,ema=0,q=0;int ac=0;uint64_t integ[5]={},comb[5]={},delay[5][16]={};
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){prbs=div=ema=ac=q=0;for(auto &v:integ)v=0;for(auto &v:comb)v=0;for(auto &row:delay)for(auto &v:row)v=0;}else if(b&1){int sample=(comb[4]>>20)&255;if(sample&128)sample-=256;int p=sample*4;int scaled=p>=0?p/2:-((-p+1)/2);q=(scaled>127?127:(scaled< -128?128:scaled&255));for(int j=4;j>=0;j--){uint64_t input=j?comb[j-1]:integ[4];comb[j]=(input-delay[j][15])&0xfffffff;for(int k=15;k>0;k--)delay[j][k]=delay[j][k-1];delay[j][0]=input;}for(int j=4;j>=0;j--)integ[j]=(integ[j]+(j?integ[j-1]:uint64_t(ac)))&0xfffffff;int symbol=(prbs&3)*64+32;if(symbol&128)symbol-=256;int dc=(ema>>2)&255;if(dc&128)dc-=256;int diff=symbol-dc;ac=diff>127?127:(diff< -128?-128:diff);if(div==0){ema=(ema+symbol-dc)&2047;for(int k=0;k<2;k++)prbs=((prbs<<1)|((~((prbs>>6)^(prbs>>5)))&1))&127;}div=(div+1)&15;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
