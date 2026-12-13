#pragma once
#include <systemc>
#include <cstdint>
#include "cic_intg_n_params.h"
namespace cbb_sc::cic_intg_n {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t q0=0,q1=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read()){q0=q1=0;}else if(b&1){q1=(q1+q0)&4095;uint64_t v=(a&128)?(a|0xf00):a;q0=(q0+v)&4095;}out=q1; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
