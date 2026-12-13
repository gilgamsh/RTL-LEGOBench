#pragma once
#include <systemc>
#include <cstdint>
#include "complex_mul_params.h"
namespace cbb_sc::complex_mul {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; int pab=0,pai=0,pbi=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){pab=pai=pbi=0;}else if(b&1){int v[4];for(int j=0;j<4;j++){v[j]=(a>>(j*4))&15;if(v[j]&8)v[j]-=16;}pab=(v[0]+v[1])*(v[2]-v[3]);pai=v[1]*v[2];pbi=v[3]*v[0];}out=((pbi-pai+pab)&511)|(uint64_t((pbi+pai)&511)<<9); y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
