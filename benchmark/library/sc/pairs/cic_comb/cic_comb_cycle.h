#pragma once
#include <systemc>
#include <cstdint>
#include "cic_comb_params.h"
namespace cbb_sc::cic_comb {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t d0=0,d1=0,d2=0,q=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){d0=d1=d2=q=0;}else if(b&1){q=((a-d2)&255)>>2;d2=d1;d1=d0;d0=a&255;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
