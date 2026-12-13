#pragma once
#include <systemc>
#include <cstdint>
#include "fir_pp_params.h"
namespace cbb_sc::fir_pp {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; int copy=0,prod[3]={},sum[3]={};unsigned valid=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){copy=0;for(auto &p:prod)p=0;for(auto &v:sum)v=0;valid=0;}else{sum[2]=prod[2]+sum[1];sum[1]=prod[1]+sum[0];sum[0]=prod[0];prod[0]=copy;prod[1]=copy*2;prod[2]=-copy;copy=a&15;if(copy&8)copy-=16;valid=((valid<<1)|1)&7;}out=(sum[2]&255)|((uint64_t(valid>>2)&1)<<8); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
