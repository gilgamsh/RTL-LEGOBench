#pragma once
#include <systemc>
#include <cstdint>
#include "cic_intg_params.h"
namespace cbb_sc::cic_intg {
SC_MODULE(Model) {
 sc_core::sc_in<sc_dt::sc_uint<64>> x,z; sc_core::sc_in<bool> clk,rst; sc_core::sc_out<sc_dt::sc_uint<64>> y; uint64_t q=0;
 void eval(){[[maybe_unused]] uint64_t a=x.read().to_uint64(), b=z.read().to_uint64(), out=0; if(!rst.read())q=0;else if(b&1){uint64_t inc=(a&128)?(a|0xf00):(a&255);q=(q+inc)&4095;}out=q; y.write(out); }
 SC_CTOR(Model){SC_METHOD(eval); sensitive<<clk.pos()<<rst.neg();}
};
}
