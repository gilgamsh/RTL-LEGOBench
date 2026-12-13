#pragma once
#include <systemc>
#include <cstdint>
#include "s_sat_tru_reg_params.h"
namespace cbb_sc::s_sat_tru_reg {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t data=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; unsigned h=(a>>7)&3;bool ov=h!=0&&h!=3;uint64_t val=(ov?((a&256)?64:63):((a>>1)&127))|(uint64_t(ov)<<7);if(!rst.read()){data=0;out=0;}else if(b&1){data=val&127;out=val;}else out=data; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
